Array factory
=============

The factory module provides one dispatcher per operation. Pass the desired
``dtype`` to numeric constructors; use the snake-case names shown in the
reference below.

The top-level :func:`noder.zeros` convenience function uses the same dtype
names and constructor.

.. _factory-dtype-options:

dtype options
-------------

The ``dtype`` argument takes one of these case-sensitive Noder type names:

.. list-table:: Accepted dtype names
   :header-rows: 1

   * - ``dtype`` value
     - Resulting NumPy dtype
   * - ``"bool"``
     - ``bool``
   * - ``"int8"``, ``"int16"``, ``"int32"``, ``"int64"``
     - Signed 8-, 16-, 32-, or 64-bit integer
   * - ``"uint8"``, ``"uint16"``, ``"uint32"``, ``"uint64"``
     - Unsigned 8-, 16-, 32-, or 64-bit integer
   * - ``"float"``
     - ``float32``
   * - ``"double"``
     - ``float64``

These are the exact accepted strings. For example, pass ``"float"`` to get a
NumPy ``float32`` array; ``"float32"`` and ``"float64"`` are not accepted as
``dtype`` values. All numeric factory functions default to ``"double"``.
An unsupported name raises :class:`ValueError`.

The supported names depend on the operation:

* ``full``, ``empty``, ``ones``, ``zeros``,
  ``compute_strides_in_order_c``, and ``compute_strides_in_order_f`` accept
  every name in the table, including ``"bool"``.
* ``uniform_from_step`` accepts all integer names and ``"float"`` or
  ``"double"``; it does not accept ``"bool"``.
* ``uniform_from_count`` accepts only ``"float"`` and ``"double"``.
* ``array_from_string`` and ``array_from_unicode_string`` choose their string
  representation from the function name and do not take a ``dtype`` argument.

.. autofunction:: noder.zeros

.. automodule:: noder.core.factory
   :members:
   :member-order: bysource
