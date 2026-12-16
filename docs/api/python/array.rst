Array and typed data
====================

The :class:`noder.core.Array` class wraps NumPy payloads. The Python
names ``noder.Array``, ``noder.core.Array``, and ``noder.array.Array`` refer to
the same compiled class. The older import path
``noder.array.array.Array`` remains an alias to that class.

``Array`` is the concrete array-backed payload type. ``Data`` is its abstract
payload interface; methods such as :meth:`noder.core.Node.data` return a
``Data`` instance, usually backed by an ``Array``. Use the snake-case method
names shown here. Existing camel-case bindings remain available for older code.

.. autoclass:: noder.core.Array
   :members: dimensions, size, shape, strides, info, get_item_at_index,
             get_py_array, is_none, is_scalar, is_contiguous,
             is_contiguous_in_style_c, is_contiguous_in_style_fortran,
             is_writable, has_string, print, get_print_string, extract_string,
             get_flat_index
   :special-members: __init__, __getitem__, __setitem__
   :show-inheritance:

.. autoclass:: noder.core.Data
   :members: has_string, is_none, is_scalar, dimensions, size, shape, dtype,
             info, short_info, get_py_array, extract_string
   :show-inheritance:

.. automodule:: noder.array.data_types
   :members:
