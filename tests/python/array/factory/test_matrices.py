import pytest
import numpy as np
from noder.core import Array, factory
import noder.array.data_types as dtypes

def assert_contiguity_coherent(array, order):
    npy_array = array.getPyArray()
    if len(npy_array.shape)== 1:
        assert npy_array.flags['C_CONTIGUOUS']
        assert npy_array.flags['F_CONTIGUOUS']

    elif order == 'C':
        assert npy_array.flags['C_CONTIGUOUS']
        assert not npy_array.flags['F_CONTIGUOUS']
    
    elif order == 'F':
        assert not npy_array.flags['C_CONTIGUOUS']
        assert npy_array.flags['F_CONTIGUOUS']
    
    else:
        raise ValueError('contiguity incoherency')

@pytest.mark.parametrize("dtype", dtypes.scalar_types)
@pytest.mark.parametrize("order", ['C','F'])
@pytest.mark.parametrize("shape",[[5],[3,2],[4,3,2]])
def test_zeros(dtype,order,shape):
    array = factory.zeros(shape, dtype=dtype, order=order)

    expected = np.zeros(shape,order=order)

    assert_contiguity_coherent(array,order)
    assert np.allclose(array.getPyArray(), expected)
    assert array.getPyArray().dtype == np.dtype(dtypes.to_numpy_dtype[dtype])
    assert array.size() == np.prod(shape)

@pytest.mark.parametrize("dtype", dtypes.scalar_types)
@pytest.mark.parametrize("order", ['C','F'])
@pytest.mark.parametrize("shape",[[5],[3,2],[4,3,2]])
def test_ones(dtype,order,shape):
    array = factory.ones(shape, dtype=dtype, order=order)

    expected = np.ones(shape,order=order)

    assert_contiguity_coherent(array,order)
    assert np.allclose(array.getPyArray(), expected)
    assert array.getPyArray().dtype == np.dtype(dtypes.to_numpy_dtype[dtype])
    assert array.size() == np.prod(shape)

@pytest.mark.parametrize("dtype", dtypes.floating_and_integral_types)
@pytest.mark.parametrize("order", ['C','F'])
@pytest.mark.parametrize("shape",[[5],[3,2],[4,3,2]])
def test_full(dtype,order,shape):
    value = 2
    array = factory.full(shape, value, dtype=dtype, order=order)

    expected = np.full(shape, value,order=order)

    assert_contiguity_coherent(array,order)
    assert np.allclose(array.getPyArray(), expected)
    assert array.size() == np.prod(shape)

@pytest.mark.parametrize("dtype", dtypes.scalar_types)
@pytest.mark.parametrize("order", ['C','F'])
@pytest.mark.parametrize("shape",[[5],[3,2],[4,3,2]])
def test_empty(dtype,order,shape):
    array = factory.empty(shape, dtype=dtype, order=order)

    assert_contiguity_coherent(array,order)
    assert array.size() == np.prod(shape)

if __name__ == '__main__':
    test_zeros("float")
