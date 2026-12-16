#ifndef TREE_PYBIND_HPP
#define TREE_PYBIND_HPP

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "cgns/cgns_pybind_utils.hpp"
#include "cgns/tree.hpp"

namespace py = pybind11;

void bindTree(py::module_& m) {
    py::class_<Tree, Node, std::shared_ptr<Tree>>(
        m,
        "Tree",
        R"doc(
CGNS Tree helper built on top of :py:class:`noder.core.Node`.

This class provides treelab-inspired base and zone aggregation helpers.
)doc")
        .def(py::init<>(), "Construct an empty Tree named ``CGNSTree``.")
        .def("bases", &Tree::bases, "Return the direct Base children in tree order.")
        .def("base_names", &Tree::baseNames, "Return the names of direct Base children in tree order.")
        .def(
            "base",
            &Tree::base,
            py::arg("name"),
            R"doc(
Return the Base whose name matches ``name``, or ``None`` if there is no match.

Parameters
----------
name : str
    Name of the Base to find.
)doc")
        .def(
            "set_unique_base_names",
            &Tree::setUniqueBaseNames,
            "Make direct Base names unique by appending numeric suffixes to duplicates.")
        .def(
            "set_unique_zone_names",
            &Tree::setUniqueZoneNames,
            "Make Zone names unique across this Tree by appending numeric suffixes to duplicates.")
        .def(
            "add",
            &Tree::add,
            py::arg("node"),
            R"doc(
Add a Node to this Tree. A Tree contributes its children, a Zone is added to a Base,
and a Base is attached directly.

Parameters
----------
node : noder.core.Node
    Tree, Base, Zone, or another Node to add.
)doc")
        .def("zones", &Tree::zones, "Return all descendant Zones grouped by Base order.")
        .def("zone_names", &Tree::zoneNames, "Return names of all descendant Zones in tree order.")
        .def("is_structured", &Tree::isStructured, "Return whether all Bases in this Tree contain structured Zones.")
        .def("is_unstructured", &Tree::isUnstructured, "Return whether all Bases in this Tree contain unstructured Zones.")
        .def("is_hybrid", &Tree::isHybrid, "Return whether this Tree is neither entirely structured nor entirely unstructured.")
        .def("number_of_points", &Tree::numberOfPoints, "Return the total number of vertices across all Zones.")
        .def("number_of_cells", &Tree::numberOfCells, "Return the total number of cells across all Zones.")
        .def("number_of_zones", &Tree::numberOfZones, "Return the number of descendant Zones.")
        .def("number_of_bases", &Tree::numberOfBases, "Return the number of direct Base children.")
        .def("get_elements_types", &Tree::getElementsTypes, "Return the unique element types used by the Zones.")
        .def(
            "new_fields",
            [](Tree& tree,
               const py::object& inputFields,
               const std::string& container,
               const std::string& gridLocation,
               const py::object& dtype,
               const std::string& returnType,
               bool ravel) {
                const auto specs = cgns_pybind_utils::fieldSpecsFromObject(inputFields, "new_fields");
                std::vector<std::string> names;
                names.reserve(specs.size());
                for (const auto& [name, value] : specs) {
                    (void)value;
                    names.push_back(name);
                }

                auto output = tree.newFields(
                    specs,
                    container,
                    gridLocation,
                    cgns_pybind_utils::dtypeNameFromObject(dtype),
                    ravel);
                return cgns_pybind_utils::aggregatedDataListToObject(output, names, returnType);
            },
            py::arg("input_fields"),
            py::arg("container") = "FlowSolution",
            py::arg("grid_location") = "auto",
            py::arg("dtype") = py::str("float64"),
            py::arg("return_type") = "dict",
            py::arg("ravel") = false,
            R"doc(
Create or replace named fields on every Zone and return their data.

Parameters
----------
input_fields : str, list[str], tuple[str, ...], or dict[str, scalar]
    Field name or names to create. A dictionary supplies initial scalar
    values; names alone are initialized to zero.
container : str, default ``"FlowSolution"``
    Flow-solution container to create or update.
grid_location : {``"auto"``, ``"Vertex"``, ``"CellCenter"``}, default ``"auto"``
    Location for new fields. Automatically selects a default for the container
    name (for example, ``FlowSolution`` uses Vertex and ``FlowSolution#Centers`` uses CellCenter).
dtype : dtype-like, default ``"float64"``
    NumPy dtype or dtype name used for created fields.
return_type : {``"dict"``, ``"list"``}, default ``"dict"``
    A dictionary is keyed by Zone name and field name; a list follows Zone order.
ravel : bool, default ``False``
    Return flattened data arrays when true.

Returns
-------
dict or list
    Created field data, grouped by Zone.
)doc")
        .def(
            "fields",
            [](Tree& tree,
               const py::object& fieldNames,
               const std::string& container,
               const std::string& behaviorIfNotFound,
               const py::object& dtype,
               const std::string& returnType,
               bool ravel) {
                const auto names = cgns_pybind_utils::fieldNamesFromObject(fieldNames, "fields");
                auto output = tree.fields(
                    names,
                    container,
                    behaviorIfNotFound,
                    cgns_pybind_utils::dtypeNameFromObject(dtype),
                    ravel);
                return cgns_pybind_utils::aggregatedDataListToObject(output, names, returnType);
            },
            py::arg("field_names"),
            py::arg("container") = "FlowSolution",
            py::arg("behavior_if_not_found") = "create",
            py::arg("dtype") = py::str("float64"),
            py::arg("return_type") = "dict",
            py::arg("ravel") = false,
            R"doc(
Return named fields from every Zone, optionally creating missing fields.

Parameters
----------
field_names : str, list[str], or tuple[str, ...]
    Name or names of fields to retrieve.
container : str, default ``"FlowSolution"``
    Flow-solution container to search.
behavior_if_not_found : {``"create"``, ``"raise"``, ``"pass"``}, default ``"create"``
    Create missing fields, raise an error, or return missing values as ``None``.
dtype : dtype-like, default ``"float64"``
    NumPy dtype or dtype name used if missing fields are created.
return_type : {``"dict"``, ``"list"``}, default ``"dict"``
    A dictionary is keyed by Zone name and field name; a list follows Zone order.
ravel : bool, default ``False``
    Return flattened data arrays when true.

Returns
-------
dict or list
    Field data grouped by Zone.
)doc")
        .def(
            "all_fields",
            [](const Tree& tree,
               bool includeCoordinates,
               const std::string& returnType,
               bool ravel,
               bool appendContainerToFieldName) {
                auto output = tree.allFields(includeCoordinates, appendContainerToFieldName, ravel);
                return cgns_pybind_utils::aggregatedNamedDataListToObject(output, returnType);
            },
            py::arg("include_coordinates") = true,
            py::arg("return_type") = "dict",
            py::arg("ravel") = false,
            py::arg("append_container_to_field_name") = false,
            R"doc(
Return coordinates and solution fields from every Zone.

Parameters
----------
include_coordinates : bool, default ``True``
    Include CoordinateX, CoordinateY, and CoordinateZ.
return_type : {``"dict"``, ``"list"``}, default ``"dict"``
    A dictionary is keyed by Zone name; a list follows Zone order.
ravel : bool, default ``False``
    Return flattened data arrays when true.
append_container_to_field_name : bool, default ``False``
    Prefix solution field names with their container name to avoid collisions.

Returns
-------
dict or list
    Data grouped by Zone.
)doc")
        .def(
            "assert_fields_size_coherency",
            &Tree::assertFieldsSizeCoherency,
            "Check that every Zone's fields match its vertex or cell count.")
        .def(
            "remove_empty_zones",
            &Tree::removeEmptyZones,
            "Remove empty Zones from every Base in this Tree.");
}

#endif
