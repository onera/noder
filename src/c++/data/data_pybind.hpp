# include "data/data.hpp"
# include "array/array.hpp"
# include "array/array_numpy_bridge.hpp"

# include <pybind11/numpy.h>
# include <pybind11/pybind11.h>

namespace py = pybind11;

void bindData(py::module_ &m) {
    py::class_<Data, std::shared_ptr<Data>>(
        m,
        "Data",
        R"doc(
Abstract payload interface used by :py:class:`noder.core.Node`.

This class is normally returned by :py:meth:`noder.core.Node.data` and most
concrete payloads are :py:class:`noder.core.Array`.

)doc")
    .def("hasString", &Data::hasString, R"doc(
Check whether this payload represents a string-like value.

Returns
-------
bool
    ``True`` when the payload stores string-compatible data.

)doc")
    .def("has_string", &Data::hasString, "Return whether this payload contains string data.")
    .def("isNone", &Data::isNone, R"doc(
Check whether this payload is empty (None-like).

Returns
-------
bool
    ``True`` when payload is considered empty.

)doc")
    .def("is_none", &Data::isNone, "Return whether this payload is empty or None-like.")
    .def("isScalar", &Data::isScalar, R"doc(
Check whether this payload is a scalar numeric value.

Returns
-------
bool
    ``True`` when payload corresponds to a scalar.

)doc")
    .def("is_scalar", &Data::isScalar, "Return whether this payload represents a scalar value.")
    .def("dimensions", &Data::dimensions, "Return the number of dimensions in this payload.")
    .def("size", &Data::size, "Return the total number of elements in this payload.")
    .def("shape", &Data::shape, "Return the payload shape as a list of dimension sizes.")
    .def("dtype", &Data::dtype, "Return the payload's NumPy-style dtype name.")
    .def("info", &Data::info, "Return a detailed description of this payload.")
    .def("short_info", &Data::shortInfo, "Return a compact description of this payload.")
    .def("getPyArray", [](const Data& self) -> py::array {
        const auto* array = dynamic_cast<const Array*>(&self);
        if (!array) {
            throw py::type_error("getPyArray is only available for Array-backed data");
        }
        return arraybridge::toPyArray(*array);
    }, R"doc(
Return this payload as a NumPy array when it is Array-backed.

Returns
-------
numpy.ndarray
    View/copy of the payload exposed through NumPy.
)doc")
    .def("get_py_array", [](const Data& self) -> py::array {
        const auto* array = dynamic_cast<const Array*>(&self);
        if (!array) {
            throw py::type_error("get_py_array is only available for Array-backed data");
        }
        return arraybridge::toPyArray(*array);
    }, R"doc(
Return this payload as a NumPy array when it is backed by ``Array``.

Returns
-------
numpy.ndarray
    View or copy of the payload exposed through NumPy.

Raises
------
TypeError
    If this payload is not backed by ``Array``.
)doc")
    .def("extractString", &Data::extractString, R"doc(
Extract the payload as a Python string.

Returns
-------
str
    UTF-8 string representation of the payload.

)doc")
    .def("extract_string", &Data::extractString, "Return the payload converted to a Python string.");
}
