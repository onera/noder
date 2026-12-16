#include "array/array.hpp"
#include "array/array_numpy_bridge.hpp"
#include "array/factory/factory_pybind.hpp"

void bindArray(py::module_& m) {
    auto getItemAtIndex = [](const Array& self, const size_t& flatIndex) -> py::object {
        if (self.hasDataOfType<int8_t>()) { return py::cast(self.getItemAtIndex<int8_t>(flatIndex)); }
        if (self.hasDataOfType<int16_t>()) { return py::cast(self.getItemAtIndex<int16_t>(flatIndex)); }
        if (self.hasDataOfType<int32_t>()) { return py::cast(self.getItemAtIndex<int32_t>(flatIndex)); }
        if (self.hasDataOfType<int64_t>()) { return py::cast(self.getItemAtIndex<int64_t>(flatIndex)); }
        if (self.hasDataOfType<uint8_t>()) { return py::cast(self.getItemAtIndex<uint8_t>(flatIndex)); }
        if (self.hasDataOfType<uint16_t>()) { return py::cast(self.getItemAtIndex<uint16_t>(flatIndex)); }
        if (self.hasDataOfType<uint32_t>()) { return py::cast(self.getItemAtIndex<uint32_t>(flatIndex)); }
        if (self.hasDataOfType<uint64_t>()) { return py::cast(self.getItemAtIndex<uint64_t>(flatIndex)); }
        if (self.hasDataOfType<float>()) { return py::cast(self.getItemAtIndex<float>(flatIndex)); }
        if (self.hasDataOfType<double>()) { return py::cast(self.getItemAtIndex<double>(flatIndex)); }
        if (self.hasDataOfType<std::complex<float>>()) { return py::cast(self.getItemAtIndex<std::complex<float>>(flatIndex)); }
        if (self.hasDataOfType<std::complex<double>>()) { return py::cast(self.getItemAtIndex<std::complex<double>>(flatIndex)); }
        if (self.hasDataOfType<bool>()) { return py::cast(self.getItemAtIndex<bool>(flatIndex)); }
        throw std::runtime_error("Array::getItemAtIndex unsupported array data type");
    };
    auto getPyArray = [](const Array& self) -> py::array {
        return arraybridge::toPyArray(self);
    };

    py::class_<Array, Data, std::shared_ptr<Array>>(
        m,
        "Array",
        R"doc(
Concrete array-backed Data payload. Array accepts NumPy arrays and other
NumPy-convertible values, and exposes the stored values through a NumPy bridge.
)doc")
        .def(py::init<>(), "Construct an empty Array with no payload.")
        .def(
            py::init([](py::object object) {
                return arraybridge::arrayFromPyObject(object);
            }),
            py::arg("data"),
            R"doc(
Create an Array from a NumPy-compatible value.

Parameters
----------
data : object
    ``None``, another Array, a NumPy array, a string, a numeric scalar, or
    another value accepted by ``numpy.asarray``.
)doc")
        .def(
            "__getitem__",
            [](const Array& self, py::object key) {
                py::object value = arraybridge::toPyObject(self).attr("__getitem__")(key);
                return arraybridge::arrayFromPyObject(value);
            },
            py::arg("key"),
            "Return the selected values as a new Array, using NumPy indexing.")
        .def(
            "__setitem__",
            [](Array& self, py::object key, py::object value) {
                arraybridge::toPyObject(self).attr("__setitem__")(key, value);
            },
            py::arg("key"),
            py::arg("value"),
            "Assign values at the selected indices, following NumPy assignment rules.")
        .def("dimensions", &Array::dimensions, "Return the number of array dimensions.")
        .def("size", &Array::size, "Return the total number of array elements.")
        .def("shape", &Array::shape, "Return the array shape as a list of dimension sizes.")
        .def("strides", &Array::strides, "Return the byte stride for each array dimension.")
        .def("info", &Array::info, "Return a detailed description of the array and its layout.")
        .def(
            "getItemAtIndex",
            getItemAtIndex,
            py::arg("flat_index"),
            "Return the typed scalar at a flat array index.")
        .def(
            "get_item_at_index",
            getItemAtIndex,
            py::arg("flat_index"),
            "Return the typed scalar at a flat array index.")
        .def("getPyArray", getPyArray, "Return the values as a NumPy array.")
        .def("get_py_array", getPyArray, "Return the values as a NumPy array.")
        .def("isNone", &Array::isNone, "Return whether this Array has no payload.")
        .def("is_none", &Array::isNone, "Return whether this Array has no payload.")
        .def("isScalar", &Array::isScalar, "Return whether this Array represents a scalar value.")
        .def("is_scalar", &Array::isScalar, "Return whether this Array represents a scalar value.")
        .def("isContiguous", &Array::isContiguous, "Return whether the array is contiguous in C or Fortran order.")
        .def("is_contiguous", &Array::isContiguous, "Return whether the array is contiguous in C or Fortran order.")
        .def("isContiguousInStyleC", &Array::isContiguousInStyleC, "Return whether the array is C-contiguous.")
        .def("is_contiguous_in_style_c", &Array::isContiguousInStyleC, "Return whether the array is C-contiguous.")
        .def("isContiguousInStyleFortran", &Array::isContiguousInStyleFortran, "Return whether the array is Fortran-contiguous.")
        .def("is_contiguous_in_style_fortran", &Array::isContiguousInStyleFortran, "Return whether the array is Fortran-contiguous.")
        .def("isWritable", &Array::isWritable, "Return whether the backing array permits writes.")
        .def("is_writable", &Array::isWritable, "Return whether the backing array permits writes.")
        .def("hasString", &Array::hasString, "Return whether the array stores string data.")
        .def("has_string", &Array::hasString, "Return whether the array stores string data.")
        .def(
            "print",
            &Array::print,
            py::arg("max_chars") = 80,
            "Print a compact representation, limited to ``max_chars`` characters.")
        .def(
            "getPrintString",
            &Array::getPrintString,
            py::arg("max_chars") = 80,
            "Return a compact textual representation, limited to ``max_chars`` characters.")
        .def(
            "get_print_string",
            &Array::getPrintString,
            py::arg("max_chars") = 80,
            "Return a compact textual representation, limited to ``max_chars`` characters.")
        .def("extractString", &Array::extractString, "Return the array's string value, or an empty string for non-string data.")
        .def("extract_string", &Array::extractString, "Return the array's string value, or an empty string for non-string data.")
        .def(
            "getFlatIndex",
            &Array::getFlatIndex,
            py::arg("indices"),
            "Return the flat offset for multidimensional indices in the array's contiguous memory order.")
        .def(
            "get_flat_index",
            &Array::getFlatIndex,
            py::arg("indices"),
            R"doc(
Convert multidimensional indices to a flat array offset.

Parameters
----------
indices : sequence[int]
    One index for each array dimension, in axis order.

Returns
-------
int
    Flat offset for a C- or Fortran-contiguous array.

Raises
------
ValueError
    If the array is not contiguous in C or Fortran order.
)doc")
        .def("__repr__", [](const Array& self) {
            std::ostringstream repr;
            repr << "Array(" << py::str(arraybridge::toPyObject(self).attr("__repr__")()).cast<std::string>() << ")";
            return repr.str();
        });

    bindFactoryOfArrays(m);
}
