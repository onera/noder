"""
CGNS-focused Python entry points.
"""

from __future__ import annotations

import collections.abc

from .core import Node
from ._cgns import Base, Tree, Zone, new_base, new_zone_from_arrays

__all__ = [
    "Base",
    "Tree",
    "Zone",
    "add",
    "merge",
    "new_base",
    "new_tree",
    "new_zone_from_arrays",
    "new_zone_from_dict",
]


def _flatten_nodes(value):
    if isinstance(value, Node):
        yield value
        return

    if isinstance(value, (list, tuple)):
        for item in value:
            yield from _flatten_nodes(item)
        return

    raise TypeError(f"expected Node or nested list/tuple of Node, got {type(value).__name__}")


def _add_named_base(tree: Tree, base_name: str, value) -> None:
    base = Base(base_name)
    for node in _flatten_nodes(value):
        if isinstance(node, Tree):
            for zone in node.zones():
                base.add_child(zone, override_sibling_by_name=False)
        elif isinstance(node, Base):
            for zone in node.zones():
                base.add_child(zone, override_sibling_by_name=False)
        else:
            base.add_child(node, override_sibling_by_name=False)

    base.update_dimensions_from_zones()
    tree.add(base)


def add(*data1, **data2) -> Tree:
    """Build a CGNS Tree from nodes and named bases.

    Positional arguments can be Nodes, nested lists or tuples of Nodes, or a
    mapping from base names to Nodes. Keyword arguments add a named Base for
    each key; each value can be one Node or a nested list or tuple of Nodes.
    Passing a Tree or Base as a named-base value contributes its zones.

    Nodes added to the result are attached to the returned tree, so an input
    node that already has a parent is reparented.

    Args:
        *data1: Nodes, nested Node sequences, or mappings of base names to
            Nodes.
        **data2: Base names mapped to Nodes or nested Node sequences.

    Returns:
        Tree: A new Tree containing the supplied nodes and bases.
    """
    tree = Tree()

    for item in data1:
        if isinstance(item, collections.abc.Mapping):
            for base_name, value in item.items():
                _add_named_base(tree, str(base_name), value)
        else:
            for node in _flatten_nodes(item):
                tree.add(node)

    for base_name, value in data2.items():
        _add_named_base(tree, base_name, value)

    tree.set_unique_base_names()
    return tree


def merge(nodes) -> Node:
    """Merge same-named Nodes into a copy of the first Node.

    Children with matching names are merged recursively. The input Nodes are
    left unchanged. Nodes must have the same name, except that ``CGNSTree``
    and ``HDF5 MotherNode`` are accepted as equivalent root names.

    Args:
        nodes (list[Node] or tuple[Node, ...]): A non-empty sequence of Nodes
            to merge, in order. Later Nodes contribute or update descendants
            in the result.

    Returns:
        Node: A copy of the first Node with the other Nodes merged into it.

    Raises:
        TypeError: If ``nodes`` is not a list or tuple, or contains a
            non-Node value.
        ValueError: If ``nodes`` is empty or the Node names are incompatible.
    """
    if not isinstance(nodes, (list, tuple)):
        raise TypeError("merge: nodes must be a list or tuple")
    if not nodes:
        raise ValueError("merge: nodes cannot be empty")
    if not all(isinstance(node, Node) for node in nodes):
        raise TypeError("merge: all items must be Node instances")

    merged_node = nodes[0].copy()
    for node in nodes[1:]:
        merged_node.merge(node)
    return merged_node


def new_zone_from_dict(name: str, arrays_by_name: collections.abc.Mapping) -> Zone:
    """Construct a structured Zone from a mapping of array names to values.

    Mapping iteration order determines the order in which arrays are added.
    The mapping must be non-empty, and all values must have the same shape.
    Use Fortran-contiguous NumPy arrays for CGNS coordinate and field data.
    Names ``"x"``, ``"y"`` and ``"z"`` create the corresponding coordinate
    arrays; other names are stored in ``FlowSolution``.

    Args:
        name: Name for the new Zone.
        arrays_by_name: Mapping from array names to array-compatible values.

    Returns:
        Zone: The structured Zone containing the supplied arrays.

    Raises:
        TypeError: If ``arrays_by_name`` is not a mapping.
        ValueError: If the mapping is empty or its arrays have different
            shapes.
    """
    if not isinstance(arrays_by_name, collections.abc.Mapping):
        raise TypeError("new_zone_from_dict: arrays_by_name must be a mapping")
    return new_zone_from_arrays(name, list(arrays_by_name.keys()), list(arrays_by_name.values()))


def new_tree(**bases_by_name) -> Tree:
    """Construct a CGNS Tree with multiple named Bases from zones.

    Each keyword argument specifies a Base name and its associated zones.
    Zones can be provided as a single Zone or a list/tuple of Zones.

    Args:
        **bases_by_name: Keyword arguments where keys are Base names and
            values are Zone or list/tuple of Zones.

    Returns:
        Tree: A new Tree containing the created Bases with their zones.

    """
    tree = Tree()
    for base_name, zones in bases_by_name.items():
        _add_named_base(tree, str(base_name), zones)
    tree.set_unique_base_names()
    return tree
