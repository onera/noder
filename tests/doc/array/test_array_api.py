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

    from noder import Array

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


def test_array_import_paths_share_the_compiled_type():
    from noder import Array, Data
    from noder.array import Array as package_array
    from noder.array.array import Array as legacy_array
    from noder.core import Array as core_array
    from noder.core import Data as core_data

    assert Array is core_array
    assert package_array is core_array
    assert legacy_array is core_array
    assert Data is core_data
