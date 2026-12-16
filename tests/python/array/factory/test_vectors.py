import pytest
import numpy as np
from noder.core import Array, factory
import noder.array.data_types as dtypes


@pytest.mark.parametrize("dtype", dtypes.floating_and_integral_types)
def test_uniform_from_step_positive_step(dtype):
    result = factory.uniform_from_step(0, 10, 2, dtype=dtype)
    
    expected = np.array([0,2,4,6,8],dtype=dtypes.to_numpy_dtype[dtype])

    assert result.size() == expected.size
    assert np.allclose(result.getPyArray(),expected)


@pytest.mark.parametrize("dtype", dtypes.floating_and_integral_types)
def test_uniform_from_step_negative_step(dtype):
    result = factory.uniform_from_step(10, 0, -2, dtype=dtype)
    
    expected = np.array([10,8,6,4,2],dtype=dtypes.to_numpy_dtype[dtype])

    assert result.size() == expected.size
    assert np.allclose(result.getPyArray(),expected)


def test_uniform_from_step_zero_step():

    try:
        result = factory.uniform_from_step(0, 10, 0, dtype="int32")
    except ValueError as e:
        assert str(e) == "step must not be zero"


def test_uniform_from_step_incoherent_step():

    try:
        result = factory.uniform_from_step(10, 0, 1, dtype="int32")
    except ValueError as e:
        assert str(e) == "incoherent set of start, stop, step"


@pytest.mark.parametrize("dtype", dtypes.floating_types)
def test_uniform_from_count_endpoint_true(dtype):
    count = 5
    result = factory.uniform_from_count(0, 1, count, True, dtype=dtype)

    expected = np.array([0.0, 0.25, 0.50, 0.75, 1.0],dtype=dtypes.to_numpy_dtype[dtype])

    assert np.allclose(result.getPyArray(), expected)
    

@pytest.mark.parametrize("dtype", dtypes.floating_types)
def test_uniform_from_count_endpoint_false(dtype):
    count = 5
    result = factory.uniform_from_count(0, 1, count, False, dtype=dtype)

    expected = np.array([0, 0.2, 0.4, 0.6, 0.8],dtype=dtypes.to_numpy_dtype[dtype])

    assert np.allclose(result.getPyArray(), expected)

@pytest.mark.parametrize("dtype", dtypes.floating_types)
def test_uniform_from_count_rejects_zero(dtype):
    try:
        result = factory.uniform_from_count(0, 1, 0, True, dtype=dtype)
    except ValueError as e:
        assert str(e) == "num must be at least 2"


@pytest.mark.parametrize("dtype", dtypes.floating_types)
def test_uniform_from_count_rejects_one(dtype):
    try:
        result = factory.uniform_from_count(0, 1, 1, True, dtype=dtype)
    except ValueError as e:
        assert str(e) == "num must be at least 2"


@pytest.mark.parametrize("dtype", dtypes.floating_types)
def test_uniform_from_count_floating_point_values(dtype):
    count = 5
    result = factory.uniform_from_count(0, 2, count, True, dtype=dtype)

    expected = np.array([0, 0.5, 1.0, 1.5, 2.0],dtype=dtypes.to_numpy_dtype[dtype])
    assert np.allclose(result.getPyArray(), expected)
