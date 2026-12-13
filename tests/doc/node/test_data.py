"""Executable documentation examples."""

from noder.core import Array, Node

import pytest

pytestmark = pytest.mark.doc


@pytest.mark.doc_example(target='noder.core.Data.hasString')
@pytest.mark.doc_example(target='noder.core.Data.has_string')
def test_data_has_string():
    # docs:start data_has_string
    from noder import new_node

    node = new_node("message", "DataArray_t", "hello")
    assert node.data().has_string()
    # docs:end data_has_string


@pytest.mark.doc_example(target='noder.core.Data.isNone')
@pytest.mark.doc_example(target='noder.core.Data.is_none')
def test_data_is_none():
    # docs:start data_is_none
    from noder.core import Array

    data = Array()
    assert data.is_none()
    # docs:end data_is_none


@pytest.mark.doc_example(target='noder.core.Data.isScalar')
@pytest.mark.doc_example(target='noder.core.Data.is_scalar')
def test_data_is_scalar():
    # docs:start data_is_scalar
    from noder import new_node

    node = new_node("value", "DataArray_t", 12)
    assert node.data().is_scalar()
    # docs:end data_is_scalar


@pytest.mark.doc_example(target='noder.core.Data.extractString')
@pytest.mark.doc_example(target='noder.core.Data.extract_string')
def test_data_extract_string():
    # docs:start data_extract_string
    from noder import new_node

    node = new_node("message", "DataArray_t", "hello")
    assert node.data().extract_string() == "hello"
    # docs:end data_extract_string
