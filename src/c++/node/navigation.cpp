#include "node/navigation.hpp"
#include "node/node.hpp"
#include "node/predicate_explorer.hpp"

#include <utility>

namespace {

using NodePointer = std::shared_ptr<Node>;

std::string globToRegexPattern(const std::string& globPattern) {
    std::string regexPattern;
    regexPattern.reserve(globPattern.size() * 2 + 2);
    regexPattern += "^";

    for (char character : globPattern) {
        switch (character) {
            case '*':
                regexPattern += ".*";
                break;
            case '?':
                regexPattern += ".";
                break;
            case '.':
            case '^':
            case '$':
            case '+':
            case '(':
            case ')':
            case '{':
            case '}':
            case '[':
            case ']':
            case '|':
            case '\\':
                regexPattern += "\\";
                regexPattern += character;
                break;
            default:
                regexPattern += character;
                break;
        }
    }

    regexPattern += "$";
    return regexPattern;
}

template <typename Visitor>
void visitDescendants(Node& root, size_t depthLimit, Visitor&& visitor) {
    if (depthLimit == 0) {
        return;
    }

    using PendingNode = std::pair<NodePointer, size_t>;
    std::vector<PendingNode> pending;
    const auto& rootChildren = root.children();
    pending.reserve(rootChildren.size());

    for (auto child = rootChildren.rbegin(); child != rootChildren.rend(); ++child) {
        pending.emplace_back(*child, depthLimit);
    }

    while (!pending.empty()) {
        PendingNode current = std::move(pending.back());
        pending.pop_back();

        if (!current.first) {
            continue;
        }
        if (!visitor(current.first)) {
            return;
        }
        if (current.second == 1) {
            continue;
        }

        const auto& children = current.first->children();
        for (auto child = children.rbegin(); child != children.rend(); ++child) {
            pending.emplace_back(*child, current.second - 1);
        }
    }
}

template <typename Matcher>
NodePointer firstDescendantMatching(Node& root, size_t depthLimit, Matcher&& matcher) {
    NodePointer match;
    visitDescendants(root, depthLimit, [&](const NodePointer& candidate) {
        if (!matcher(*candidate)) {
            return true;
        }

        match = candidate;
        return false;
    });
    return match;
}

template <typename Matcher>
std::vector<NodePointer> allDescendantsMatching(
    Node& root,
    size_t depthLimit,
    Matcher&& matcher) {
    std::vector<NodePointer> matches;
    visitDescendants(root, depthLimit, [&](const NodePointer& candidate) {
        if (matcher(*candidate)) {
            matches.push_back(candidate);
        }
        return true;
    });
    return matches;
}

bool matchesStringData(const Node& node, const std::string& expected) {
    const auto& data = node.data();
    return data.hasString() && data.extractString() == expected;
}

template <typename T>
bool matchesScalarData(const Node& node, const T& expected) {
    const auto& data = node.data();
    return data.isScalar() && data == expected;
}

bool matchesNameAndType(
    const Node& node,
    const std::string& name,
    const std::string& type) {
    if (!name.empty() && node.name() != name) {
        return false;
    }
    if (!type.empty() && node.type() != type) {
        return false;
    }
    return true;
}

bool matchesAndString(
    const Node& node,
    const std::string& name,
    const std::string& type,
    const std::string& data) {
    return matchesNameAndType(node, name, type) &&
        (data.empty() || matchesStringData(node, data));
}

template <typename T>
bool matchesAndScalar(
    const Node& node,
    const std::string& name,
    const std::string& type,
    const T& data) {
    return matchesNameAndType(node, name, type) && matchesScalarData(node, data);
}

} // namespace

Navigation::Navigation(Node& inputNode) : _node(inputNode) {}

std::shared_ptr<Node> Navigation::byPredicate(const std::string& expression) {
    return predicate_explorer::byPredicate(_node, expression);
}

std::vector<std::shared_ptr<Node>> Navigation::allByPredicate(
    const std::string& expression) {
    return predicate_explorer::allByPredicate(_node, expression);
}

std::shared_ptr<Node> Navigation::childByName(const std::string& name) {
    return firstDescendantMatching(_node, 1, [&](const Node& node) {
        return node.name() == name;
    });
}

std::shared_ptr<Node> Navigation::byName(const std::string& name, const size_t& depth) {
    return firstDescendantMatching(_node, depth, [&](const Node& node) {
        return node.name() == name;
    });
}

std::vector<std::shared_ptr<Node>> Navigation::allByName(
    const std::string& name,
    const size_t& depth) {
    return allDescendantsMatching(_node, depth, [&](const Node& node) {
        return node.name() == name;
    });
}

std::shared_ptr<Node> Navigation::byNameRegex(
    const std::string& namePattern,
    const size_t& depth) {
    if (depth == 0) {
        return nullptr;
    }
    const std::regex pattern(namePattern);
    return firstDescendantMatching(_node, depth, [&](const Node& node) {
        return std::regex_search(node.name(), pattern);
    });
}

std::vector<std::shared_ptr<Node>> Navigation::allByNameRegex(
    const std::string& namePattern,
    const size_t& depth) {
    if (depth == 0) {
        return {};
    }
    const std::regex pattern(namePattern);
    return allDescendantsMatching(_node, depth, [&](const Node& node) {
        return std::regex_search(node.name(), pattern);
    });
}

std::shared_ptr<Node> Navigation::byNameGlob(
    const std::string& namePattern,
    const size_t& depth) {
    if (depth == 0) {
        return nullptr;
    }
    const std::regex pattern(globToRegexPattern(namePattern));
    return firstDescendantMatching(_node, depth, [&](const Node& node) {
        return std::regex_match(node.name(), pattern);
    });
}

std::vector<std::shared_ptr<Node>> Navigation::allByNameGlob(
    const std::string& namePattern,
    const size_t& depth) {
    if (depth == 0) {
        return {};
    }
    const std::regex pattern(globToRegexPattern(namePattern));
    return allDescendantsMatching(_node, depth, [&](const Node& node) {
        return std::regex_match(node.name(), pattern);
    });
}

std::shared_ptr<Node> Navigation::childByType(const std::string& type) {
    return firstDescendantMatching(_node, 1, [&](const Node& node) {
        return node.type() == type;
    });
}

std::shared_ptr<Node> Navigation::byType(const std::string& type, const size_t& depth) {
    return firstDescendantMatching(_node, depth, [&](const Node& node) {
        return node.type() == type;
    });
}

std::vector<std::shared_ptr<Node>> Navigation::allByType(
    const std::string& type,
    const size_t& depth) {
    return allDescendantsMatching(_node, depth, [&](const Node& node) {
        return node.type() == type;
    });
}

std::shared_ptr<Node> Navigation::byTypeRegex(
    const std::string& typePattern,
    const size_t& depth) {
    if (depth == 0) {
        return nullptr;
    }
    const std::regex pattern(typePattern);
    return firstDescendantMatching(_node, depth, [&](const Node& node) {
        return std::regex_search(node.type(), pattern);
    });
}

std::vector<std::shared_ptr<Node>> Navigation::allByTypeRegex(
    const std::string& typePattern,
    const size_t& depth) {
    if (depth == 0) {
        return {};
    }
    const std::regex pattern(typePattern);
    return allDescendantsMatching(_node, depth, [&](const Node& node) {
        return std::regex_search(node.type(), pattern);
    });
}

std::shared_ptr<Node> Navigation::byTypeGlob(
    const std::string& typePattern,
    const size_t& depth) {
    if (depth == 0) {
        return nullptr;
    }
    const std::regex pattern(globToRegexPattern(typePattern));
    return firstDescendantMatching(_node, depth, [&](const Node& node) {
        return std::regex_match(node.type(), pattern);
    });
}

std::vector<std::shared_ptr<Node>> Navigation::allByTypeGlob(
    const std::string& typePattern,
    const size_t& depth) {
    if (depth == 0) {
        return {};
    }
    const std::regex pattern(globToRegexPattern(typePattern));
    return allDescendantsMatching(_node, depth, [&](const Node& node) {
        return std::regex_match(node.type(), pattern);
    });
}

std::shared_ptr<Node> Navigation::childByData(const std::string& data) {
    return firstDescendantMatching(_node, 1, [&](const Node& node) {
        return matchesStringData(node, data);
    });
}

std::shared_ptr<Node> Navigation::childByData(const char* data) {
    return childByData(std::string(data));
}

template <typename T>
std::shared_ptr<Node> Navigation::childByData(const T& data) {
    return firstDescendantMatching(_node, 1, [&](const Node& node) {
        return matchesScalarData(node, data);
    });
}

std::shared_ptr<Node> Navigation::byData(const std::string& data, const size_t& depth) {
    return firstDescendantMatching(_node, depth, [&](const Node& node) {
        return matchesStringData(node, data);
    });
}

std::vector<std::shared_ptr<Node>> Navigation::allByData(
    const std::string& data,
    const size_t& depth) {
    return allDescendantsMatching(_node, depth, [&](const Node& node) {
        return matchesStringData(node, data);
    });
}

std::shared_ptr<Node> Navigation::byDataGlob(
    const std::string& dataPattern,
    const size_t& depth) {
    if (depth == 0) {
        return nullptr;
    }
    const std::regex pattern(globToRegexPattern(dataPattern));
    return firstDescendantMatching(_node, depth, [&](const Node& node) {
        const auto& data = node.data();
        return data.hasString() && std::regex_match(data.extractString(), pattern);
    });
}

std::vector<std::shared_ptr<Node>> Navigation::allByDataGlob(
    const std::string& dataPattern,
    const size_t& depth) {
    if (depth == 0) {
        return {};
    }
    const std::regex pattern(globToRegexPattern(dataPattern));
    return allDescendantsMatching(_node, depth, [&](const Node& node) {
        const auto& data = node.data();
        return data.hasString() && std::regex_match(data.extractString(), pattern);
    });
}

std::shared_ptr<Node> Navigation::byData(const char* data, const size_t& depth) {
    return byData(std::string(data), depth);
}

std::vector<std::shared_ptr<Node>> Navigation::allByData(
    const char* data,
    const size_t& depth) {
    return allByData(std::string(data), depth);
}

template <typename T>
std::shared_ptr<Node> Navigation::byData(const T& data, const size_t& depth) {
    return firstDescendantMatching(_node, depth, [&](const Node& node) {
        return matchesScalarData(node, data);
    });
}

template <typename T>
std::vector<std::shared_ptr<Node>> Navigation::allByData(
    const T& data,
    const size_t& depth) {
    return allDescendantsMatching(_node, depth, [&](const Node& node) {
        return matchesScalarData(node, data);
    });
}

std::shared_ptr<Node> Navigation::byAnd(
    const std::string& name,
    const std::string& type,
    const std::string& data,
    const size_t& depth) {
    return firstDescendantMatching(_node, depth, [&](const Node& node) {
        return matchesAndString(node, name, type, data);
    });
}

std::shared_ptr<Node> Navigation::byAnd(
    const char* name,
    const char* type,
    const char* data,
    const size_t& depth) {
    return byAnd(std::string(name), std::string(type), std::string(data), depth);
}

template <typename T>
std::shared_ptr<Node> Navigation::byAnd(
    const std::string& name,
    const std::string& type,
    const T& data,
    const size_t& depth) {
    return firstDescendantMatching(_node, depth, [&](const Node& node) {
        return matchesAndScalar(node, name, type, data);
    });
}

std::vector<std::shared_ptr<Node>> Navigation::allByAnd(
    const std::string& name,
    const std::string& type,
    const std::string& data,
    const size_t& depth) {
    return allDescendantsMatching(_node, depth, [&](const Node& node) {
        return matchesAndString(node, name, type, data);
    });
}

std::vector<std::shared_ptr<Node>> Navigation::allByAnd(
    const char* name,
    const char* type,
    const char* data,
    const size_t& depth) {
    return allByAnd(std::string(name), std::string(type), std::string(data), depth);
}

std::shared_ptr<Node> Navigation::byAndGlob(
    const std::string& name,
    const std::string& type,
    const std::string& data,
    const size_t& depth) {
    if (depth == 0) {
        return nullptr;
    }
    const std::regex namePattern(globToRegexPattern(name));
    const std::regex typePattern(globToRegexPattern(type));
    const std::regex dataPattern(globToRegexPattern(data));

    return firstDescendantMatching(_node, depth, [&](const Node& node) {
        const bool matchesName = name.empty() || std::regex_match(node.name(), namePattern);
        const bool matchesType = type.empty() || std::regex_match(node.type(), typePattern);
        if (!matchesName || !matchesType) {
            return false;
        }
        if (data.empty()) {
            return true;
        }
        const auto& nodeData = node.data();
        return nodeData.hasString() && std::regex_match(nodeData.extractString(), dataPattern);
    });
}

std::shared_ptr<Node> Navigation::byAndGlob(
    const char* name,
    const char* type,
    const char* data,
    const size_t& depth) {
    return byAndGlob(std::string(name), std::string(type), std::string(data), depth);
}

std::vector<std::shared_ptr<Node>> Navigation::allByAndGlob(
    const std::string& name,
    const std::string& type,
    const std::string& data,
    const size_t& depth) {
    if (depth == 0) {
        return {};
    }
    const std::regex namePattern(globToRegexPattern(name));
    const std::regex typePattern(globToRegexPattern(type));
    const std::regex dataPattern(globToRegexPattern(data));

    return allDescendantsMatching(_node, depth, [&](const Node& node) {
        const bool matchesName = name.empty() || std::regex_match(node.name(), namePattern);
        const bool matchesType = type.empty() || std::regex_match(node.type(), typePattern);
        if (!matchesName || !matchesType) {
            return false;
        }
        if (data.empty()) {
            return true;
        }
        const auto& nodeData = node.data();
        return nodeData.hasString() && std::regex_match(nodeData.extractString(), dataPattern);
    });
}

std::vector<std::shared_ptr<Node>> Navigation::allByAndGlob(
    const char* name,
    const char* type,
    const char* data,
    const size_t& depth) {
    return allByAndGlob(std::string(name), std::string(type), std::string(data), depth);
}

template <typename T>
std::vector<std::shared_ptr<Node>> Navigation::allByAnd(
    const std::string& name,
    const std::string& type,
    const T& data,
    const size_t& depth) {
    return allDescendantsMatching(_node, depth, [&](const Node& node) {
        return matchesAndScalar(node, name, type, data);
    });
}

template <typename... T>
struct InstantiatorMethodScalar {
    template <typename... U>
    void operator()() const {
        (utils::forceSymbol(&Navigation::template childByData<U>), ...);
        (utils::forceSymbol(&Navigation::template byData<U>), ...);
        (utils::forceSymbol(&Navigation::template allByData<U>), ...);
        (utils::forceSymbol(&Navigation::template byAnd<U>), ...);
        (utils::forceSymbol(&Navigation::template allByAnd<U>), ...);
    }
};

template void utils::instantiateFromTypeList<InstantiatorMethodScalar, utils::ScalarTypes>();
template std::shared_ptr<Node> Navigation::childByData<bool>(const bool&);
template std::shared_ptr<Node> Navigation::childByData<double>(const double&);
template std::shared_ptr<Node> Navigation::childByData<int>(const int&);
template std::shared_ptr<Node> Navigation::byData<bool>(const bool&, const size_t&);
template std::shared_ptr<Node> Navigation::byData<double>(const double&, const size_t&);
template std::shared_ptr<Node> Navigation::byData<int>(const int&, const size_t&);
template std::vector<std::shared_ptr<Node>> Navigation::allByData<bool>(const bool&, const size_t&);
template std::vector<std::shared_ptr<Node>> Navigation::allByData<double>(const double&, const size_t&);
template std::vector<std::shared_ptr<Node>> Navigation::allByData<int>(const int&, const size_t&);
template std::shared_ptr<Node> Navigation::byAnd<bool>(
    const std::string&, const std::string&, const bool&, const size_t&);
template std::shared_ptr<Node> Navigation::byAnd<double>(
    const std::string&, const std::string&, const double&, const size_t&);
template std::shared_ptr<Node> Navigation::byAnd<int>(
    const std::string&, const std::string&, const int&, const size_t&);
template std::vector<std::shared_ptr<Node>> Navigation::allByAnd<bool>(
    const std::string&, const std::string&, const bool&, const size_t&);
template std::vector<std::shared_ptr<Node>> Navigation::allByAnd<double>(
    const std::string&, const std::string&, const double&, const size_t&);
template std::vector<std::shared_ptr<Node>> Navigation::allByAnd<int>(
    const std::string&, const std::string&, const int&, const size_t&);
