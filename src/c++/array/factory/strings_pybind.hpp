# ifndef ARRAY_FACTORY_STRINGS_PYBIND_HPP
# define ARRAY_FACTORY_STRINGS_PYBIND_HPP

# include <pybind11/pybind11.h>
# include "array/factory/strings.hpp"

using namespace arrayfactory;

void bindFactoryOfArraysFromStrings(py::module_ &m) {

    m.def(
        "array_from_string",
        &arrayFromString,
        py::arg("text"),
        R"doc(
Convert UTF-8 text into a string-backed :py:class:`noder.core.Array`.

Parameters
----------
text : str
    Input UTF-8 text.

Returns
-------
Array
    String payload array.

)doc");

    m.def(
        "array_from_unicode_string",
        &arrayFromUnicodeString,
        py::arg("text"),
        R"doc(
Convert text into a Unicode (``U`` dtype) :py:class:`noder.core.Array`.

Parameters
----------
text : str
    Input text.

Returns
-------
Array
    Unicode payload array.

)doc");

}

# endif // ARRAY_FACTORY_STRINGS_PYBIND_HPP
