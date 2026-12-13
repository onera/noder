# ifndef NODE_PYBIND_HPP
# define NODE_PYBIND_HPP

# include <pybind11/pybind11.h>
# include <pybind11/numpy.h>
# include <pybind11/stl.h>

# include "array/array.hpp"
# include "array/array_numpy_bridge.hpp"
# include "io/cgns/node_pycgns_converter.hpp"
# include "node/node.hpp"
# include "node/node_group_pybind.hpp"
# include "node/node_factory.hpp"

# include <algorithm>
# include <cctype>
# include <stdexcept>

# include "node/node_pybind_converters.hpp"

static std::shared_ptr<Node> new_node(
    const std::string& name,
    const std::string& type,
    py::object data = py::none(),
    std::shared_ptr<Node> parent = nullptr,
    bool storeStringsAsS1 = true)
{
    auto node = std::make_shared<Node>(name, type);
    node->setData(dataFromPyObject(data, "new_node", storeStringsAsS1));
    if (parent) {
        node->attachTo(parent);
    }
    return node;
}

namespace {

py::object deepcopyNodePreservingTree(py::object self, py::dict memo) {
    const py::object objectId = py::module_::import("builtins").attr("id");
    const py::object selfId = objectId(self);
    if (memo.contains(selfId)) {
        return memo[selfId].cast<py::object>();
    }

    const auto selfNode = self.cast<std::shared_ptr<Node>>();
    auto sourceRoot = selfNode;
    while (auto parent = sourceRoot->parent().lock()) {
        sourceRoot = std::move(parent);
    }

    const auto copiedRoot = sourceRoot->copy(true);
    py::object copiedSelf = py::none();
    auto mapNodes = [&](auto&& mapNodesRef,
                        const std::shared_ptr<Node>& source,
                        const std::shared_ptr<Node>& copied) -> void {
        const py::object sourceObject = source.get() == selfNode.get()
            ? self
            : py::cast(source);
        const py::object copiedObject = py::cast(copied);
        memo[objectId(sourceObject)] = copiedObject;
        if (source.get() == selfNode.get()) {
            copiedSelf = copiedObject;
        }

        const auto& sourceChildren = source->children();
        const auto& copiedChildren = copied->children();
        if (sourceChildren.size() != copiedChildren.size()) {
            throw std::runtime_error("Node copy changed the tree structure");
        }
        for (size_t index = 0; index < sourceChildren.size(); ++index) {
            mapNodesRef(mapNodesRef, sourceChildren[index], copiedChildren[index]);
        }
    };
    mapNodes(mapNodes, sourceRoot, copiedRoot);

    if (sourceRoot.get() != selfNode.get()) {
        auto retainRoot = py::cpp_function(
            [](py::object, py::object nodeObject) {
                return nodeObject;
            },
            py::keep_alive<0, 1>());
        return retainRoot(py::cast(copiedRoot), copiedSelf);
    }
    return copiedSelf;
}

} // namespace

void bindNode(py::module_ &m) {

    auto nodeClass = py::class_<Node, std::shared_ptr<Node>>(
        m,
        "Node",
        R"doc(
Hierarchical CGNS-like node with typed payload, children and link metadata.

)doc")

        .def(py::init<const std::string&, const std::string&>(), R"doc(
Construct a node with a name and type.

)doc",
             py::arg("name"), py::arg("type")="DataArray_t")

        .def("pick", py::overload_cast<>(&Node::pick), R"doc(
Return the Navigation helper bound to this node.

)doc")
        .def(
            "get",
            [](Node& node,
               const std::string& name,
               const std::string& type,
               const std::string& data,
               const size_t& depth) {
                return node.pick().byAndGlob(name, type, data, depth);
            },
            R"doc(
Return the first descendant matching glob conditions on name, type and string data.

This is a Python-only alias for ``pick().by_and_glob(...)``.
)doc",
            py::arg("name") = std::string(""),
            py::arg("type") = std::string(""),
            py::arg("data") = std::string(""),
            py::arg("depth") = 100)
        .def(
            "group",
            [](Node& node,
               const std::string& name,
               const std::string& type,
               const std::string& data,
               const size_t& depth) {
                return node.pick().allByAndGlob(name, type, data, depth);
            },
            R"doc(
Return all descendants matching glob conditions on name, type and string data.

This is a Python-only alias for ``pick().all_by_and_glob(...)``.
)doc",
            py::arg("name") = std::string(""),
            py::arg("type") = std::string(""),
            py::arg("data") = std::string(""),
            py::arg("depth") = 100)

        .def("name", &Node::name, R"doc(
Return node name.

)doc")
        .def("set_name", [](Node& node, const std::string& name) {
            node.setName(name);
        }, R"doc(
Set node name.

)doc")

        .def("data", [](const Node &node) -> std::shared_ptr<Data> {
            std::shared_ptr<Data> data = node.dataPtr();
            if (!data || data->isNone()) {
                return nullptr;
            }
            return data;
        }, R"doc(
Return node payload as a Data-compatible Python object, or None when empty.

)doc")
        .def("revision", &Node::revision, R"doc(
Return the revision incremented by structural changes and payload replacement in this subtree.

In-place edits of array values do not increment this revision.
)doc")
        .def("numpy", [](const Node& node) -> py::object {
            std::shared_ptr<Data> data = node.dataPtr();
            if (!data || data->isNone()) {
                return py::none();
            }
            return pyArrayFromData(data, "numpy");
        }, R"doc(
Return node payload as a NumPy array, or None when empty.

This is a Python-only shortcut for ``node.data().getPyArray()``.
)doc")
        .def("interpret_data", &interpretNodeData, R"doc(
Return node payload as readable Python data.

String-compatible arrays are decoded and optionally split using
``split_strings_logic``:

- ``"spaces"``: split on spaces.
- ``"rows"``: split a string matrix by rows.
- ``"rows_then_spaces"``: split rows, then split each row on spaces.
- ``"eol"``: split on newline characters.
- ``None``: return the decoded flat string.

Numeric arrays are returned as NumPy arrays and empty payloads return None.
)doc",
             py::arg("split_strings_logic") = "spaces")
        
        .def("set_data", [](Node &node, const py::object& d, bool storeStringsAsS1) {
            node.setData(dataFromPyObject(d, "set_data", storeStringsAsS1));
        }, R"doc(
Set node payload from scalar, string, NumPy array, list/tuple (converted via numpy.asarray), or Data.

By default, string payloads are encoded as a flat NumPy byte-character array
(``dtype='|S1'``). Lists of strings are joined with spaces before encoding.
Pass ``store_strings_as_S1=False`` to preserve the legacy string-array encoding.

)doc", py::arg("data"), py::arg("store_strings_as_S1") = true)
        .def(
            "set_parameters",
            [](Node& node,
               const std::string& containerName,
               const std::string& containerType,
               const std::string& parameterType,
               bool storeStringsAsS1,
               py::kwargs parameters) {
                ParameterValue::DictEntries entries;
                entries.reserve(parameters.size());
                for (const auto& item : parameters) {
                    if (!py::isinstance<py::str>(item.first)) {
                        throw py::type_error("set_parameters: parameter names must be strings");
                    }
                    const std::string parameterName = item.first.cast<std::string>();
                    entries.emplace_back(
                        parameterName,
                        parameterValueFromPyObject(item.second, "set_parameters", storeStringsAsS1));
                }
                auto container = node.setParameters(containerName, entries, containerType, parameterType);
                return container;
            },
            R"doc(
Populate a parameter container using treelab-like kwargs semantics.

Special handling:

- `dict` values create nested parameter containers.
- `list[dict]` values create ordered `_list_.<index>` entries.
- `None`, callables and Node values are stored as null-like leaves.
- other values are stored as leaf data arrays/scalars.
- By default, strings are encoded as flat ``|S1`` arrays; lists of strings are
    joined with spaces first. Pass ``store_strings_as_S1=False`` for the legacy
    string-array encoding.


)doc",
            py::arg("container_name"),
            py::arg("container_type") = "UserDefinedData_t",
            py::arg("parameter_type") = "DataArray_t",
            py::kw_only(),
            py::arg("store_strings_as_S1") = true)
        .def(
            "get_parameters",
            [](const Node& node,
               const std::string& containerName,
               bool transformNumpyScalars,
               const py::object& splitStringsLogic) {
                const ParameterValue parameters = node.getParameters(containerName);
                return pyObjectFromParameterValue(
                    parameters, transformNumpyScalars, splitStringsLogic);
            },
            R"doc(
Read a parameter container and convert it back to Python dict/list/scalar-like objects.

When `transform_numpy_scalars` is True, single-item NumPy arrays are converted to Python scalars.

String leaves can be decoded and split using ``split_strings_logic``:

- ``"spaces"`` (default): split on spaces.
- ``"rows"``: split a string matrix by rows.
- ``"rows_then_spaces"``: split rows, then split each row on spaces.
- ``"eol"``: split on newline characters.
- ``None``: preserve the original NumPy array.

)doc",
            py::arg("container_name"),
            py::arg("transform_numpy_scalars") = false,
            py::arg("split_strings_logic") = "spaces")
                
        .def("children", &Node::children, R"doc(
Return all direct children preserving insertion order.

For lazily-backed nodes, this resolves all direct children. Use
``loaded_children()`` and ``ensure_children_loaded()`` for paged inspection.

)doc")
        .def("loaded_children", &Node::loadedChildren, R"doc(
Return currently materialized direct children without triggering lazy loading.
)doc")
        .def("ensure_children_loaded",
             [](Node& node, const size_t minimumChildren) {
                 if (minimumChildren == 0) {
                     node.ensureChildrenLoaded();
                 } else {
                     node.ensureChildrenLoaded(minimumChildren);
                 }
             },
             R"doc(
Ensure direct children are materialized.

``minimum_children=0`` means all direct children. A positive value enables
paged inspection of lazy trees.
)doc",
             py::arg("minimum_children") = 0)
        .def("children_load_state", [](const Node& node) {
            switch (node.childrenLoadState()) {
                case ChildrenLoadState::Unloaded:
                    return std::string("unloaded");
                case ChildrenLoadState::Partial:
                    return std::string("partial");
                case ChildrenLoadState::Complete:
                    return std::string("complete");
            }
            return std::string("unknown");
        }, R"doc(Return direct-child loading state.)doc")
        .def("child_count", &Node::childCount, R"doc(
Return the number of direct child nodes without materializing lazy children.
)doc")
        .def("has_data", &Node::hasData, R"doc(
Return whether a payload exists without forcing lazy payload loading.
)doc")
        .def("data_is_scalar", [](const Node& node) {
            return node.dataIsScalar().value_or(false);
        }, R"doc(
Return whether the payload is scalar. Lazy backends may answer this from
metadata without loading payload values.
)doc")
        .def("data_is_string", [](const Node& node) {
            return node.dataIsString().value_or(false);
        }, R"doc(
Return whether the payload is string-like, using lazy metadata when available.
)doc")
        .def("data_is_loaded", &Node::dataIsLoaded, R"doc(
Return whether the payload has already been materialized.

Lazy readers can report ``False`` without reading the payload. Calling
:meth:`Node.data` or :meth:`Node.ensure_data_loaded` materializes it.
)doc")
        .def("unload_data", &Node::unloadData, R"doc(
Release a materialized payload when the attached backend supports reloading it.

Lazy HDF5 nodes keep their metadata and become loadable again on demand.
)doc")
        .def("type", &Node::type, R"doc(
Return node type.

)doc")
        .def("set_type", [](Node& node, const std::string& type) {
            node.setType(type);
        }, R"doc(
Set node type.

)doc")
        .def("has_link_target", &Node::hasLinkTarget, R"doc(
Whether link metadata is defined for this node.

)doc")
        .def("link_target_file", &Node::linkTargetFile, R"doc(
Return link target file.

)doc")
        .def("link_target_path", &Node::linkTargetPath, R"doc(
Return link target path.

)doc")
        .def("get_links", &Node::getLinks, R"doc(
Collect all descendant link definitions in CGNS-compatible tuple format.

)doc")
        .def("set_link_target", [](Node& node, const std::string& targetFile, const std::string& targetPath) {
            node.setLinkTarget(targetFile, targetPath);
        },
             R"doc(
Set link target metadata.

)doc",
             py::arg("target_file"), py::arg("target_path"))
        .def("clear_link_target", [](Node& node) {
            node.clearLinkTarget();
        }, R"doc(
Clear link target metadata.

)doc")
        .def("clear_expansion", &Node::clearExpansion, R"doc(
Detach this node from its lazy expansion backend. Any children or payload
metadata not yet materialized through this node can no longer be loaded from
the source file.
)doc")
        .def("reload_node_data", [](Node& node, const std::string& filename) {
            node.reloadNodeData(filename);
        },
             R"doc(
Reload this node payload from file using this node path.

)doc",
             py::arg("filename"))
        .def("save_this_node_only", &Node::saveThisNodeOnly,
             R"doc(
Persist only this node payload/metadata into an existing file.

)doc",
             py::arg("filename"), py::arg("backend")="hdf5", py::arg("strict_types")=true)
        .def("parent", [](const Node &self) -> std::shared_ptr<Node> {
            return self.parent().lock();
        }, R"doc(
Return parent node or None when detached.

)doc")
        .def("root", &Node::root, R"doc(
Return root ancestor.

)doc")
        .def("level", &Node::level, R"doc(
Return depth from root.

)doc")
        .def("position", &Node::position, R"doc(
Return sibling position.

)doc")
        .def("detach", [](Node& node) {
            node.detach();
        }, R"doc(
Detach from current parent.

)doc")
        .def("attach_to", [](Node& node,
                             std::shared_ptr<Node> parent,
                             const int16_t& position,
                             bool overrideSiblingByName) {
            node.attachTo(parent, position, overrideSiblingByName);
        }, R"doc(
Attach this node to another parent.

)doc",
             py::arg("node"),
             py::arg("position")=-1,
             py::arg("override_sibling_by_name")=true)
        .def("add_child", [](Node& node,
                             std::shared_ptr<Node> child,
                             bool overrideSiblingByName,
                             const int16_t& position) {
            node.addChild(child, overrideSiblingByName, position);
        },
             R"doc(
Add one child node.


)doc",
             py::arg("node"),
             py::arg("override_sibling_by_name")=true,
             py::arg("position")=-1)
        .def("has_children", &Node::hasChildren, R"doc(
Whether node has children.

)doc")
        .def("siblings", &Node::siblings,
             R"doc(
Return siblings, optionally including self.

)doc",
             py::arg("include_myself")=true)
        .def("has_siblings", &Node::hasSiblings, R"doc(
Whether node has siblings excluding self.

)doc")
        .def("get_children_names", &Node::getChildrenNames, R"doc(
Return child names in insertion order.

)doc")
        .def("add_children", [](Node& node,
                                const std::vector<std::shared_ptr<Node>>& nodes,
                                bool overrideSiblingByName) {
            node.addChildren(nodes, overrideSiblingByName);
        },
             R"doc(
Add multiple children.

)doc",
             py::arg("nodes"),
             py::arg("override_sibling_by_name")=true)
        .def("swap", [](Node& node, std::shared_ptr<Node> other) {
            node.swap(other);
        }, R"doc(
Swap this node with another node.

)doc", py::arg("node"))
        .def("copy", &Node::copy, R"doc(
Copy subtree; deep copy clones payload arrays.

)doc", py::arg("deep")=false)
        .def("__deepcopy__", &deepcopyNodePreservingTree, R"doc(
Return a deep copy of the owning tree, preserving references between nodes.

The full tree is copied when called on a descendant so that parent and sibling
references in the copied object graph resolve to the corresponding copied nodes.
Payload arrays are copied using the native deep-copy implementation.
)doc", py::arg("memo"))
        .def("get_at_path", &Node::getAtPath,
             R"doc(
Resolve a node by path (absolute by default).

)doc",
             py::arg("path"), py::arg("path_is_relative")=false)
        .def("merge", [](Node& node, std::shared_ptr<Node> other) {
            node.merge(other);
        }, R"doc(
Merge descendants from another node with the same root name.

)doc", py::arg("node"))
        .def("path", &Node::path, R"doc(
Return full path from root.

)doc")
        .def("write", &Node::write, R"doc(
Write this subtree to file.

The output format is inferred from the filename extension.

Parameters
----------
strict_types : bool, optional
    Promote narrow integer and boolean payloads to CGNS-compatible types. Defaults to ``True``.


)doc",
             py::arg("filename"), py::arg("strict_types")=true)
        .def("descendants", &Node::descendants, R"doc(
Return this node and all descendants in depth-first order.

)doc")


        .def("__str__", &Node::__str__)
        .def("print_tree", &Node::printTree, R"doc(
Render subtree as printable tree text.

)doc",
             py::arg("max_depth")=9999,  py::arg("highlighted_path")=std::string(""),
             py::arg("depth")=0, py::arg("last_pos")=false, py::arg("markers")=std::string(""),
             py::arg("skip_descendants_of_siblings_of_ancestors")=true)

        ;

    bindNodeGroup(m, nodeClass);

    m.def(
        "new_node",
        &new_node,
        R"doc(
Construct a Node and optionally attach it to a parent.

Parameters
----------
name : str, optional
    Node name.
type : str, optional
    Node type.
data : Any, optional
    Payload convertible to :py:class:`noder.core.Data`.
parent : Node or None, optional
    Parent node for immediate attachment.
store_strings_as_S1 : bool, optional
    Store string payloads as a flat ``|S1`` array (default: True). Pass False
    to preserve the legacy string-array encoding.

Returns
-------
Node
    Newly created node.


)doc",
        py::arg("name") = "",
        py::arg("type") = "",
        py::arg("data") = py::none(),
        py::arg("parent") = nullptr,
        py::arg("store_strings_as_S1") = true
    );

}

# endif
