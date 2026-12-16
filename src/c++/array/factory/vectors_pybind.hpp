# ifndef ARRAY_FACTORY_VECTORS_PYBIND_HPP
# define ARRAY_FACTORY_VECTORS_PYBIND_HPP

# include <pybind11/pybind11.h>
# include "utils/template_dispatcher.hpp"
# include "array/factory/vectors.hpp"

using namespace arrayfactory;

void bindFactoryOfVectorArrays(py::module_ &m) {

    m.def("uniform_from_step", [](
        const double start,
        const double stop,
        const double step,
        const std::string& dtype) {
            return utils::dispatchByTypeName(
                dtype,
                utils::FloatingAndIntegralTypes{},
                [=](auto typeTag) {
                    using T = typename decltype(typeTag)::type;
                    return uniformFromStep<T>(start, stop, step);
                });
        },
        py::arg("start"),
        py::arg("stop"),
        py::arg("step") = 1.0,
        py::arg("dtype") = "double",
        R"doc(
Build a uniformly spaced one-dimensional Array using a fixed step.

The values start at ``start`` and stop before ``stop``. ``dtype`` selects the
stored scalar type; integer types truncate values that are not whole numbers.

Parameters
----------
start : float
    First value in the sequence.
stop : float
    Sequence boundary, which is excluded.
step : float, optional
    Distance between values. Defaults to ``1.0``; it must be nonzero and point
    from ``start`` toward ``stop``.
dtype : str, optional
    Output scalar type, such as ``"int32"``, ``"float"`` (float32), or
    ``"double"`` (float64). Defaults to ``"double"``. See
    :ref:`factory-dtype-options` for all accepted names and operation support.

Returns
-------
Array
    New one-dimensional numeric array with the requested dtype.

Raises
------
ValueError
    If ``step`` is zero, points away from ``stop``, or ``dtype`` is unsupported.

)doc"
    );

    m.def("uniform_from_count", [](
        const double start,
        const double stop,
        const size_t num,
        const bool endpoint,
        const std::string& dtype) {
            return utils::dispatchByTypeName(
                dtype,
                utils::FloatingTypes{},
                [=](auto typeTag) {
                    using T = typename decltype(typeTag)::type;
                    return uniformFromCount<T>(start, stop, num, endpoint);
                });
        },
        py::arg("start"),
        py::arg("stop"),
        py::arg("num"),
        py::arg("endpoint") = true,
        py::arg("dtype") = "double",
        R"doc(
Build a uniformly spaced one-dimensional Array with a fixed number of points.

Parameters
----------
start : float
    First value in the sequence.
stop : float
    Boundary used to compute the spacing.
num : int
    Number of points. Must be at least two.
endpoint : bool, optional
    Include ``stop`` as the final point when true. Defaults to ``True``.
dtype : str, optional
    Output floating-point type: ``"float"`` (float32) or ``"double"``
    (float64). Defaults to ``"double"``. See :ref:`factory-dtype-options` for
    all accepted names and operation support.

Returns
-------
Array
    New one-dimensional floating-point array with the requested dtype.

Raises
------
ValueError
    If ``num`` is less than two or ``dtype`` is unsupported.

)doc"
    );
}

# endif
