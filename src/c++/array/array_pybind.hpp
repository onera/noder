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
Pure C++ array payload exposed to Python through a NumPy bridge.
)doc")

        .def(py::init<>())
        .def(py::init([](py::object object) {
            return arraybridge::arrayFromPyObject(object);
        }))

        .def("__getitem__", [](const Array& self, py::object key) {
            py::object value = arraybridge::toPyObject(self).attr("__getitem__")(key);
            return arraybridge::arrayFromPyObject(value);
        })
        .def("__setitem__", [](Array& self, py::object key, py::object value) {
            arraybridge::toPyObject(self).attr("__setitem__")(key, value);
        })
        .def("dimensions", &Array::dimensions)
        .def("size", &Array::size)
        .def("shape", &Array::shape)
        .def("strides", &Array::strides)
        .def("info", &Array::info)
        .def("getItemAtIndex", getItemAtIndex)
        .def("get_item_at_index", getItemAtIndex)
        .def("getPyArray", getPyArray)
        .def("get_py_array", getPyArray)
        .def("isNone", &Array::isNone)
        .def("is_none", &Array::isNone)
        .def("isScalar", &Array::isScalar)
        .def("is_scalar", &Array::isScalar)
        .def("isContiguous", &Array::isContiguous)
        .def("is_contiguous", &Array::isContiguous)
        .def("isContiguousInStyleC", &Array::isContiguousInStyleC)
        .def("is_contiguous_in_style_c", &Array::isContiguousInStyleC)
        .def("isContiguousInStyleFortran", &Array::isContiguousInStyleFortran)
        .def("is_contiguous_in_style_fortran", &Array::isContiguousInStyleFortran)
        .def("isWritable", &Array::isWritable)
        .def("is_writable", &Array::isWritable)
        .def("hasString", &Array::hasString)
        .def("has_string", &Array::hasString)
        .def("print", &Array::print)
        .def("getPrintString", &Array::getPrintString)
        .def("get_print_string", &Array::getPrintString)
        .def("extractString", &Array::extractString)
        .def("extract_string", &Array::extractString)
        .def("getFlatIndex", &Array::getFlatIndex)
        .def("get_flat_index", &Array::getFlatIndex)
        .def("__repr__", [](const Array& self) {
            std::ostringstream repr;
            repr << "Array(" << py::str(arraybridge::toPyObject(self).attr("__repr__")()).cast<std::string>() << ")";
            return repr.str();
        });

    bindFactoryOfArrays(m);
}
