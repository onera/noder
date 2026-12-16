#include "utils/compat.hpp"
#include "data/data_factory.hpp"
#include "array/array.hpp"
#include "node/node.hpp"
#include <limits>
#include <unordered_map>
#include <unordered_set>

using namespace std::string_literals;

#include "io/io.hpp"


// // Unicode-compatible box characters
// #ifdef _WIN32
//     const std::string VERTICAL = "|   ";
//     const std::string BRANCH = "|__ ";
//     const std::string LAST_BRANCH = "|__ ";
// #else
const std::string VERTICAL = "│   ";
const std::string BRANCH = "├───";
const std::string LAST_BRANCH = "└───";
// #endif

namespace {

using LinkRecord = std::tuple<std::string, std::string, std::string, std::string, int>;

bool isListEntryName(const std::string& name) {
    return name.rfind("_list_.", 0) == 0;
}

int16_t toAttachPosition(size_t position, const char* context) {
    if (position > static_cast<size_t>(std::numeric_limits<int16_t>::max())) {
        throw std::runtime_error(std::string(context) + ": sibling position exceeds int16_t range");
    }
    return static_cast<int16_t>(position);
}

std::vector<std::string> splitPathElements(const std::string& path) {
    std::vector<std::string> elements;
    std::stringstream ss(path);
    std::string item;
    while (std::getline(ss, item, '/')) {
        if (!item.empty()) {
            elements.push_back(item);
        }
    }
    return elements;
}

bool startsWith(const std::string& value, const std::string& prefix) {
    return value.rfind(prefix, 0) == 0;
}

bool isSamePathOrAncestorOf(const std::string& candidatePath, const std::string& path) {
    return candidatePath == path || startsWith(path, candidatePath + "/");
}

std::string joinPathElements(const std::vector<std::string>& elements, bool leadingSlash = false) {
    if (elements.empty()) {
        return leadingSlash ? "/" : "";
    }

    std::string result = leadingSlash ? "/" : "";
    for (size_t i = 0; i < elements.size(); ++i) {
        if (!result.empty() && result.back() != '/') {
            result += "/";
        }
        result += elements[i];
    }
    return result;
}

bool isCgnsTreeRoot(const std::shared_ptr<const Node>& node) {
    return node && node->type() == "CGNSTree_t";
}

bool isHdf5MotherNode(const std::shared_ptr<const Node>& node) {
    return node && node->name() == "HDF5 MotherNode" &&
        (node->type() == "MT" || node->type() == "Root Node of HDF5 File");
}

std::vector<std::string> persistedPathElementsForNode(const Node& node, const bool flattenCgnsTreeRoot) {
    auto elements = splitPathElements(node.path());
    auto rootNode = node.root();
    if (flattenCgnsTreeRoot && (isCgnsTreeRoot(rootNode) || isHdf5MotherNode(rootNode)) &&
        !elements.empty() && elements.front() == rootNode->name()) {
        elements.erase(elements.begin());
    }
    return elements;
}

std::string persistedPathForNode(const Node& node, const bool flattenCgnsTreeRoot) {
    return joinPathElements(persistedPathElementsForNode(node, flattenCgnsTreeRoot), false);
}

std::string persistedLinkTargetPathForNode(
    const Node& node,
    const std::string& path,
    const bool flattenCgnsTreeRoot) {

    auto rootNode = node.root();
    if (!flattenCgnsTreeRoot || (!isCgnsTreeRoot(rootNode) && !isHdf5MotherNode(rootNode))) {
        return path;
    }

    const std::string absolutePrefix = "/" + rootNode->name();
    if (path == absolutePrefix) {
        return "/";
    }
    if (startsWith(path, absolutePrefix + "/")) {
        return path.substr(absolutePrefix.size());
    }

    const std::string relativePrefix = rootNode->name();
    if (path == relativePrefix) {
        return "";
    }
    if (startsWith(path, relativePrefix + "/")) {
        return path.substr(relativePrefix.size() + 1);
    }

    return path;
}

std::string restoreLinkTargetPathForNode(
    const Node& node,
    const std::string& path,
    const bool flattenCgnsTreeRoot) {

    auto rootNode = node.root();
    if (!flattenCgnsTreeRoot || !isCgnsTreeRoot(rootNode)) {
        return path;
    }

    const std::string absolutePrefix = "/" + rootNode->name();
    if (path == "/" || path.empty()) {
        return absolutePrefix;
    }
    if (startsWith(path, absolutePrefix + "/") || path == absolutePrefix) {
        return path;
    }
    if (path.front() == '/') {
        return absolutePrefix + path;
    }
    return absolutePrefix + "/" + path;
}

std::string ensureLeadingSlash(const std::string& value) {
    if (value.empty()) {
        return "/";
    }
    if (value.front() == '/') {
        return value;
    }
    return "/" + value;
}

std::shared_ptr<Node> findSiblingByNameExcluding(
    const std::shared_ptr<Node>& parent,
    const std::string& siblingName,
    const Node* ignoredNode) {

    for (const auto& sibling : parent->loadedChildren()) {
        if (!sibling) {
            continue;
        }
        if (sibling.get() == ignoredNode) {
            continue;
        }
        if (sibling->name() == siblingName) {
            return sibling;
        }
    }
    return nullptr;
}

std::string nextUniqueSiblingName(
    const std::shared_ptr<Node>& parent,
    const std::string& baseName,
    const Node* ignoredNode) {

    int suffix = 0;
    while (true) {
        const std::string candidate = baseName + "." + std::to_string(suffix);
        if (!findSiblingByNameExcluding(parent, candidate, ignoredNode)) {
            return candidate;
        }
        suffix += 1;
    }
}

bool hasSiblingNameConflict(
    const std::shared_ptr<Node>& parent,
    const std::string& candidateName,
    const Node* ignoredA = nullptr,
    const Node* ignoredB = nullptr) {

    if (!parent) {
        return false;
    }

    for (const auto& sibling : parent->loadedChildren()) {
        if (!sibling) {
            continue;
        }
        const Node* siblingRawPtr = sibling.get();
        if (siblingRawPtr == ignoredA || siblingRawPtr == ignoredB) {
            continue;
        }
        if (sibling->name() == candidateName) {
            return true;
        }
    }
    return false;
}

std::shared_ptr<Node> ensureNodeAtPath(
    const std::shared_ptr<Node>& rootNode,
    const std::vector<std::string>& pathElements,
    const std::string& leafType) {

    if (!rootNode) {
        throw std::invalid_argument("ensureNodeAtPath: rootNode cannot be null");
    }
    if (pathElements.empty()) {
        throw std::invalid_argument("ensureNodeAtPath: pathElements cannot be empty");
    }
    if (rootNode->name() != pathElements.front()) {
        throw std::runtime_error(
            "ensureNodeAtPath: root node name '" + rootNode->name() +
            "' does not match path root '" + pathElements.front() + "'");
    }

    auto current = rootNode;
    for (size_t i = 1; i < pathElements.size(); ++i) {
        const auto& element = pathElements[i];
        auto child = current->pick().childByName(element);
        if (!child) {
            const bool isLeaf = (i == pathElements.size() - 1);
            child = std::make_shared<Node>(element, isLeaf ? leafType : "DataArray_t");
            child->attachTo(current);
        }
        current = child;
    }
    return current;
}

void mergeChildrenRecursively(
    const std::shared_ptr<Node>& mergedNode,
    const std::shared_ptr<Node>& incomingNode) {

    for (const auto& incomingChild : incomingNode->children()) {
        if (!incomingChild) {
            continue;
        }

        auto mergedChild = mergedNode->pick().childByName(incomingChild->name());
        if (mergedChild) {
            mergeChildrenRecursively(mergedChild, incomingChild);
        } else {
            mergedNode->addChild(incomingChild->copy());
        }
    }
}

void appendLinksRecursively(const std::shared_ptr<const Node>& node, std::vector<LinkRecord>& links) {

    if (!node) {
        return;
    }

    if (node->hasLinkTarget()) {
        links.emplace_back(
            ".",
            node->linkTargetFile(),
            ensureLeadingSlash(node->path()),
            ensureLeadingSlash(node->linkTargetPath()),
            5);
    }

    for (const auto& child : node->children()) {
        appendLinksRecursively(child, links);
    }
}

std::shared_ptr<Node> childByNameDepth1(const std::shared_ptr<Node>& parent, const std::string& childName) {
    if (!parent) {
        return nullptr;
    }
    return parent->pick().childByName(childName);
}

std::shared_ptr<Node> childByNameDepth1(const Node& parent, const std::string& childName) {
    for (const auto& child : parent.children()) {
        if (!child) {
            continue;
        }
        if (child->name() == childName) {
            return child;
        }
    }
    return nullptr;
}

std::shared_ptr<Node> updateParameterOrMakeNewOne(
    const std::shared_ptr<Node>& parent,
    const std::string& parameterName,
    const ParameterValue& parameterValue,
    const std::string& parameterType) {

    if (!parent) {
        throw std::invalid_argument("updateParameterOrMakeNewOne: parent cannot be null");
    }

    auto parameterNode = childByNameDepth1(parent, parameterName);
    if (!parameterNode) {
        parameterNode = std::make_shared<Node>(parameterName, parameterType);
        parameterNode->attachTo(parent);
    }

    parameterNode->setType(parameterType);

    if (parameterValue.kind == ParameterValue::Kind::Data && parameterValue.data) {
        parameterNode->setData(parameterValue.data);
    } else {
        parameterNode->setData(datafactory::makeDefaultData());
    }

    return parameterNode;
}

void setParametersRecursively(
    const std::shared_ptr<Node>& parent,
    const ParameterValue::DictEntries& parameters,
    const std::string& containerType,
    const std::string& parameterType) {

    for (const auto& [parameterName, parameterValue] : parameters) {
        if (parameterValue.kind == ParameterValue::Kind::Dict) {
            parent->setParameters(
                parameterName,
                parameterValue.dictEntries,
                containerType,
                parameterType);
            continue;
        }

        if (parameterValue.kind == ParameterValue::Kind::List) {
            if (parameterValue.listEntries.empty()) {
                updateParameterOrMakeNewOne(parent, parameterName, ParameterValue::makeNull(), parameterType);
                continue;
            }

            auto listContainer = updateParameterOrMakeNewOne(
                parent,
                parameterName,
                ParameterValue::makeNull(),
                parameterType);

            for (size_t i = 0; i < parameterValue.listEntries.size(); ++i) {
                const auto& listItem = parameterValue.listEntries[i];
                if (listItem.kind != ParameterValue::Kind::Dict) {
                    throw std::invalid_argument(
                        "setParameters: expected dict at " + parent->path() + "/" + parameterName);
                }
                listContainer->setParameters(
                    "_list_." + std::to_string(i),
                    listItem.dictEntries,
                    containerType,
                    parameterType);
            }
            continue;
        }

        updateParameterOrMakeNewOne(parent, parameterName, parameterValue, parameterType);
    }
}

ParameterValue getParametersRecursively(const std::shared_ptr<Node>& container) {
    if (!container) {
        throw std::invalid_argument("getParametersRecursively: container cannot be null");
    }

    ParameterValue::DictEntries dictEntries;
    ParameterValue::ListEntries listEntries;

    for (const auto& parameterNode : container->children()) {
        if (!parameterNode) {
            continue;
        }

        if (isListEntryName(parameterNode->name())) {
            listEntries.push_back(getParametersRecursively(parameterNode));
            continue;
        }

        if (parameterNode->hasChildren()) {
            dictEntries.emplace_back(parameterNode->name(), getParametersRecursively(parameterNode));
            continue;
        }

        if (parameterNode->noData()) {
            dictEntries.emplace_back(parameterNode->name(), ParameterValue::makeNull());
            continue;
        }

        dictEntries.emplace_back(parameterNode->name(), ParameterValue::makeData(parameterNode->dataPtr()));
    }

    if (!dictEntries.empty() && listEntries.empty()) {
        return ParameterValue::makeDict(std::move(dictEntries));
    }
    if (dictEntries.empty() && !listEntries.empty()) {
        return ParameterValue::makeList(std::move(listEntries));
    }
    if (!dictEntries.empty() && !listEntries.empty()) {
        listEntries.push_back(ParameterValue::makeDict(std::move(dictEntries)));
        return ParameterValue::makeList(std::move(listEntries));
    }

    return ParameterValue::makeDict({});
}

} // namespace

std::shared_ptr<Node> Node::makeCopyShell() const {
    return std::make_shared<Node>(_name, _type);
}

ParameterValue::ParameterValue() = default;

ParameterValue ParameterValue::makeNull() {
    return ParameterValue{};
}

ParameterValue ParameterValue::makeData(std::shared_ptr<Data> inputData) {
    ParameterValue output;
    output.kind = Kind::Data;
    output.data = std::move(inputData);
    return output;
}

ParameterValue ParameterValue::makeDict(DictEntries entries) {
    ParameterValue output;
    output.kind = Kind::Dict;
    output.dictEntries = std::move(entries);
    return output;
}

ParameterValue ParameterValue::makeList(ListEntries entries) {
    ParameterValue output;
    output.kind = Kind::List;
    output.listEntries = std::move(entries);
    return output;
}

std::function<std::shared_ptr<Data>()> Node::dataFactory;

void Node::setDefaultFactory(std::function<std::shared_ptr<Data>()> factory) {
    dataFactory = std::move(factory);
}

std::ostream& operator << ( std::ostream& os, const Node& node )  {
    node.getPrintOutStream(os);
    return os;
}

std::ostream& operator<<(std::ostream& os, const std::shared_ptr<Node>& node) {
    if (node) {
        return os << *node;
    } else {
        return os << "null";
    }
}

std::string Node::__str__() const {
    std::string txt = this->root()->printTree(9999,path());
    txt += this->getInfo();
    return txt; }

void Node::getPrintOutStream(std::ostream& os) const { 
    printUTF8Line(this->__str__(), os);
}


Node::Node(const std::string& name, const std::string& type) :
    _name(name),
    _children(),
    _type(type),
    _parent(),
    _expressionRepresentative(),
    _data(nullptr),
    _linkTargetFile(),
    _linkTargetPath(),
    _revision(0),
    _expansion(nullptr),
    _navigator(nullptr) {
    ensureFactoryInitialized();
    if (Node::dataFactory) {
        this->_data = Node::dataFactory();
    }

    if (!this->_data) {
        throw std::runtime_error("Node constructor: data factory is not initialized");
    }
}


// Destructor
Node::~Node() {
    
    #ifndef NDEBUG
    std::cout << "entering destructor of " << this->name() << std::endl;
    #endif
    
    _children.clear();
    _parent.reset();

    # ifndef NDEBUG
    std::cout << "exiting destructor of " << this->name() << std::endl;
    # endif
 }


Navigation& Node::pick() {
    if (!_navigator) {
        _navigator = std::make_shared<Navigation>(*this);
    }
    return *_navigator;
}

Navigation& Node::pick() const {
    return const_cast<Node*>(this)->pick();
}


std::shared_ptr<Node> Node::selfPtr() {
    try {
        return shared_from_this(); // if owned by shared_ptr
    } catch (const std::bad_weak_ptr&) {
        return nullptr; // if stack-allocated
    }
}

std::shared_ptr<const Node> Node::selfPtr() const {
    try {
        return shared_from_this();  
    } catch (const std::bad_weak_ptr&) {
        return nullptr;  
    }
}



// Accessors
const std::string& Node::name() const {
    return _name;
}

void Node::setName(const std::string& name) {
    if (this->_name == name) {
        return;
    }
    this->_name = name;
    this->markModified();
}


const Data& Node::data() const {
    ensureDataLoaded();
    return *this->_data;
}

std::shared_ptr<Data> Node::dataPtr() const {
    ensureDataLoaded();
    return this->_data;
}

bool Node::hasData() const {
    if (_expansion) {
        return _expansion->hasData(*this);
    }
    return _data && !_data->isNone();
}

std::optional<bool> Node::dataIsScalar() const {
    if (_expansion) {
        const std::optional<bool> result = _expansion->dataIsScalar(*this);
        if (result.has_value()) {
            return result;
        }
        if (!_data || _data->isNone()) {
            return std::nullopt;
        }
    }
    if (_data && !_data->isNone()) {
        return _data->isScalar();
    }
    return false;
}

std::optional<bool> Node::dataIsString() const {
    if (_expansion) {
        const std::optional<bool> result = _expansion->dataIsString(*this);
        if (result.has_value()) {
            return result;
        }
        if (!_data || _data->isNone()) {
            return std::nullopt;
        }
    }
    if (_data && !_data->isNone()) {
        return _data->hasString();
    }
    return false;
}

bool Node::dataIsLoaded() const {
    if (_expansion) {
        return _expansion->dataIsLoaded(*this);
    }
    return true;
}

void Node::ensureDataLoaded() const {
    if (_expansion) {
        _expansion->ensureDataLoaded(*const_cast<Node*>(this));
    }
}

void Node::unloadData() {
    // Eager nodes have no backend capable of reloading their payload.  Treat
    // unload as a no-op for them; clearing _data here would silently destroy
    // newly-created or already-materialised in-memory data.
    if (!_expansion) {
        return;
    }
    _data = datafactory::makeDefaultData();
    if (_expansion) {
        _expansion->dataUnloaded(*this);
    }
}

std::uint64_t Node::revision() const {
    return this->_revision;
}

void Node::markModified() {
    Node* current = this;
    while (current != nullptr) {
        ++current->_revision;
        auto parent = current->_parent.lock();
        current = parent.get();
    }
}

void Node::setData(std::shared_ptr<Data> d) {
    this->_data = std::move(d);
    if (_expansion) {
        _expansion->dataAssigned(*this);
    }
    this->markModified();
}

void Node::setData(const Data& d) {
    this->setData(d.clone());
}

void Node::setData(const std::string& d, const bool storeStringsAsS1) {
    this->setData(std::make_shared<Array>(d, storeStringsAsS1));
}

void Node::setData(const char* d, const bool storeStringsAsS1) {
    this->setData(std::make_shared<Array>(d, storeStringsAsS1));
}

std::string Node::type() const {
    return _type;
}

void Node::setType(const std::string& type) {
    if (this->_type == type) {
        return;
    }
    this->_type = type;
    this->markModified();
}

bool Node::hasLinkTarget() const {
    return !_linkTargetPath.empty();
}

const std::string& Node::linkTargetFile() const {
    return _linkTargetFile;
}

const std::string& Node::linkTargetPath() const {
    return _linkTargetPath;
}

void Node::setLinkTarget(const std::string& targetFile, const std::string& targetPath) {
    if (targetPath.empty()) {
        throw std::invalid_argument("setLinkTarget: targetPath cannot be empty");
    }
    _linkTargetFile = targetFile;
    _linkTargetPath = targetPath;
    this->markModified();
}

void Node::clearLinkTarget() {
    if (_linkTargetFile.empty() && _linkTargetPath.empty()) {
        return;
    }
    _linkTargetFile.clear();
    _linkTargetPath.clear();
    this->markModified();
}

bool Node::noData() const {
    ensureDataLoaded();
    return _data->isNone();
}


const std::vector<std::shared_ptr<Node>>& Node::children() const {
    ensureChildrenLoaded();
    return _children;
}

const std::vector<std::shared_ptr<Node>>& Node::loadedChildren() const {
    return _children;
}

ChildrenLoadState Node::childrenLoadState() const {
    if (_expansion) {
        return _expansion->childrenLoadState(*this);
    }
    return ChildrenLoadState::Complete;
}

size_t Node::childCount() const {
    if (_expansion) {
        return _expansion->childCount(*this);
    }
    return _children.size();
}

void Node::ensureChildrenLoaded(const size_t minimumChildren) const {
    if (_expansion) {
        _expansion->ensureChildrenLoaded(*const_cast<Node*>(this), minimumChildren);
    }
}

bool Node::hasChildren() const {
    return childCount() != 0;
}

std::vector<std::shared_ptr<Node>> Node::siblings(bool includeMyself) const {
    auto parentPtr = _parent.lock();
    if (!parentPtr) {
        if (includeMyself) {
            auto thisPtr = selfPtr();
            if (thisPtr) {
                return {std::const_pointer_cast<Node>(thisPtr)};
            }
        }
        return {};
    }

    std::vector<std::shared_ptr<Node>> siblingNodes;
    siblingNodes.reserve(parentPtr->children().size());

    for (const auto& sibling : parentPtr->children()) {
        if (!sibling) {
            continue;
        }
        if (!includeMyself && sibling.get() == this) {
            continue;
        }
        siblingNodes.push_back(sibling);
    }
    return siblingNodes;
}

bool Node::hasSiblings() const {
    return !siblings(false).empty();
}

std::vector<std::string> Node::getChildrenNames() const {
    const auto& loadedChildren = children();
    std::vector<std::string> names;
    names.reserve(loadedChildren.size());
    for (const auto& child : loadedChildren) {
        if (child) {
            names.push_back(child->name());
        }
    }
    return names;
}


std::vector<std::shared_ptr<Node>> Node::descendants() {
    std::vector<std::shared_ptr<Node>> descendants;
    gatherAllDescendantsInList(shared_from_this(), descendants);
    return descendants;
}


void Node::gatherAllDescendantsInList(std::shared_ptr<Node> node, std::vector<std::shared_ptr<Node>>& descendants) {
    descendants.push_back(node);
    for (const auto& child : node->children()) {
        gatherAllDescendantsInList(child, descendants);
    }
}


std::weak_ptr<Node> Node::parent() const {
    return _parent;
}


std::shared_ptr<const Node> Node::root() const {
    auto parent = this->_parent.lock();
    if (!parent) return shared_from_this();
    return parent->root();
}


size_t Node::level() const {
    size_t level = 0;
    std::weak_ptr<Node> weak_parent = _parent;

    while (auto parent = weak_parent.lock()) {
        level += 1;
        weak_parent = parent->_parent;
    }

    return level;
}

size_t Node::position() const {
    size_t pos = 0;

    std::shared_ptr<Node> parent = this->_parent.lock();
    if (!parent) return pos;

    auto& siblings_including_myself = parent->children();
    for (size_t i = 0; i < siblings_including_myself.size(); ++i) {
        if (siblings_including_myself[i].get() == this) {
            return i;
        }
    }

    throw std::runtime_error("position: Node is not found among its siblings");
}


void Node::detach() {
    
    std::shared_ptr<Node> parent = this->_parent.lock();

    if (parent) {
        auto& siblings = parent->_children;

        // remove_if is more efficient than for loop + if
        siblings.erase(std::remove_if(siblings.begin(), siblings.end(),
                                        [this](const std::shared_ptr<Node>& node) {
                                            return node.get() == this;
                                        }),
                        siblings.end());
        parent->markModified();
    }
    this->_parent.reset();
    ++this->_revision;
}

void Node::attachTo(
    std::shared_ptr<Node> node,
    const int16_t& position,
    bool overrideSiblingByName) {

    if (!node) {
        throw std::invalid_argument("attachTo: Cannot attach to a null node");
    }
    auto thisPtr = selfPtr();
    if (!thisPtr) {
        throw std::runtime_error("attachTo: Stack-allocated nodes cannot be attached to heap-allocated nodes.");
    }

    auto siblingWithSameName = findSiblingByNameExcluding(node, this->name(), this);
    if (siblingWithSameName) {
        if (overrideSiblingByName) {
            siblingWithSameName->detach();
        } else {
            this->setName(nextUniqueSiblingName(node, this->name(), this));
        }
    }

    this->detach();
    this->_parent = node;

    auto& siblings = node->_children;
    const size_t nbOfSiblings = siblings.size();

    int32_t emplacementIndex = position;
    if (position < 0) {
        emplacementIndex = static_cast<int32_t>(nbOfSiblings) + position + 1;
    }

    if (emplacementIndex < 0 || static_cast<size_t>(emplacementIndex) > nbOfSiblings) {
        throw std::runtime_error(
            "attachTo: requested position " + std::to_string(position) +
            " produced emplacement index " + std::to_string(emplacementIndex) +
            " which is out of [0, " + std::to_string(nbOfSiblings) + "]");
    }

    node->_children.emplace(siblings.begin() + emplacementIndex, thisPtr);
    this->markModified();
}


void Node::addChild(
    std::shared_ptr<Node> node,
    bool overrideSiblingByName,
    const int16_t& position) {

    if (!node) {
        throw std::invalid_argument("addChild: Cannot add a null child");
    }
    node->attachTo(shared_from_this(), position, overrideSiblingByName);
}

void Node::addChildren(
    const std::vector<std::shared_ptr<Node>>& nodes,
    bool overrideSiblingByName) {

    // A common bulk-building case (including CGNS list import) attaches a
    // batch of fresh nodes to an empty parent.  Going through attachTo for
    // every child repeatedly scans all prior siblings for duplicate names,
    // which is quadratic for wide trees.  Resolve names once and update the
    // parent revision once for this detached batch.
    bool canBatch = _children.empty() && !nodes.empty();
    std::unordered_set<const Node*> seenNodes;
    if (canBatch) {
        seenNodes.reserve(nodes.size());
        for (const auto& node : nodes) {
            if (!node || !node->_parent.expired() || !seenNodes.insert(node.get()).second) {
                canBatch = false;
                break;
            }
        }
    }

    if (canBatch) {
        auto self = shared_from_this();
        std::vector<std::shared_ptr<Node>> children;
        children.reserve(nodes.size());

        if (overrideSiblingByName) {
            std::unordered_map<std::string, size_t> positions;
            positions.reserve(nodes.size());
            for (const auto& node : nodes) {
                const auto position = positions.find(node->name());
                if (position != positions.end()) {
                    // The previous node is removed by attachTo when a later
                    // sibling with the same name is added.
                    ++children[position->second]->_revision;
                    children[position->second].reset();
                    position->second = children.size();
                } else {
                    positions.emplace(node->name(), children.size());
                }
                children.push_back(node);
            }

            children.erase(
                std::remove(children.begin(), children.end(), nullptr),
                children.end());
        } else {
            std::unordered_set<std::string> names;
            names.reserve(nodes.size());
            for (const auto& node : nodes) {
                const std::string baseName = node->name();
                if (!names.insert(baseName).second) {
                    size_t suffix = 0;
                    std::string candidate;
                    do {
                        candidate = baseName + "." + std::to_string(suffix++);
                    } while (names.find(candidate) != names.end());
                    node->setName(candidate);
                    names.insert(candidate);
                }
                children.push_back(node);
            }
        }

        for (const auto& child : children) {
            child->_parent = self;
            ++child->_revision;
        }
        _children = std::move(children);
        if (!_children.empty()) {
            markModified();
        }
        return;
    }

    for (const auto& node : nodes) {
        addChild(node, overrideSiblingByName);
    }
}

void Node::swap(std::shared_ptr<Node> node) {
    if (!node) {
        throw std::invalid_argument("swap: Cannot swap with a null node");
    }
    if (node.get() == this) {
        return;
    }

    auto thisParent = _parent.lock();
    auto otherParent = node->_parent.lock();

    if (thisParent && otherParent && thisParent.get() == otherParent.get()) {
        auto& siblings = thisParent->_children;
        auto thisIt = std::find_if(siblings.begin(), siblings.end(),
            [this](const std::shared_ptr<Node>& sibling) { return sibling.get() == this; });
        auto otherIt = std::find_if(siblings.begin(), siblings.end(),
            [node](const std::shared_ptr<Node>& sibling) { return sibling.get() == node.get(); });

        if (thisIt == siblings.end() || otherIt == siblings.end()) {
            throw std::runtime_error("swap: Could not locate both nodes in sibling list");
        }

        std::iter_swap(thisIt, otherIt);
        return;
    }

    if (hasSiblingNameConflict(thisParent, node->name(), this, node.get())) {
        throw std::runtime_error("swap: name conflict while attaching '" + node->name() +
                                 "' into '" + thisParent->path() + "'");
    }
    if (hasSiblingNameConflict(otherParent, this->name(), this, node.get())) {
        throw std::runtime_error("swap: name conflict while attaching '" + this->name() +
                                 "' into '" + otherParent->path() + "'");
    }

    const size_t thisPosition = position();
    const size_t otherPosition = node->position();

    this->detach();
    node->detach();

    if (otherParent) {
        this->attachTo(otherParent, toAttachPosition(otherPosition, "swap"));
    }
    if (thisParent) {
        node->attachTo(thisParent, toAttachPosition(thisPosition, "swap"));
    }
}

std::shared_ptr<Node> Node::copy(bool deep) const {
    auto copiedNode = makeCopyShell();

    if (hasLinkTarget()) {
        copiedNode->setLinkTarget(_linkTargetFile, _linkTargetPath);
    }

    const std::shared_ptr<Data> sourceData = dataPtr();
    if (deep) {
        copiedNode->setData(sourceData->copy(true));
    } else {
        copiedNode->setData(sourceData);
    }

    for (const auto& child : children()) {
        if (!child) {
            continue;
        }
        copiedNode->addChild(child->copy(deep));
    }

    return copiedNode;
}

std::shared_ptr<Node> Node::getAtPath(const std::string& path, bool pathIsRelative) const {
    if (path.empty()) {
        return nullptr;
    }

    std::shared_ptr<Node> startNode;
    if (pathIsRelative) {
        auto thisPtr = selfPtr();
        if (!thisPtr) {
            return nullptr;
        }
        startNode = std::const_pointer_cast<Node>(thisPtr);
    } else {
        auto rootPtr = root();
        if (!rootPtr) {
            return nullptr;
        }
        startNode = std::const_pointer_cast<Node>(rootPtr);
    }

    auto pathElements = splitPathElements(path);
    if (pathElements.empty()) {
        return nullptr;
    }

    size_t currentIndex = 0;
    if (pathElements.front() == startNode->name()) {
        currentIndex = 1;
    }

    auto currentNode = startNode;
    for (; currentIndex < pathElements.size(); ++currentIndex) {
        currentNode = currentNode->pick().childByName(pathElements[currentIndex]);
        if (!currentNode) {
            return nullptr;
        }
    }
    return currentNode;
}

std::vector<std::tuple<std::string, std::string, std::string, std::string, int>> Node::getLinks() const {
    std::vector<LinkRecord> links;

    auto thisPtr = selfPtr();
    if (!thisPtr) {
        throw std::runtime_error("getLinks: stack-allocated nodes are not supported");
    }

    appendLinksRecursively(thisPtr, links);
    return links;
}

std::shared_ptr<Node> Node::setParameters(
    const std::string& containerName,
    const ParameterValue::DictEntries& parameters,
    const std::string& containerType,
    const std::string& parameterType) {

    auto thisPtr = selfPtr();
    if (!thisPtr) {
        throw std::runtime_error("setParameters: stack-allocated nodes are not supported");
    }

    auto container = updateParameterOrMakeNewOne(thisPtr, containerName, ParameterValue::makeNull(), containerType);
    setParametersRecursively(container, parameters, containerType, parameterType);
    return container;
}

ParameterValue Node::getParameters(const std::string& containerName) const {
    auto container = childByNameDepth1(*this, containerName);
    if (!container) {
        throw std::runtime_error("getParameters: node " + containerName + " not found in " + path());
    }
    return getParametersRecursively(container);
}

void Node::reloadNodeData(const std::string& filename) {
    const bool flattenCgnsTreeRoot = io::file_flattens_cgns_tree_root(filename);
    auto loadedTreeContainer = io::read(filename);
    if (!loadedTreeContainer) {
        throw std::runtime_error("reloadNodeData: could not load file '" + filename + "'");
    }

    const std::string persistedPath = persistedPathForNode(*this, flattenCgnsTreeRoot);
    auto updatedNode = persistedPath.empty() ? loadedTreeContainer : loadedTreeContainer->getAtPath(persistedPath);
    if (!updatedNode) {
        throw std::runtime_error(
            "reloadNodeData: node path '" + this->path() + "' was not found in '" + filename + "'");
    }

    if (updatedNode->hasLinkTarget()) {
        this->setLinkTarget(
            updatedNode->linkTargetFile(),
            restoreLinkTargetPathForNode(*this, updatedNode->linkTargetPath(), flattenCgnsTreeRoot));
        this->setData(datafactory::makeDefaultData());
        return;
    }

    this->clearLinkTarget();
    this->setData(updatedNode->data());
}

void Node::saveThisNodeOnly(
    const std::string& filename,
    const std::string& backend,
    const bool strictTypes) {
    if (!(backend == "hdf5" || backend == "h5py2cgns" || backend == "yaml" || backend == "auto")) {
        throw std::invalid_argument(
            "saveThisNodeOnly: unsupported backend '" + backend + "'. Supported: auto, hdf5, h5py2cgns, yaml");
    }

    const bool flattenCgnsTreeRoot = io::file_flattens_cgns_tree_root(filename);
    const std::string persistedPath = persistedPathForNode(*this, flattenCgnsTreeRoot);
    if (persistedPath.empty()) {
        io::write_node(filename, shared_from_this(), 3.1f, strictTypes);
        return;
    }

#ifdef ENABLE_HDF5_IO
    if (io::detect_format(filename) == io::FileFormat::Hdf5Cgns) {
        const std::string persistedLinkTargetPath = hasLinkTarget()
            ? persistedLinkTargetPathForNode(*this, linkTargetPath(), flattenCgnsTreeRoot)
            : std::string();
        if (_expansion) {
            _expansion->beginExternalWrite();
        }
        try {
            io::hdf5::cgns::write_node_only(
                filename,
                shared_from_this(),
                persistedPath,
                persistedLinkTargetPath,
                strictTypes);
        } catch (...) {
            if (_expansion) {
                _expansion->endExternalWrite();
            }
            throw;
        }
        if (_expansion) {
            _expansion->endExternalWrite();
        }
        return;
    }
#endif

    const auto pathElements = splitPathElements(persistedPath);
    if (pathElements.empty()) {
        throw std::runtime_error("saveThisNodeOnly: node path is empty");
    }

    auto loadedTreeContainer = io::read(filename, 'F', false, strictTypes);
    if (!loadedTreeContainer) {
        throw std::runtime_error("saveThisNodeOnly: could not load file '" + filename + "'");
    }

    std::shared_ptr<Node> persistedRoot;
    if (loadedTreeContainer->name() == pathElements.front()) {
        persistedRoot = loadedTreeContainer;
    } else {
        persistedRoot = loadedTreeContainer->getAtPath(pathElements.front());
    }
    if (!persistedRoot) {
        persistedRoot = std::make_shared<Node>(pathElements.front(), "DataArray_t");
    }

    auto persistedNode = persistedRoot->getAtPath(persistedPath);
    if (!persistedNode) {
        persistedNode = ensureNodeAtPath(persistedRoot, pathElements, this->type());
    }

    persistedNode->setType(this->type());

    if (this->hasLinkTarget()) {
        if (persistedNode->hasChildren()) {
            throw std::runtime_error(
                "saveThisNodeOnly: cannot persist link metadata onto node with existing children at path '" +
                persistedNode->path() + "'");
        }
        persistedNode->setLinkTarget(
            this->linkTargetFile(),
            persistedLinkTargetPathForNode(*this, this->linkTargetPath(), flattenCgnsTreeRoot));
        persistedNode->setData(datafactory::makeDefaultData());
    } else {
        persistedNode->clearLinkTarget();
        persistedNode->setData(this->data());
    }

    io::write_node(filename, persistedRoot, 3.1f, strictTypes);
}

void Node::merge(std::shared_ptr<Node> node) {
    if (!node) {
        throw std::invalid_argument("merge: Cannot merge a null node");
    }
    if (name() != node->name()) {

        bool this_is_root_equivalent(false);
        bool both_are_root_equivalent(false);
        
        if (name() == "HDF5 MotherNode" || 
            name() == "CGNSTree") {
            this_is_root_equivalent = true;
        }

        if (this_is_root_equivalent) {
            if (node->name() == "HDF5 MotherNode" ||
                node->name() == "CGNSTree") {
                both_are_root_equivalent = true;
            }
            else {
                both_are_root_equivalent = false;
            }
        }

        if (!both_are_root_equivalent) {
            throw std::invalid_argument("merge: Mismatching names '" + name() +
                                        "' and '" + node->name() + "'");
        }

    }

    auto thisPtr = selfPtr();
    if (!thisPtr) {
        throw std::runtime_error("merge: Stack-allocated nodes are not supported");
    }

    mergeChildrenRecursively(thisPtr, node);
}

void Node::setExpansion(std::shared_ptr<NodeExpansion> expansion) {
    _expansion = std::move(expansion);
}

void Node::clearExpansion() {
    _expansion.reset();
}

bool Node::hasExpansion() const {
    return static_cast<bool>(_expansion);
}


std::string Node::path() const {
    std::vector<std::string> ancestors;
    std::shared_ptr<Node> current = _parent.lock();

    while (current) {
        ancestors.push_back(current->name());
        current = current->_parent.lock();
    }

    std::reverse(ancestors.begin(), ancestors.end());

    std::string path;
    for (const auto& ancestor : ancestors) {
        if (!path.empty()) {
            path += "/";
        }
        path += ancestor;
    }

    if (!path.empty()) {
        path += "/";
    }
    path += this->name();

    return path;
}



std::string Node::printTree(int max_depth, std::string highlighted_path,
        int depth, bool last_pos, std::string markers,
        bool skipDescendantsOfSiblingsOfAncestors) const {

    if (skipDescendantsOfSiblingsOfAncestors && depth == 0) {
        const std::string focusPath = highlighted_path.empty() ? path() : highlighted_path;
        const auto rootNode = this->root();
        if (rootNode && rootNode.get() != this) {
            int focusedMaxDepth = max_depth;
            if (highlighted_path.empty()) {
                const int ancestorDepth = static_cast<int>(std::min(
                    level(),
                    static_cast<size_t>(std::numeric_limits<int>::max())));
                focusedMaxDepth = (max_depth <= std::numeric_limits<int>::max() - ancestorDepth)
                    ? max_depth + ancestorDepth
                    : std::numeric_limits<int>::max();
            }
            return rootNode->printTreeImpl(
                focusedMaxDepth,
                focusPath,
                0,
                false,
                std::string(""),
                skipDescendantsOfSiblingsOfAncestors,
                false);
        }
    }

    return printTreeImpl(
        max_depth,
        highlighted_path,
        depth,
        last_pos,
        markers,
        skipDescendantsOfSiblingsOfAncestors,
        false);
}

std::string Node::printTreeImpl(
        int max_depth,
        const std::string& highlighted_path,
        int depth,
        bool last_pos,
        std::string markers,
        bool skipDescendantsOfSiblingsOfAncestors,
        bool skipThisNodeDescendants) const {

    ensureDataLoaded();

    std::string this_markers;
    std::string fmt_name;
    std::string fmt_type;
    std::string fmt_value;
    
    bool useColor = isAnsiColorSupported();

    if (highlighted_path == path()) {
        fmt_name = useColor ? "\033[7m" + name() + "\033[0m" : name();
        fmt_type = useColor ? " \033[7;90m" + type() + "\033[0m" : " " + type();
        fmt_value = useColor ? " \033[7;36m" + this->_data->shortInfo() + "\033[0m"
                             : " " + this->_data->shortInfo();
    } else {
        fmt_name = name();
        fmt_type = useColor ? " \033[90m" + type() + "\033[0m" : " " + type();
        fmt_value = useColor ? " \033[36m" + this->_data->shortInfo() + "\033[0m"
                             : " " + this->_data->shortInfo();
    }

    if (depth > 0) {
        if (last_pos) {
            this_markers = markers+LAST_BRANCH;
            markers = markers+"    ";
        } else {
            this_markers = markers+BRANCH;
            markers = markers+VERTICAL;
        }
    } else {
        this_markers = "";
        markers = "";
    }


    std::string txt = this_markers + fmt_name + fmt_type + fmt_value + "\n";

    if (skipThisNodeDescendants && depth < max_depth && hasChildren()) {
        txt += markers + LAST_BRANCH + "...\n";
    } else if (depth < max_depth) {
        auto myChildren  = children();
        size_t nbOfChildren = myChildren.size();
        const bool pruneSiblingDescendants = (
            skipDescendantsOfSiblingsOfAncestors &&
            !highlighted_path.empty() &&
            isSamePathOrAncestorOf(path(), highlighted_path) &&
            path() != highlighted_path);

        for (size_t i = 0; i < nbOfChildren; i++) {
            auto child = myChildren[i];
            const bool childIsOnFocusRoute = (
                pruneSiblingDescendants &&
                isSamePathOrAncestorOf(child->path(), highlighted_path));
            const bool skipChildDescendants = (
                pruneSiblingDescendants &&
                !childIsOnFocusRoute &&
                child->hasChildren());

            txt += child->printTreeImpl(
                max_depth,
                highlighted_path,
                depth + 1,
                i == nbOfChildren - 1,
                markers,
                skipDescendantsOfSiblingsOfAncestors,
                skipChildDescendants);
        }        
    }

    return txt;
}


std::string Node::getInfo() const {
    
    std::string txt;
    txt += "path: " + path() + "\n";
    txt += "type: " + type() + "\n";

    
    if (this->noData()) {
        txt += "no data\n";
    } else {
        txt += this->data().info();    
    }
    return txt;
    
}


void Node::write(const std::string& filename, const bool strictTypes) {
    io::write_node(filename, shared_from_this(), 3.1f, strictTypes);
}
