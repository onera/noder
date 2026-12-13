"""Executable examples for lazy CGNS/HDF5 access."""

from pathlib import Path
from tempfile import TemporaryDirectory

import pytest

import noder.core.io as io

pytestmark = pytest.mark.doc
ENABLE_HDF5_IO = hasattr(io, "write_numpy")


@pytest.mark.doc_example(target="noder.core.io.LazyHdf5Reader.root")
@pytest.mark.doc_example(target="noder.core.io.LazyHdf5Reader.node_at_path")
@pytest.mark.doc_example(target="noder.core.io.LazyHdf5Reader.cgns_type_attribute")
@pytest.mark.doc_example(target="noder.core.io.LazyHdf5Reader.find_nodes_by_cgns_type")
@pytest.mark.doc_example(target="noder.core.io.LazyHdf5Reader.filename")
@pytest.mark.doc_example(target="noder.core.io.LazyHdf5Reader.order")
@pytest.mark.doc_example(target="noder.core.io.LazyHdf5Reader.close")
@pytest.mark.doc_example(target="noder.core.io.LazyHdf5Reader.is_open")
@pytest.mark.doc_example(target="noder.core.io.LazyHdf5Reader.has_warnings")
@pytest.mark.doc_example(target="noder.core.io.LazyHdf5Reader.safe_mode")
@pytest.mark.doc_example(target="noder.core.io.LazyHdf5Reader.strict_types")
@pytest.mark.doc_example(target="noder.core.io.LazyHdf5Reader.ensure_children_loaded")
@pytest.mark.doc_example(target="noder.core.io.LazyHdf5Reader.ensure_data_loaded")
@pytest.mark.doc_example(target="noder.core.Node.loaded_children")
@pytest.mark.doc_example(target="noder.core.Node.ensure_children_loaded")
@pytest.mark.doc_example(target="noder.core.Node.children_load_state")
@pytest.mark.doc_example(target="noder.core.Node.child_count")
@pytest.mark.doc_example(target="noder.core.Node.data_is_loaded")
@pytest.mark.doc_example(target="noder.core.Node.unload_data")
@pytest.mark.doc_example(target="noder.core.Node.clear_expansion")
@pytest.mark.skipif(not ENABLE_HDF5_IO, reason="HDF5 support not enabled in the build.")
def test_lazy_reader_and_node_loading_methods():
    # docs:start lazy_reader_and_node_loading
    import numpy as np
    from pathlib import Path
    from tempfile import TemporaryDirectory

    from noder import new_node
    from noder.core.io import LazyHdf5Reader

    root = new_node("root", "DataArray_t")
    new_node("Numbers", "DataArray_t", np.array([1, 2], dtype=np.int32), parent=root)
    new_node("Label", "DataArray_t", "ready", parent=root)

    with TemporaryDirectory() as temporary_directory:
        filename = str(Path(temporary_directory) / "lazy-example.cgns")
        root.write(filename)
        reader = LazyHdf5Reader(filename)

        lazy_root = reader.root()
        assert reader.filename() == filename
        assert reader.order() == "F"
        assert reader.is_open()
        assert not reader.safe_mode()
        assert reader.strict_types()
        assert not reader.has_warnings()

        assert lazy_root.children_load_state() == "unloaded"
        assert lazy_root.child_count() == 2
        assert lazy_root.loaded_children() == []
        reader.ensure_children_loaded(lazy_root, minimum_children=1)
        assert lazy_root.children_load_state() == "partial"
        lazy_root.ensure_children_loaded()
        assert lazy_root.children_load_state() == "complete"

        lazy_numbers = reader.node_at_path("root/Numbers")
        assert lazy_numbers is not None
        assert reader.cgns_type_attribute(lazy_numbers) == "I4"
        assert len(reader.find_nodes_by_cgns_type("I4")) == 1
        assert lazy_numbers.has_data()
        assert not lazy_numbers.data_is_scalar()
        assert not lazy_numbers.data_is_string()
        assert not lazy_numbers.data_is_loaded()

        reader.ensure_data_loaded(lazy_numbers)
        np.testing.assert_array_equal(lazy_numbers.numpy(), [1, 2])
        assert lazy_numbers.data_is_loaded()
        lazy_numbers.unload_data()
        assert not lazy_numbers.data_is_loaded()
        reader.ensure_data_loaded(lazy_numbers)

        loaded_numbers = lazy_numbers
        unloaded_label = reader.node_at_path("root/Label")
        assert loaded_numbers is not None
        assert unloaded_label is not None
        assert loaded_numbers.data_is_loaded()
        assert not unloaded_label.data_is_loaded()
        np.testing.assert_array_equal(loaded_numbers.numpy(), [1, 2])

        # Closing preserves cached payloads and blocks reads of unloaded data.
        reader.close()
        assert not reader.is_open()
        np.testing.assert_array_equal(loaded_numbers.numpy(), [1, 2])
        try:
            unloaded_label.numpy()
        except RuntimeError as error:
            assert "file is closed" in str(error)
        else:
            raise AssertionError("Expected an unloaded payload read to fail after close")
        lazy_root.clear_expansion()
    # docs:end lazy_reader_and_node_loading
