#ifndef ZONE_PYBIND_HPP
#define ZONE_PYBIND_HPP

#include <pybind11/numpy.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "array/array.hpp"
#include "array/array_numpy_bridge.hpp"
#include "cgns/zone.hpp"

namespace py = pybind11;

namespace {

py::object pyObjectFromData(const std::shared_ptr<Data>& data) {
    if (!data || data->isNone()) {
        return py::none();
    }

    auto arrayData = std::dynamic_pointer_cast<Array>(data);
    if (arrayData) {
        return arraybridge::toPyObject(*arrayData);
    }

    return py::cast(data);
}

std::vector<std::string> fieldNamesFromPyObject(const py::object& fieldNames, const char* context) {
    if (py::isinstance<py::str>(fieldNames)) {
        return {fieldNames.cast<std::string>()};
    }

    if (py::isinstance<py::list>(fieldNames) || py::isinstance<py::tuple>(fieldNames)) {
        std::vector<std::string> names;
        py::sequence sequence = fieldNames.cast<py::sequence>();
        names.reserve(py::len(sequence));
        for (const auto& item : sequence) {
            if (!py::isinstance<py::str>(item)) {
                throw py::type_error(std::string(context) + ": field names must be strings");
            }
            names.push_back(py::reinterpret_borrow<py::str>(item).cast<std::string>());
        }
        return names;
    }

    throw py::type_error(std::string(context) + ": expected str or list/tuple of str");
}

std::vector<std::pair<std::string, double>> fieldSpecsFromPyObject(
    const py::object& inputFields,
    const char* context) {

    if (py::isinstance<py::str>(inputFields)) {
        return {{inputFields.cast<std::string>(), 0.0}};
    }

    if (py::isinstance<py::list>(inputFields) || py::isinstance<py::tuple>(inputFields)) {
        std::vector<std::pair<std::string, double>> specs;
        py::sequence sequence = inputFields.cast<py::sequence>();
        specs.reserve(py::len(sequence));
        for (const auto& item : sequence) {
            if (!py::isinstance<py::str>(item)) {
                throw py::type_error(std::string(context) + ": list items must be field-name strings");
            }
            specs.emplace_back(py::reinterpret_borrow<py::str>(item).cast<std::string>(), 0.0);
        }
        return specs;
    }

    if (py::isinstance<py::dict>(inputFields)) {
        std::vector<std::pair<std::string, double>> specs;
        py::dict dictionary = inputFields.cast<py::dict>();
        specs.reserve(dictionary.size());
        for (const auto& item : dictionary) {
            if (!py::isinstance<py::str>(item.first)) {
                throw py::type_error(std::string(context) + ": dict keys must be strings");
            }
            const std::string name = item.first.cast<std::string>();
            const double value = py::cast<double>(item.second);
            specs.emplace_back(name, value);
        }
        return specs;
    }

    throw py::type_error(std::string(context) + ": expected str, list[str], or dict[str, scalar]");
}

std::string dtypeNameFromPyObject(const py::object& dtypeObject) {
    if (dtypeObject.is_none()) {
        return "float64";
    }
    if (py::isinstance<py::str>(dtypeObject)) {
        return dtypeObject.cast<std::string>();
    }

    py::module_ np = py::module_::import("numpy");
    py::object dtype = np.attr("dtype")(dtypeObject);
    return dtype.attr("name").cast<std::string>();
}

py::object pyObjectFromDataList(
    const Zone::DataList& dataList,
    const std::vector<std::string>& fieldNames,
    const std::string& returnType,
    bool collapseSingle) {

    if (returnType == "dict") {
        py::dict output;
        const size_t size = std::min(fieldNames.size(), dataList.size());
        for (size_t i = 0; i < size; ++i) {
            output[py::str(fieldNames[i])] = pyObjectFromData(dataList[i]);
        }
        return output;
    }

    if (returnType != "list") {
        throw py::value_error("return_type must be 'list' or 'dict'");
    }

    if (collapseSingle && dataList.size() == 1) {
        return pyObjectFromData(dataList.front());
    }

    py::list output;
    for (const auto& data : dataList) {
        output.append(pyObjectFromData(data));
    }
    return output;
}

py::object pyObjectFromNamedDataList(const Zone::NamedDataList& data, const std::string& returnType) {
    if (returnType == "list") {
        py::list output;
        for (const auto& [name, value] : data) {
            (void)name;
            output.append(pyObjectFromData(value));
        }
        return output;
    }

    if (returnType == "dict") {
        py::dict output;
        for (const auto& [name, value] : data) {
            output[py::str(name)] = pyObjectFromData(value);
        }
        return output;
    }

    throw py::value_error("return_type must be 'list' or 'dict'");
}

py::object pyObjectFromCoordinates(const Zone::DataList& coordinates, const std::string& returnType) {
    if (coordinates.size() < 3) {
        throw py::value_error("coordinates accessor returned fewer than 3 arrays");
    }

    if (returnType == "list") {
        py::list output;
        output.append(pyObjectFromData(coordinates[0]));
        output.append(pyObjectFromData(coordinates[1]));
        output.append(pyObjectFromData(coordinates[2]));
        return output;
    }

    if (returnType == "dict") {
        py::dict output;
        output[py::str("CoordinateX")] = pyObjectFromData(coordinates[0]);
        output[py::str("CoordinateY")] = pyObjectFromData(coordinates[1]);
        output[py::str("CoordinateZ")] = pyObjectFromData(coordinates[2]);
        return output;
    }

    throw py::value_error("return_type must be 'list' or 'dict'");
}

std::vector<std::shared_ptr<Data>> dataListFromPyObject(const py::object& arraysObject) {
    if (!py::isinstance<py::list>(arraysObject) && !py::isinstance<py::tuple>(arraysObject)) {
        throw py::type_error("new_zone_from_arrays: arrays must be a list or tuple");
    }

    py::sequence arrays = arraysObject.cast<py::sequence>();
    std::vector<std::shared_ptr<Data>> output;
    output.reserve(py::len(arrays));
    for (const auto& item : arrays) {
        auto object = py::reinterpret_borrow<py::object>(item);
        output.push_back(std::make_shared<Array>(arraybridge::arrayFromPyObject(object)));
    }
    return output;
}

} // namespace

void bindZone(py::module_& m) {
    py::class_<Zone, Node, std::shared_ptr<Zone>>(
        m,
        "Zone",
        R"doc(
CGNS Zone helper built on top of :py:class:`noder.core.Node`.

This class provides treelab-inspired field and geometry helpers.
Not implemented on purpose: ``save`` and ``useEquation``.
)doc")
        .def(
            py::init([](const std::string& name) {
                auto zone = std::make_shared<Zone>(name);
                // Ensure ZoneType child exists for heap-managed instances.
                zone->isStructured();
                return zone;
            }),
            py::arg("name") = "Zone",
            "Construct an empty structured Zone with the given name.")
        .def("is_structured", &Zone::isStructured, "Return whether this Zone is structured.")
        .def("is_unstructured", &Zone::isUnstructured, "Return whether this Zone is unstructured.")
        .def("get_elements_types", &Zone::getElementsTypes, "Return the unique element types present in this Zone.")
        .def("dim", &Zone::dim, "Return the number of cell dimensions in this Zone.")
        .def("shape", &Zone::shape, "Return the shape of the vertex coordinate arrays.")
        .def("shape_of_coordinates", &Zone::shapeOfCoordinates, "Return the shape of a coordinate array.")
        .def("number_of_points", &Zone::numberOfPoints, "Return the number of vertices in this Zone.")
        .def("number_of_cells", &Zone::numberOfCells, "Return the number of cells in this Zone.")
        .def(
            "new_fields",
            [](Zone& zone,
               const py::object& inputFields,
               const std::string& container,
               const std::string& gridLocation,
               const py::object& dtype,
               const std::string& returnType,
               bool ravel) {
                const auto specs = fieldSpecsFromPyObject(inputFields, "new_fields");
                auto output = zone.newFields(
                    specs,
                    container,
                    gridLocation,
                    dtypeNameFromPyObject(dtype),
                    ravel);

                std::vector<std::string> names;
                names.reserve(specs.size());
                for (const auto& [name, value] : specs) {
                    (void)value;
                    names.push_back(name);
                }
                return pyObjectFromDataList(output, names, returnType, true);
            },
            py::arg("input_fields"),
            py::arg("container") = "FlowSolution",
            py::arg("grid_location") = "auto",
            py::arg("dtype") = py::str("float64"),
            py::arg("return_type") = "list",
            py::arg("ravel") = false,
            R"doc(
Create or replace named fields in a flow-solution container.

Parameters
----------
input_fields : str, list[str], tuple[str, ...], or dict[str, scalar]
    Field name or names to create. A dictionary supplies each field's initial
    scalar value; names alone are initialized to zero.
container : str, default ``"FlowSolution"``
    Flow-solution container to create or update.
grid_location : {``"auto"``, ``"Vertex"``, ``"CellCenter"``}, default ``"auto"``
    Location for new fields. Automatically selects a default for the container
    name (for example, ``FlowSolution`` uses Vertex and ``FlowSolution#Centers`` uses CellCenter).
dtype : dtype-like, default ``"float64"``
    NumPy dtype or dtype name used for created fields.
return_type : {``"list"``, ``"dict"``}, default ``"list"``
    Return data as a list or a dictionary keyed by field name. A single field
    requested with ``"list"`` is returned directly.
ravel : bool, default ``False``
    Return flattened data arrays when true.

Returns
-------
numpy.ndarray, list, or dict
    Created field data.
)doc")
        .def(
            "remove_fields",
            [](Zone& zone, const py::object& fieldNames, const std::string& container) {
                zone.removeFields(fieldNamesFromPyObject(fieldNames, "remove_fields"), container);
            },
            py::arg("field_names"),
            py::arg("container") = "FlowSolution",
            R"doc(
Remove one or more fields from a flow-solution container.

Parameters
----------
field_names : str, list[str], or tuple[str, ...]
    Name or names of the fields to remove.
container : str, default ``"FlowSolution"``
    Container from which to remove the fields. A missing container is ignored.
)doc")
        .def(
            "fields",
            [](Zone& zone,
               const py::object& fieldNames,
               const std::string& container,
               const std::string& behaviorIfNotFound,
               const py::object& dtype,
               const std::string& returnType,
               bool ravel) -> py::object {
                const auto names = fieldNamesFromPyObject(fieldNames, "fields");
                auto output = zone.fields(
                    names,
                    container,
                    behaviorIfNotFound,
                    dtypeNameFromPyObject(dtype),
                    ravel);

                if (behaviorIfNotFound == "pass" && output.empty()) {
                    return py::none();
                }
                return pyObjectFromDataList(output, names, returnType, true);
            },
            py::arg("field_names"),
            py::arg("container") = "FlowSolution",
            py::arg("behavior_if_not_found") = "create",
            py::arg("dtype") = py::str("float64"),
            py::arg("return_type") = "list",
            py::arg("ravel") = false,
            R"doc(
Return named fields from a flow-solution container.

Parameters
----------
field_names : str, list[str], or tuple[str, ...]
    Field name or names to retrieve.
container : str, default ``"FlowSolution"``
    Flow-solution container to search.
behavior_if_not_found : {``"create"``, ``"raise"``, ``"pass"``}, default ``"create"``
    Create missing fields, raise an error, or return ``None`` for missing data.
dtype : dtype-like, default ``"float64"``
    NumPy dtype or dtype name used if missing fields are created.
return_type : {``"list"``, ``"dict"``}, default ``"list"``
    Return data as a list or a dictionary keyed by field name. A single field
    requested with ``"list"`` is returned directly.
ravel : bool, default ``False``
    Return flattened data arrays when true.

Returns
-------
numpy.ndarray, list, dict, or None
    Field data, according to ``return_type`` and ``behavior_if_not_found``.
)doc")
        .def(
            "field",
            [](Zone& zone,
               const std::string& fieldName,
               const std::string& container,
               const std::string& behaviorIfNotFound,
               const py::object& dtype,
               bool ravel) {
                auto output = zone.field(
                    fieldName,
                    container,
                    behaviorIfNotFound,
                    dtypeNameFromPyObject(dtype),
                    ravel);
                return pyObjectFromData(output);
            },
            py::arg("field_name"),
            py::arg("container") = "FlowSolution",
            py::arg("behavior_if_not_found") = "create",
            py::arg("dtype") = py::str("float64"),
            py::arg("ravel") = false,
            R"doc(
Return one field from a flow-solution container.

Parameters
----------
field_name : str
    Name of the field to retrieve.
container : str, default ``"FlowSolution"``
    Flow-solution container to search.
behavior_if_not_found : {``"create"``, ``"raise"``, ``"pass"``}, default ``"create"``
    Create a zero-filled field, raise an error, or return ``None`` when absent.
dtype : dtype-like, default ``"float64"``
    NumPy dtype or dtype name used if the field is created.
ravel : bool, default ``False``
    Return a flattened data array when true.

Returns
-------
numpy.ndarray or None
    Field data, or ``None`` when ``behavior_if_not_found="pass"`` and absent.
)doc")
        .def(
            "field_array",
            [](Zone& zone,
               const std::string& fieldName,
               const std::string& container,
               const std::string& behaviorIfNotFound,
               const py::object& dtype,
               bool ravel) {
                return zone.fieldArray(
                    fieldName,
                    container,
                    behaviorIfNotFound,
                    dtypeNameFromPyObject(dtype),
                    ravel);
            },
            py::arg("field_name"),
            py::arg("container") = "FlowSolution",
            py::arg("behavior_if_not_found") = "create",
            py::arg("dtype") = py::str("float64"),
            py::arg("ravel") = false,
            R"doc(
Return one field as a ``noder.core.Array`` wrapper.

Parameters
----------
field_name : str
    Name of the field to retrieve.
container : str, default ``"FlowSolution"``
    Flow-solution container to search.
behavior_if_not_found : {``"create"``, ``"raise"``, ``"pass"``}, default ``"create"``
    Create a zero-filled field, raise an error, or return ``None`` when absent.
dtype : dtype-like, default ``"float64"``
    NumPy dtype or dtype name used if the field is created.
ravel : bool, default ``False``
    Return a flattened data array when true.

Returns
-------
noder.core.Array or None
    Array wrapper for the field, or ``None`` when it is absent and passed through.
)doc")
        .def(
            "xyz",
            [](const Zone& zone, const std::string& returnType, bool ravel) {
                return pyObjectFromCoordinates(zone.xyz(ravel), returnType);
            },
            py::arg("return_type") = "list",
            py::arg("ravel") = false,
            R"doc(
Return the X, Y, and Z coordinate arrays.

Parameters
----------
return_type : {``"list"``, ``"dict"``}, default ``"list"``
    Return coordinates as a list in X/Y/Z order or a dictionary keyed by
    ``CoordinateX``, ``CoordinateY``, and ``CoordinateZ``.
ravel : bool, default ``False``
    Return flattened arrays when true.

Returns
-------
list or dict
    The three coordinate arrays.
)doc")
        .def(
            "xy",
            [](const Zone& zone, const std::string& returnType, bool ravel) -> py::object {
                const auto values = zone.xy(ravel);
                if (returnType == "list") {
                    py::list output;
                    output.append(pyObjectFromData(values[0]));
                    output.append(pyObjectFromData(values[1]));
                    return output;
                }
                if (returnType == "dict") {
                    py::dict output;
                    output[py::str("CoordinateX")] = pyObjectFromData(values[0]);
                    output[py::str("CoordinateY")] = pyObjectFromData(values[1]);
                    return output;
                }
                throw py::value_error("return_type must be 'list' or 'dict'");
            },
            py::arg("return_type") = "list",
            py::arg("ravel") = false,
            R"doc(
Return the X and Y coordinate arrays.

Parameters
----------
return_type : {``"list"``, ``"dict"``}, default ``"list"``
    Return coordinates in X/Y order or keyed by ``CoordinateX`` and
    ``CoordinateY``.
ravel : bool, default ``False``
    Return flattened arrays when true.

Returns
-------
list or dict
    The X and Y coordinate arrays.
)doc")
        .def(
            "xz",
            [](const Zone& zone, const std::string& returnType, bool ravel) -> py::object {
                const auto values = zone.xz(ravel);
                if (returnType == "list") {
                    py::list output;
                    output.append(pyObjectFromData(values[0]));
                    output.append(pyObjectFromData(values[1]));
                    return output;
                }
                if (returnType == "dict") {
                    py::dict output;
                    output[py::str("CoordinateX")] = pyObjectFromData(values[0]);
                    output[py::str("CoordinateZ")] = pyObjectFromData(values[1]);
                    return output;
                }
                throw py::value_error("return_type must be 'list' or 'dict'");
            },
            py::arg("return_type") = "list",
            py::arg("ravel") = false,
            R"doc(
Return the X and Z coordinate arrays.

Parameters
----------
return_type : {``"list"``, ``"dict"``}, default ``"list"``
    Return coordinates in X/Z order or keyed by ``CoordinateX`` and
    ``CoordinateZ``.
ravel : bool, default ``False``
    Return flattened arrays when true.

Returns
-------
list or dict
    The X and Z coordinate arrays.
)doc")
        .def(
            "yz",
            [](const Zone& zone, const std::string& returnType, bool ravel) -> py::object {
                const auto values = zone.yz(ravel);
                if (returnType == "list") {
                    py::list output;
                    output.append(pyObjectFromData(values[0]));
                    output.append(pyObjectFromData(values[1]));
                    return output;
                }
                if (returnType == "dict") {
                    py::dict output;
                    output[py::str("CoordinateY")] = pyObjectFromData(values[0]);
                    output[py::str("CoordinateZ")] = pyObjectFromData(values[1]);
                    return output;
                }
                throw py::value_error("return_type must be 'list' or 'dict'");
            },
            py::arg("return_type") = "list",
            py::arg("ravel") = false,
            R"doc(
Return the Y and Z coordinate arrays.

Parameters
----------
return_type : {``"list"``, ``"dict"``}, default ``"list"``
    Return coordinates in Y/Z order or keyed by ``CoordinateY`` and
    ``CoordinateZ``.
ravel : bool, default ``False``
    Return flattened arrays when true.

Returns
-------
list or dict
    The Y and Z coordinate arrays.
)doc")
        .def(
            "x",
            [](const Zone& zone, bool ravel) { return pyObjectFromData(zone.x(ravel)); },
            py::arg("ravel") = false,
            "Return the X coordinate data; set ``ravel=True`` to flatten it.")
        .def(
            "y",
            [](const Zone& zone, bool ravel) { return pyObjectFromData(zone.y(ravel)); },
            py::arg("ravel") = false,
            "Return the Y coordinate data; set ``ravel=True`` to flatten it.")
        .def(
            "z",
            [](const Zone& zone, bool ravel) { return pyObjectFromData(zone.z(ravel)); },
            py::arg("ravel") = false,
            "Return the Z coordinate data; set ``ravel=True`` to flatten it.")
        .def(
            "x_array",
            &Zone::xArray,
            py::arg("ravel") = false,
            "Return the X coordinate as a ``noder.core.Array`` wrapper.")
        .def(
            "y_array",
            &Zone::yArray,
            py::arg("ravel") = false,
            "Return the Y coordinate as a ``noder.core.Array`` wrapper.")
        .def(
            "z_array",
            &Zone::zArray,
            py::arg("ravel") = false,
            "Return the Z coordinate as a ``noder.core.Array`` wrapper.")
        .def(
            "all_fields",
            [](const Zone& zone,
               bool includeCoordinates,
               const std::string& returnType,
               bool ravel,
               bool appendContainerToFieldName) {
                auto data = zone.allFields(includeCoordinates, appendContainerToFieldName, ravel);
                return pyObjectFromNamedDataList(data, returnType);
            },
            py::arg("include_coordinates") = true,
            py::arg("return_type") = "dict",
            py::arg("ravel") = false,
            py::arg("append_container_to_field_name") = false,
            R"doc(
Return the coordinates and solution fields stored in this Zone.

Parameters
----------
include_coordinates : bool, default ``True``
    Include CoordinateX, CoordinateY, and CoordinateZ.
return_type : {``"dict"``, ``"list"``}, default ``"dict"``
    Return data keyed by field name or as a list in traversal order.
ravel : bool, default ``False``
    Return flattened data arrays when true.
append_container_to_field_name : bool, default ``False``
    Prefix solution field names with their container name to avoid collisions.

Returns
-------
dict or list
    Coordinate and field data.
)doc")
        .def(
            "assert_fields_size_coherency",
            &Zone::assertFieldsSizeCoherency,
            "Check that solution fields have consistent sizes for their GridLocation.")
        .def(
            "infer_location",
            &Zone::inferLocation,
            py::arg("container"),
            R"doc(
Infer whether a flow-solution container stores vertex or cell-centered data.

Parameters
----------
container : str
    Name of a flow-solution container, such as ``"FlowSolution"``.

Returns
-------
str
    ``"Vertex"`` or ``"CellCenter"``.
)doc")
        .def("has_fields", &Zone::hasFields, "Return whether this Zone has any flow-solution containers.")
        .def(
            "get_array_shapes",
            &Zone::getArrayShapes,
            "Return the vertex and cell-center array shapes as a pair of dimension lists.")
        .def(
            "update_shape",
            &Zone::updateShape,
            "Recompute the Zone_t size data from its coordinate and field arrays.")
        .def(
            "resize_vertex_arrays",
            &Zone::resizeVertexArrays,
            py::arg("number_of_points"),
            py::arg("preserve_values") = true,
            R"doc(
Resize the coordinate and vertex-centered arrays to a new point count.

Existing values are copied up to the new length when ``preserve_values`` is
true; added entries are zero-filled. Cell-centered containers are not supported.

Parameters
----------
number_of_points : int
    New number of vertices for each one-dimensional array.
preserve_values : bool, default ``True``
    Preserve values that fit within the new size.
)doc")
        .def("is_empty", &Zone::isEmpty, "Return whether this Zone has no coordinate arrays with data.")
        .def(
            "boundaries",
            &Zone::boundaries,
            "Return the structured Zone's boundary Zones in I/J/K min/max order.")
        .def(
            "boundary",
            &Zone::boundary,
            py::arg("index") = "i",
            py::arg("bound") = "min",
            R"doc(
Extract one boundary face from a structured Zone.

Parameters
----------
index : {``"i"``, ``"j"``, ``"k"``}, default ``"i"``
    Coordinate axis normal to the requested face. The axis must exist in the
    Zone dimension.
bound : {``"min"``, ``"max"``}, default ``"min"``
    Select the minimum or maximum side of the axis.

Returns
-------
noder._cgns.Zone
    New boundary Zone containing sliced coordinates and fields.
)doc")
        .def("imin", &Zone::imin, "Return the minimum-I boundary Zone.")
        .def("imax", &Zone::imax, "Return the maximum-I boundary Zone.")
        .def("jmin", &Zone::jmin, "Return the minimum-J boundary Zone.")
        .def("jmax", &Zone::jmax, "Return the maximum-J boundary Zone.")
        .def("kmin", &Zone::kmin, "Return the minimum-K boundary Zone.")
        .def("kmax", &Zone::kmax, "Return the maximum-K boundary Zone.");

    m.def(
        "new_zone_from_arrays",
        [](const std::string& name, const std::vector<std::string>& arrayNames, const py::object& arrays) {
            return newZoneFromArrays(name, arrayNames, dataListFromPyObject(arrays));
        },
        py::arg("name"),
        py::arg("array_names"),
        py::arg("arrays"),
        R"doc(
Construct a structured CGNS Zone from a sequence of array names and arrays.

Parameters
----------
name : str
    Name assigned to the new Zone.
array_names : sequence[str]
    Names corresponding one-to-one with ``arrays``. The names ``"x"``,
    ``"y"`` and ``"z"`` are shortcuts for ``CoordinateX``, ``CoordinateY``
    and ``CoordinateZ``. Other names are stored in ``FlowSolution``.
arrays : list[array-like] or tuple[array-like, ...]
    Non-empty list or tuple of NumPy arrays or array-compatible values. Each
    array must have the same shape as the others. For CGNS data, provide
    Fortran-contiguous arrays (for example, ``np.asfortranarray(values)``).

Returns
-------
noder._cgns.Zone
    A structured Zone containing the coordinates and fields.

Raises
------
ValueError
    If the sequences have different lengths, contain no arrays, contain
    ``None``, or have arrays with different shapes.
TypeError
    If ``arrays`` is not a list or tuple.
)doc");
}

#endif
