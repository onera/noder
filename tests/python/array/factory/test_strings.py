import pytest
import numpy as np
from noder.core import Array, factory
import noder.array.data_types as dtypes

def test_array_from_string():
    test_string = "test string"
    result = factory.array_from_string(test_string)

    assert result.hasString()
    assert result.size() == 1
    assert result.extractString() == test_string

def test_array_from_unicode_string():

    test_string = "ρω"
    result = factory.array_from_unicode_string(test_string)

    assert result.hasString()
    assert result.size() == 1
    assert result.extractString() == test_string
