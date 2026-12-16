# ifndef FACTORY_PYBIND_HPP
# define FACTORY_PYBIND_HPP

# include "strings_pybind.hpp"
# include "vectors_pybind.hpp"
# include "matrices_pybind.hpp"

void bindFactoryOfArrays(py::module_ &m) {
    py::module_ factory = m.def_submodule(
        "factory",
        R"doc(
Array construction helpers. Numeric functions accept a ``dtype`` argument
instead of exposing a separate function for every data type. The supported
dtype names match :mod:`noder.array.data_types`.

)doc");

    bindFactoryOfArraysFromStrings(factory);

    bindFactoryOfVectorArrays(factory);

    bindFactoryOfMatricesArrays(factory);

}

# endif
