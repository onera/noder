"""Executable examples for one-dimensional array factories."""

import numpy as np
import pytest

from noder.core import factory


pytestmark = pytest.mark.doc


@pytest.mark.doc_example(target="noder.core.factory.uniform_from_step")
def test_uniform_from_step():
    # docs:start uniform_from_step
    import numpy as np

    from noder.core import factory

    values = factory.uniform_from_step(0.0, 1.0, 0.25, dtype="float")
    np.testing.assert_array_equal(values.get_py_array(), [0.0, 0.25, 0.5, 0.75])
    # docs:end uniform_from_step


@pytest.mark.doc_example(target="noder.core.factory.uniform_from_count")
def test_uniform_from_count():
    # docs:start uniform_from_count
    import numpy as np

    from noder.core import factory

    values = factory.uniform_from_count(0.0, 1.0, 5, True, dtype="float")
    np.testing.assert_array_equal(values.get_py_array(), [0.0, 0.25, 0.5, 0.75, 1.0])
    # docs:end uniform_from_count
