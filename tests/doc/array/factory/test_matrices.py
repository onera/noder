"""Executable examples for matrix factory helpers."""

import numpy as np
import pytest

from noder.core import factory


pytestmark = pytest.mark.doc


@pytest.mark.doc_example(target="noder.core.factory.full")
def test_full_matrix():
    # docs:start full_matrix
    import numpy as np

    from noder.core import factory

    values = factory.full((2, 3), 4.5, dtype="double")
    assert values.get_py_array().shape == (2, 3)
    assert np.all(values.get_py_array() == 4.5)
    # docs:end full_matrix


@pytest.mark.doc_example(target="noder.core.factory.empty")
def test_empty_matrix():
    # docs:start empty_matrix
    from noder.core import factory

    values = factory.empty((2, 3), dtype="int32")
    assert values.get_py_array().shape == (2, 3)
    # docs:end empty_matrix


@pytest.mark.doc_example(target="noder.core.factory.zeros")
def test_zero_matrix():
    # docs:start zero_matrix
    import numpy as np

    from noder.core import factory

    values = factory.zeros((2, 3), dtype="int32")
    assert np.all(values.get_py_array() == 0)
    # docs:end zero_matrix


@pytest.mark.doc_example(target="noder.core.factory.ones")
def test_one_matrix():
    # docs:start one_matrix
    import numpy as np

    from noder.core import factory

    values = factory.ones((2, 3), dtype="int32")
    assert np.all(values.get_py_array() == 1)
    # docs:end one_matrix


@pytest.mark.doc_example(target="noder.core.factory.compute_strides_in_order_c")
def test_compute_c_order_strides():
    # docs:start compute_c_order_strides
    from noder.core import factory

    strides = factory.compute_strides_in_order_c((2, 3), dtype="int32")
    assert strides == [12, 4]
    # docs:end compute_c_order_strides


@pytest.mark.doc_example(target="noder.core.factory.compute_strides_in_order_f")
def test_compute_fortran_order_strides():
    # docs:start compute_fortran_order_strides
    from noder.core import factory

    strides = factory.compute_strides_in_order_f((2, 3), dtype="int32")
    assert strides == [4, 8]
    # docs:end compute_fortran_order_strides


@pytest.mark.doc_example(target="noder.zeros")
def test_top_level_zeros():
    # docs:start top_level_zeros
    import numpy as np

    from noder import zeros

    values = zeros((2, 3), dtype="int32", order="F")
    assert values.get_py_array().dtype == np.dtype("int32")
    assert values.is_contiguous_in_style_fortran()
    # docs:end top_level_zeros
