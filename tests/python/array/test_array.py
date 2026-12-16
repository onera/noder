import pytest
import numpy as np
from noder.core import Array, factory
import noder.array.data_types as dtypes


def test_constructorEmpty():
    array = Array()

def test_constructorPyArray():
    pyarray = np.array([1,2,3],dtype=int)
    array = Array(pyarray)

def test_constructorPyNone():
    array = Array(None)

def test_constructorString():
    array = Array("test string")

def test_constructorAnotherArray():
    other = Array("test string")
    array = Array(other)

def test_getArrayProperties():
    array = factory.zeros([3, 3], dtype="int8", order="C")
    
    assert array.dimensions() == 2
    assert array.size() == 9
    assert array.shape()[0] == 3
    assert array.shape()[1] == 3
    assert len(array.strides()) == 2

def test_sharingData():
    pyarray = np.array([0,0], dtype=np.int32)
    array0 = Array(pyarray)
    array1 = array0
    array2 = Array(array1)

    pyarray[0] = 1
    for array in (array0, array1, array2):
        assert array.getItemAtIndex(0) == 1

    secondItem = array1.getItemAtIndex(1) # note this makes copy in Python
    pyarray[1] = 2

    assert secondItem != pyarray[1]


def test_snake_case_methods_match_legacy_names():
    array = Array(np.array([1.0, 2.0, 3.0]))

    assert array.get_item_at_index(1) == array.getItemAtIndex(1)
    np.testing.assert_array_equal(array.get_py_array(), array.getPyArray())
    assert array.is_none() == array.isNone()
    assert array.is_scalar() == array.isScalar()
    assert array.is_contiguous() == array.isContiguous()
    assert array.is_contiguous_in_style_c() == array.isContiguousInStyleC()
    assert array.is_contiguous_in_style_fortran() == array.isContiguousInStyleFortran()
    assert array.is_writable() == array.isWritable()
    assert array.has_string() == array.hasString()
    assert array.get_print_string(40) == array.getPrintString(40)
    assert array.extract_string() == array.extractString()
    assert array.get_flat_index((1,)) == array.getFlatIndex((1,))

def test_arrayWithStringHasStringTrue():
    array = Array("test string")
    assert array.hasString()

def test_arrayWithUnicodeStringHasStringTrue():
    array = Array("Λουίς")
    assert array.hasString()

def test_arrayEmptyHasStringFalse():
    array = Array()
    assert not array.hasString()

def test_arrayWithNumbersHasStringFalse():
    array = factory.uniform_from_step(0.0, 5.0, 1.0, dtype="int8")
    assert not array.hasString()

def test_isNone():
    array = Array()
    assert array.isNone()

def test_arrayWithNumbersIsNotNone():
    array = factory.zeros((2,), dtype="int8", order="C")
    assert not array.isNone()

def test_arrayWithStringIsNotNone():
    array = Array("test string")
    assert not array.isNone()

def test_arrayWithNumberOfSizeZeroIsNone():
    array = factory.zeros((0,), dtype="int8", order="C")
    assert array.isNone()

@pytest.mark.parametrize("dtype", dtypes.scalar_types)
def test_isScalar(dtype):

    nullArray = Array()
    assert not nullArray.isScalar()

    zeroSizeArray = factory.zeros([0], dtype=dtype, order="C")
    assert not zeroSizeArray.isScalar()

    scalarArray = factory.zeros([1], dtype=dtype, order="C")
    assert scalarArray.isScalar()

    directBooleanArray = Array(True)
    assert directBooleanArray.isScalar()

    directIntegerArray = Array(12)
    assert directIntegerArray.isScalar()

    directFloatArray = Array(3.14159)
    assert directFloatArray.isScalar()

    vectorArray = factory.zeros([2], dtype=dtype, order="C")
    assert not vectorArray.isScalar()

    matrixArray = factory.zeros([3, 3], dtype=dtype, order="C")
    assert not matrixArray.isScalar()

def test_isScalar_string():
    stringArray = Array("test string")
    assert not stringArray.isScalar()


@pytest.mark.parametrize("dtype", dtypes.scalar_types)
@pytest.mark.parametrize("order", ['C','F'])
@pytest.mark.parametrize("dims", range(1,4))
def test_contiguity(dtype, order, dims):
    array = factory.zeros([3] * dims, dtype=dtype, order=order)
    
    if dims < 2:
        assert array.isContiguousInStyleC()
        assert array.isContiguousInStyleFortran()
        assert array.isContiguous()

    elif order=='C':
        assert array.isContiguousInStyleC()
        assert not array.isContiguousInStyleFortran()
        assert array.isContiguous()

    else:
        assert not array.isContiguousInStyleC()
        assert array.isContiguousInStyleFortran()
        assert array.isContiguous()

def test_nonContiguous():
    array = factory.zeros((3, 3), dtype="int8", order="C")
    non_contiguous_pyarray = array.getPyArray()[1:3,1:3]
    subarray = Array(non_contiguous_pyarray)
    assert not subarray.isContiguous()


def test_read_only_numpy_array_remains_read_only():
    values = np.arange(3.0)
    values.setflags(write=False)

    array = Array(values)

    assert not array.isWritable()
    assert array.getItemAtIndex(1) == 1.0
    assert not array.getPyArray().flags.writeable
    with pytest.raises(ValueError):
        array[0] = 4.0
