#ifndef BASE_PYBIND_HPP
#define BASE_PYBIND_HPP

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "cgns/base.hpp"
#include "cgns/cgns_pybind_utils.hpp"

namespace py = pybind11;

void bindBase(py::module_& m) {
    py::class_<Base, Node, std::shared_ptr<Base>>(
        m,
        "Base",
        R"doc(
CGNS Base helper built on top of :py:class:`noder.core.Node`.

This class provides treelab-inspired zone aggregation helpers.
)doc")
        .def(
            py::init<const std::string&>(),
            py::arg("name") = "Base",
            "Construct a Base with the given name and default 3D dimensions.")
        .def("dim", &Base::dim, "Return this Base's cell dimension.")
        .def("physical_dimension", &Base::physicalDimension, "Return this Base's physical dimension.")
        .def(
            "set_cell_dimension",
            &Base::setCellDimension,
            py::arg("cell_dimension"),
            R"doc(
Set the cell dimension while preserving the physical dimension.

Parameters
----------
cell_dimension : int
    Number of dimensions used to describe cells.
)doc")
        .def(
            "set_physical_dimension",
            &Base::setPhysicalDimension,
            py::arg("physical_dimension"),
            R"doc(
Set the physical dimension while preserving the cell dimension.

Parameters
----------
physical_dimension : int
    Number of coordinate dimensions used to embed the mesh.
)doc")
        .def("zones", &Base::zones, "Return the direct Zone children in Base order.")
        .def("is_structured", &Base::isStructured, "Return whether all Zones in this Base are structured.")
        .def("is_unstructured", &Base::isUnstructured, "Return whether all Zones in this Base are unstructured.")
        .def("is_hybrid", &Base::isHybrid, "Return whether this Base contains mixed or otherwise non-uniform Zone types.")
        .def("number_of_points", &Base::numberOfPoints, "Return the total number of vertices across all Zones.")
        .def("number_of_cells", &Base::numberOfCells, "Return the total number of cells across all Zones.")
        .def("number_of_zones", &Base::numberOfZones, "Return the number of direct Zone children.")
        .def("get_elements_types", &Base::getElementsTypes, "Return the unique element types used by the Zones.")
        .def(
            "new_fields",
            [](Base& base,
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

                auto output = base.newFields(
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
            [](Base& base,
               const py::object& fieldNames,
               const std::string& container,
               const std::string& behaviorIfNotFound,
               const py::object& dtype,
               const std::string& returnType,
               bool ravel) {
                const auto names = cgns_pybind_utils::fieldNamesFromObject(fieldNames, "fields");
                auto output = base.fields(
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
            [](const Base& base,
               bool includeCoordinates,
               const std::string& returnType,
               bool ravel,
               bool appendContainerToFieldName) {
                auto output = base.allFields(includeCoordinates, appendContainerToFieldName, ravel);
                return cgns_pybind_utils::aggregatedNamedDataListToObject(output, returnType);
            },
            py::arg("include_coordinates") = true,
            py::arg("return_type") = "dict",
            py::arg("ravel") = false,
            py::arg("append_container_to_field_name") = false,
            R"doc(
Return coordinates and solution fields from every Zone in this Base.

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
            &Base::assertFieldsSizeCoherency,
            "Check that every Zone's fields match its vertex or cell count.")
        .def(
            "remove_empty_zones",
            &Base::removeEmptyZones,
            "Remove empty Zones from this Base and update its dimensions.")
        .def(
            "update_dimensions_from_zones",
            &Base::updateDimensionsFromZones,
            "Infer cell and physical dimensions from this Base's Zones.");

    m.def(
        "new_base",
        &newBase,
        py::arg("name"),
        py::arg("zones"),
        R"doc(
Construct a CGNS ``Base`` from a sequence of zones.

Parameters
----------
name : str
    Name assigned to the new Base.
zones : sequence[noder._cgns.Zone]
    Zones to attach to the Base. Their cell dimensions must be coherent.

Returns
-------
noder._cgns.Base
    The new Base, with cell and physical dimensions inferred from its zones.

Raises
------
ValueError
    If the zone dimensions cannot be combined into coherent Base dimensions.
TypeError
    If a supplied zone is not a Zone.
)doc");
}

#endif
