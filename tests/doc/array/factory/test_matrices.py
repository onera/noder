"""Executable examples for matrix factory helpers."""

import numpy as np
import pytest

from noder.core import factory


pytestmark = pytest.mark.doc


@pytest.mark.doc_example(target="noder.core.factory.full_*")
def test_full_matrix():
    # docs:start full_matrix
    import numpy as np

    from noder.core import factory

    values = factory.full_double((2, 3), 4.5)
    assert values.get_py_array().shape == (2, 3)
    assert np.all(values.get_py_array() == 4.5)
    # docs:end full_matrix


@pytest.mark.doc_example(target="noder.core.factory.empty_*")
def test_empty_matrix():
    # docs:start empty_matrix
    from noder.core import factory

    values = factory.empty_int32((2, 3))
    assert values.get_py_array().shape == (2, 3)
    # docs:end empty_matrix


@pytest.mark.doc_example(target="noder.core.factory.zeros_*")
def test_zero_matrix():
    # docs:start zero_matrix
    import numpy as np

    from noder.core import factory

    values = factory.zeros_int32((2, 3))
    assert np.all(values.get_py_array() == 0)
    # docs:end zero_matrix


@pytest.mark.doc_example(target="noder.core.factory.ones_*")
def test_one_matrix():
    # docs:start one_matrix
    import numpy as np

    from noder.core import factory

    values = factory.ones_int32((2, 3))
    assert np.all(values.get_py_array() == 1)
    # docs:end one_matrix
