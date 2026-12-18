"""
CGNS-focused Python entry points.
"""

from __future__ import annotations

import collections.abc
import re

import numpy as np

from ._cgns import Base, Tree, Zone, new_base, new_zone_from_arrays
from .core import Node, new_node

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


def _equation(self: Zone, expression: str, container: str = "FlowSolution") -> None:
    """Create or update a field in a flow-solution container.

    The right-hand side is evaluated with NumPy available as ``np``. Each
    ``{Field}`` refers to a direct ``DataArray_t`` child of the container.
    References can also use arrays from ``GridCoordinates`` when the
    container's ``GridLocation`` is ``Vertex`` or the coordinate and solution
    fields have the same number of elements. A solution field takes precedence
    over a coordinate with the same name.

    Python and NumPy evaluation errors propagate to the caller.

    Parameters
    ----------
    expression : str
        A trusted assignment of the form ``OutputField = expression``. Put
        input field names in braces and use the output field name on the
        left-hand side. An existing output field keeps its node and receives
        the evaluated array as its new data.
    container : str, optional
        Name of an existing ``FlowSolution_t`` child of the zone. Defaults to
        ``"FlowSolution"``.

    Raises
    ------
    KeyError
        If the container or an input field cannot be found. Missing-field
        errors include the equation, field name, and zone path.
    ValueError
        If the assignment is malformed, an input field has no data, or the
        destination node has the wrong CGNS type.
    """
    target, separator, rhs = expression.partition("=")
    target, rhs = target.strip(), rhs.strip()
    if not separator or not target or not rhs or re.search(r"[/{}\r\n]", target):
        raise ValueError(f"Expected 'Field = expression', got {expression!r}")

    references: dict[str, None] = {}

    def replace_reference(match: re.Match[str]) -> str:
        name = match[1].strip()
        references[name] = None
        return f"_fields[{name!r}]"

    rhs = re.sub(r"\{([^{}\n]+)\}", replace_reference, rhs)
    code = compile(rhs, "<Zone.equation>", "eval")
    solution = self.pick().child_by_name(container)
    if solution is not None and solution.type() != "FlowSolution_t":
        raise ValueError(f"Equation destination {solution.path()!r} must be a FlowSolution_t node")

    fields: dict[str, np.ndarray] = {}
    for name in references:
        field = solution.pick().child_by_name(name) if solution is not None else None
        if field is not None and field.type() == "DataArray_t":
            values = field.numpy()
            if values is None:
                raise ValueError(f"Equation {expression!r} requires data at {field.path()!r}")
            fields[name] = values

    unresolved = [name for name in references if name not in fields]
    if unresolved:
        coordinates = self.pick().child_by_name("GridCoordinates")
        sample = next(iter(fields.values()), None)
        vertex = False
        if solution is not None and coordinates is not None:
            location = solution.pick().child_by_name("GridLocation")
            vertex = (
                location is not None
                and location.data_is_string()
                and location.data().extract_string() == "Vertex"
            )
            if sample is None and not vertex:
                sample_field = solution.pick().child_by_type("DataArray_t")
                if sample_field is not None:
                    sample = sample_field.numpy()

        for name in unresolved:
            coordinate = coordinates.pick().child_by_name(name) if coordinates is not None else None
            if coordinate is not None and coordinate.type() == "DataArray_t":
                values = coordinate.numpy()
                if values is not None:
                    if sample is not None and values.size == sample.size:
                        fields[name] = values.reshape(sample.shape, order="F")
                        continue
                    if vertex:
                        fields[name] = values
                        continue
            raise KeyError(
                f"Equation {expression!r} requested field {name!r}, which was not found "
                f"under zone {self.path()!r} for container {container!r}"
            )

    if solution is None:
        raise KeyError(f"Container {container!r} was not found under zone {self.path()!r}")
    output = solution.pick().child_by_name(target)
    if output is not None and output.type() != "DataArray_t":
        raise ValueError(f"Equation output {output.path()!r} must be a DataArray_t node")

    for name, values in fields.items():
        view = values.view()
        view.setflags(write=False)
        fields[name] = view
    result = eval(code, {"__builtins__": {}, "np": np, "_fields": fields})
    result = np.array(result, order="F", copy=True)
    if output is None:
        new_node(target, "DataArray_t", result, parent=solution)
    else:
        output.set_data(result)


# Keep the native class shared by constructors, readers, and Python callers.
Zone.equation = _equation  # type: ignore[attr-defined]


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
