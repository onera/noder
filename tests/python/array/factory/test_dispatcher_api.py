"""Tests for the public ArrayFactory dispatcher surface."""

import pytest

import noder
from noder.core import factory


def test_numeric_factory_functions_dispatch_on_dtype():
    assert factory.zeros((2,), dtype="int16").get_py_array().dtype.name == "int16"
    assert factory.ones((2,), dtype="float").get_py_array().dtype.name == "float32"
    assert factory.uniform_from_step(0, 3, 1, dtype="uint8").get_py_array().dtype.name == "uint8"
    assert factory.uniform_from_count(0, 1, 3, dtype="float").get_py_array().dtype.name == "float32"
    assert noder.zeros((2,), dtype="int8").get_py_array().dtype.name == "int8"


def test_factory_rejects_unsupported_dtype():
    with pytest.raises(ValueError, match="unsupported dtype 'complex64'"):
        factory.zeros((2,), dtype="complex64")


def test_factory_exposes_snake_case_dispatchers_without_typed_aliases():
    assert hasattr(factory, "uniform_from_step")
    assert hasattr(factory, "array_from_string")
    assert not hasattr(factory, "zeros_int32")
    assert not hasattr(factory, "uniformFromStep_int32")
