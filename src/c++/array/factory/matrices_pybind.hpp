# ifndef ARRAY_FACTORY_MATRICES_PYBIND_HPP
# define ARRAY_FACTORY_MATRICES_PYBIND_HPP

# include <pybind11/pybind11.h>
# include "utils/template_dispatcher.hpp"
# include "array/factory/matrices.hpp"


using namespace arrayfactory;


void bindFactoryOfMatricesArrays(py::module_ &m) {

    m.def("full", [](
        const std::vector<size_t>& shape,
        py::object fillValue,
        const std::string& dtype,
        const char order) {
            return utils::dispatchByTypeName(
                dtype,
                utils::ScalarTypes{},
                [&](auto typeTag) {
                    using T = typename decltype(typeTag)::type;
                    return full<T>(shape, fillValue.cast<T>(), order);
                });
        },
        py::arg("shape"),
        py::arg("fill_value"),
        py::arg("dtype") = "double",
        py::arg("order") = 'C',
        R"doc(
Allocate a numeric Array filled with one value.

Parameters
----------
shape : sequence[int]
    Length of each array dimension. An empty sequence creates a scalar.
fill_value : scalar
    Value used to initialize every element. It must be convertible to ``dtype``.
dtype : str, optional
    Output scalar type, such as ``"int32"``, ``"float"`` (float32), or
    ``"double"`` (float64). Defaults to ``"double"``. See
    :ref:`factory-dtype-options` for all accepted names and operation support.
order : str, optional
    Memory layout, ``"C"`` (row-major) or ``"F"`` (Fortran/column-major).
    Defaults to ``"C"``.

Returns
-------
Array
    Initialized array with the requested shape, dtype, and memory order.

Raises
------
ValueError
    If ``dtype`` or ``order`` is unsupported, or ``fill_value`` cannot be
    converted to the requested type.

)doc"
    );

    m.def("empty", [](
        const std::vector<size_t>& shape,
        const std::string& dtype,
        const char order) {
            return utils::dispatchByTypeName(
                dtype,
                utils::ScalarTypes{},
                [&](auto typeTag) {
                    using T = typename decltype(typeTag)::type;
                    return empty<T>(shape, order);
                });
        },
        py::arg("shape"),
        py::arg("dtype") = "double",
        py::arg("order") = 'C',
        R"doc(
Allocate an uninitialized numeric Array.

Parameters
----------
shape : sequence[int]
    Length of each array dimension. An empty sequence creates a scalar.
dtype : str, optional
    Output scalar type, such as ``"int32"``, ``"float"`` (float32), or
    ``"double"`` (float64). Defaults to ``"double"``. See
    :ref:`factory-dtype-options` for all accepted names and operation support.
order : str, optional
    Memory layout, ``"C"`` (row-major) or ``"F"`` (Fortran/column-major).
    Defaults to ``"C"``.

Returns
-------
Array
    Array whose values are uninitialized and must be assigned before reading.

Raises
------
ValueError
    If ``dtype`` or ``order`` is unsupported.

)doc"
    );

    m.def("compute_strides_in_order_c", [](
        const std::vector<size_t>& shape,
        const std::string& dtype) {
            return utils::dispatchByTypeName(
                dtype,
                utils::ScalarTypes{},
                [&](auto typeTag) {
                    using T = typename decltype(typeTag)::type;
                    return computeStridesInOrderC<T>(shape);
                });
        },
        py::arg("shape"),
        py::arg("dtype") = "double",
        R"doc(
Compute C-order byte strides for a shape and dtype.

Parameters
----------
shape : sequence[int]
    Length of each array dimension.
dtype : str, optional
    Scalar type used to determine the item size in bytes, such as
    ``"int32"`` or ``"double"``. Defaults to ``"double"``. See
    :ref:`factory-dtype-options` for all accepted names and operation support.

Returns
-------
list[int]
    Strides in bytes, one per dimension.
)doc"
    );

    m.def("compute_strides_in_order_f", [](
        const std::vector<size_t>& shape,
        const std::string& dtype) {
            return utils::dispatchByTypeName(
                dtype,
                utils::ScalarTypes{},
                [&](auto typeTag) {
                    using T = typename decltype(typeTag)::type;
                    return computeStridesInOrderF<T>(shape);
                });
        },
        py::arg("shape"),
        py::arg("dtype") = "double",
        R"doc(
Compute Fortran-order byte strides for a shape and dtype.

Parameters
----------
shape : sequence[int]
    Length of each array dimension.
dtype : str, optional
    Scalar type used to determine the item size in bytes, such as
    ``"int32"`` or ``"double"``. Defaults to ``"double"``. See
    :ref:`factory-dtype-options` for all accepted names and operation support.

Returns
-------
list[int]
    Strides in bytes, one per dimension.
)doc"
    );

    m.def("zeros", [](
        const std::vector<size_t>& shape,
        const std::string& dtype,
        const char order) {
            return utils::dispatchByTypeName(
                dtype,
                utils::ScalarTypes{},
                [&](auto typeTag) {
                    using T = typename decltype(typeTag)::type;
                    return zeros<T>(shape, order);
                });
        },
        py::arg("shape"),
        py::arg("dtype") = "double",
        py::arg("order") = 'C',
        R"doc(
Allocate a zero-initialized numeric Array.

Parameters
----------
shape : sequence[int]
    Length of each array dimension. An empty sequence creates a scalar.
dtype : str, optional
    Output scalar type, such as ``"int32"``, ``"float"`` (float32), or
    ``"double"`` (float64). Defaults to ``"double"``. See
    :ref:`factory-dtype-options` for all accepted names and operation support.
order : str, optional
    Memory layout, ``"C"`` (row-major) or ``"F"`` (Fortran/column-major).
    Defaults to ``"C"``.

Returns
-------
Array
    Array of zeros with the requested shape, dtype, and memory order.

)doc"
    );

    m.def("ones", [](
        const std::vector<size_t>& shape,
        const std::string& dtype,
        const char order) {
            return utils::dispatchByTypeName(
                dtype,
                utils::ScalarTypes{},
                [&](auto typeTag) {
                    using T = typename decltype(typeTag)::type;
                    return ones<T>(shape, order);
                });
        },
        py::arg("shape"),
        py::arg("dtype") = "double",
        py::arg("order") = 'C',
        R"doc(
Allocate a numeric Array filled with ones.

Parameters
----------
shape : sequence[int]
    Length of each array dimension. An empty sequence creates a scalar.
dtype : str, optional
    Output scalar type, such as ``"int32"``, ``"float"`` (float32), or
    ``"double"`` (float64). Defaults to ``"double"``. See
    :ref:`factory-dtype-options` for all accepted names and operation support.
order : str, optional
    Memory layout, ``"C"`` (row-major) or ``"F"`` (Fortran/column-major).
    Defaults to ``"C"``.

Returns
-------
Array
    Array of ones with the requested shape, dtype, and memory order.

)doc"
    );

}

# endif
