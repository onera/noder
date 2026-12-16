"""Executable examples for string array factories."""

import pytest

from noder.core import factory


pytestmark = pytest.mark.doc


@pytest.mark.doc_example(target="noder.core.factory.arrayFromString")
def test_array_from_string():
    # docs:start array_from_string
    from noder.core import factory

    text = "blade section"
    payload = factory.arrayFromString(text)
    assert payload.has_string()
    assert payload.extract_string() == text
    # docs:end array_from_string


@pytest.mark.doc_example(target="noder.core.factory.arrayFromUnicodeString")
def test_array_from_unicode_string():
    # docs:start array_from_unicode_string
    from noder.core import factory

    text = "ρω"
    payload = factory.arrayFromUnicodeString(text)
    assert payload.has_string()
    assert payload.extract_string() == text
    # docs:end array_from_unicode_string
