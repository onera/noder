"""Executable examples for payload and convenience-array methods."""

import pytest

pytestmark = pytest.mark.doc


@pytest.mark.doc_example(target="noder.core.Array.isContiguousInStyleC")
@pytest.mark.doc_example(target="noder.core.Array.is_contiguous_in_style_c")
@pytest.mark.doc_example(target="noder.core.Array.isWritable")
@pytest.mark.doc_example(target="noder.core.Array.is_writable")
def test_core_array_c_layout_and_writability():
    # docs:start array_c_layout_and_writability
    import numpy as np

    from noder.core import Array

    values = np.arange(6, dtype=np.int32).reshape(2, 3)
    array = Array(values)
    assert array.is_contiguous_in_style_c()
    assert array.is_writable()
    # docs:end array_c_layout_and_writability


@pytest.mark.doc_example(target="noder.core.Data.dimensions")
@pytest.mark.doc_example(target="noder.core.Data.size")
@pytest.mark.doc_example(target="noder.core.Data.shape")
@pytest.mark.doc_example(target="noder.core.Data.dtype")
@pytest.mark.doc_example(target="noder.core.Data.info")
@pytest.mark.doc_example(target="noder.core.Data.short_info")
@pytest.mark.doc_example(target="noder.core.Data.getPyArray")
@pytest.mark.doc_example(target="noder.core.Data.get_py_array")
def test_data_array_metadata_and_numpy_view():
    # docs:start data_array_metadata
    import numpy as np

    from noder import new_node

    node = new_node("values", "DataArray_t", np.array([[1, 2], [3, 4]], dtype=np.int16))
    data = node.data()

    assert data.dimensions() == 2
    assert data.size() == 4
    assert data.shape() == [2, 2]
    assert data.dtype() == "int16"
    assert "int16" in data.info()
    assert data.short_info().startswith("Array int16")
    np.testing.assert_array_equal(data.get_py_array(), [[1, 2], [3, 4]])
    # docs:end data_array_metadata


@pytest.mark.doc_example(target="noder.array.array.Array.is_none")
@pytest.mark.doc_example(target="noder.array.array.Array.has_string")
@pytest.mark.doc_example(target="noder.array.array.Array.is_scalar")
@pytest.mark.doc_example(target="noder.array.array.Array.is_contiguous")
@pytest.mark.doc_example(target="noder.array.array.Array.is_contiguous_in_style_c")
@pytest.mark.doc_example(target="noder.array.array.Array.is_contiguous_in_style_fortran")
@pytest.mark.doc_example(target="noder.array.array.Array.extract_string")
@pytest.mark.doc_example(target="noder.array.array.Array.get_flat_index")
def test_python_array_convenience_methods():
    # docs:start python_array_convenience
    import numpy as np

    from noder.array.array import Array

    empty = Array()
    assert empty.is_none()

    text = Array(np.array("hello", dtype="U5"))
    assert text.has_string()
    assert text.extract_string() == "hello"

    scalar = Array(np.array(3.5))
    assert scalar.is_scalar()

    c_array = Array(np.arange(6).reshape(2, 3))
    f_array = Array(np.asfortranarray(np.arange(6).reshape(2, 3)))
    assert c_array.is_contiguous()
    assert c_array.is_contiguous_in_style_c()
    assert f_array.is_contiguous_in_style_fortran()
    assert c_array.get_flat_index((1, 2)) == 5
    # docs:end python_array_convenience
