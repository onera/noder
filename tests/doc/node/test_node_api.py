"""Executable examples for additional Node methods."""

import pytest

pytestmark = pytest.mark.doc


@pytest.mark.doc_example(target="noder.core.Node.revision")
def test_node_revision():
    # docs:start node_revision
    from noder import new_node

    parent = new_node("parent", "DataArray_t")
    revision_before = parent.revision()
    parent.add_child(new_node("child", "DataArray_t"))
    assert parent.revision() > revision_before
    # docs:end node_revision


@pytest.mark.doc_example(target="noder.core.Node.numpy")
def test_node_numpy():
    # docs:start node_numpy
    import numpy as np

    from noder import new_node

    node = new_node("values", "DataArray_t", np.array([2, 4, 6], dtype=np.int32))
    np.testing.assert_array_equal(node.numpy(), [2, 4, 6])
    # docs:end node_numpy


@pytest.mark.doc_example(target="noder.core.Node.interpret_data")
def test_node_interpret_data():
    # docs:start node_interpret_data
    from noder import new_node

    node = new_node("labels", "DataArray_t", "north south")
    assert node.interpret_data() == ["north", "south"]
    assert node.interpret_data(split_strings_logic=None) == "north south"
    # docs:end node_interpret_data


@pytest.mark.doc_example(target="noder.core.Node.has_data")
@pytest.mark.doc_example(target="noder.core.Node.data_is_scalar")
@pytest.mark.doc_example(target="noder.core.Node.data_is_string")
@pytest.mark.doc_example(target="noder.core.Node.data_is_loaded")
def test_node_payload_metadata():
    # docs:start node_payload_metadata
    from noder import new_node

    number = new_node("number", "DataArray_t", 42)
    assert number.has_data()
    assert number.data_is_scalar()
    assert not number.data_is_string()
    assert number.data_is_loaded()

    label = new_node("label", "DataArray_t", "ready")
    assert label.has_data()
    assert label.data_is_string()
    # docs:end node_payload_metadata
