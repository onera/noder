Node and navigation bindings
============================

The object-oriented tree interface and its navigation helpers are exposed
from the compiled :mod:`noder.core` module.

.. autoclass:: noder.core.Node
   :members:
   :special-members: __init__, __add__, __truediv__
   :show-inheritance:

.. _predicate-expression-syntax:

Directional predicate syntax
----------------------------

``Navigation.by_predicate()`` returns the first matching node, or ``None``;
``all_by_predicate()`` returns every match as a list. A query is one or more
directional steps. ``/`` searches descendants of the current node, while
``\`` searches its ancestors. Each later step starts from the matches of the
previous step. A child or parent is at level 1 for the ``l:`` selector. A
doubled direction is accepted as shorthand: ``//n:Pressure`` is the same as
``/n:Pressure``.

The grammar is:

.. code-block:: text

   query       := step+
   step        := direction expression
   direction   := "/" | BACKSLASH
   expression  := term ("|" term)*
   term        := factor (("&" factor) | factor)*
   factor      := atom | "(" expression ")"
   atom        := selector ":" value
   selector    := "n" | "t" | "d" | "l"

``BACKSLASH`` means a single ``\`` character.

Each step contains a boolean expression made from these selectors:

.. list-table:: Predicate selectors
   :header-rows: 1

   * - Selector
     - Matches
   * - ``n:pattern``
     - Node name.
   * - ``t:pattern``
     - Node type.
   * - ``d:pattern``
     - String payload, matched as a glob; or a scalar numeric payload when the value is numeric.
   * - ``l:number``
     - Distance from the node where this step starts.

Name, type, and string-payload patterns support ``*`` (zero or more
characters) and ``?`` (one character), including inside quoted values.
Matching is case-sensitive. Selector letters are lowercase. Numeric
``d:`` values and ``l:`` values support ``=``, ``<``, ``<=``, ``>``, and
``>=``; omitting the operator means equality. Numeric data comparisons match
only scalar numeric payloads (including booleans). Level values must be
non-negative integers. Numeric literals may be signed integers, decimals, or
scientific notation, for example ``d:-2``, ``d:1.25``, or ``d:1e-3``.

Use ``&`` for AND and ``|`` for OR. Adjacent selectors also mean AND, and AND
binds more tightly than OR. Use parentheses to make grouping explicit. For
example, ``(n:Pressure | n:Temperature) & t:DataArray_t`` matches either name
when the node type is ``DataArray_t``.

Unquoted values end at whitespace or predicate syntax characters
(``: & | ( ) / \``). Quote values containing those characters or spaces with
single or double quotes. Inside a quoted value, double the surrounding quote
character to include it literally. A quoted ``d:`` value is always treated as
a string glob; an unquoted numeric ``d:`` value is treated as a numeric
comparison, while other unquoted ``d:`` values are string globs. A comparison
operator on ``d:`` must be followed by a valid number. Quoting also lets names
and types contain spaces or operators. There is no NOT operator. When writing
an ancestor step in Python, use a raw string such as ``r"\ n:Base"`` or
escape the backslash as ``"\\ n:Base"``.

For example, ``/n:Zone_*/(n:Pressure|n:Temperature)&t:DataArray_t&d:>=100000``
first finds matching zones, then looks below them for numeric fields at least
100000. Search steps do not match their starting node; they inspect its
descendants or ancestors. Results follow tree traversal order and duplicate
matches are removed. An empty search returns ``None`` or ``[]``. Malformed
queries raise a ``ValueError``.

.. autoclass:: noder.core.Navigation
   :members:
   :show-inheritance:

.. autoclass:: noder.core._NodeGroup
   :members: nodes
   :show-inheritance:

.. autofunction:: noder.core.new_node

.. autofunction:: noder.core.registerDefaultFactory

Node utilities
--------------

.. autofunction:: noder.cgns.add

.. autofunction:: noder.cgns.merge

CGNS/Python conversion
----------------------

.. autofunction:: noder.core.pyCGNSToNode

.. autofunction:: noder.core.nodeToPyCGNS
