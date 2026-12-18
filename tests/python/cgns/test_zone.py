import importlib
import re

import numpy as np
import pytest

from noder.cgns import Zone, new_tree, new_zone_from_dict
from noder.core import Array, Node, new_node, nodeToPyCGNS, pyCGNSToNode


def make_cart():
    x, y, z = np.meshgrid(
        np.linspace(0.0, 1.0, 3),
        np.linspace(0.0, 1.0, 3),
        np.linspace(0.0, 1.0, 3),
        indexing="ij",
    )
    x, y, z = np.asfortranarray(x), np.asfortranarray(y), np.asfortranarray(z)

    zone = Zone("block")
    coordinates = Node("GridCoordinates", "GridCoordinates_t")

    cx = Node("CoordinateX", "DataArray_t")
    cy = Node("CoordinateY", "DataArray_t")
    cz = Node("CoordinateZ", "DataArray_t")
    cx.set_data(x)
    cy.set_data(y)
    cz.set_data(z)
    coordinates.add_children([cx, cy, cz])

    zone.add_child(coordinates)
    zone.update_shape()
    return zone


def make_particles():
    zone = Zone("Particles")
    coordinates = Node("GridCoordinates", "GridCoordinates_t")
    for name, values in {
        "CoordinateX": [0.0, 1.0, 2.0],
        "CoordinateY": [3.0, 4.0, 5.0],
        "CoordinateZ": [6.0, 7.0, 8.0],
    }.items():
        coordinate = Node(name, "DataArray_t")
        coordinate.set_data(np.asarray(values))
        coordinates.add_child(coordinate)
    zone.add_child(coordinates)
    zone.update_shape()
    zone.new_fields("StrengthX")[:] = [10.0, 20.0, 30.0]
    return zone


def test_zone_init():
    zone = Zone("MyZone")
    assert zone.name() == "MyZone"
    assert zone.type() == "Zone_t"
    assert zone.is_structured()
    assert zone.number_of_points() == 2
    assert zone.number_of_cells() == 1

def test_zone_pycngs():
    zone = make_cart()
    pycgns_zone = nodeToPyCGNS(zone)
    zone_again = pyCGNSToNode(pycgns_zone)
    assert isinstance(zone_again, Zone)

def test_zone_is_not_exported_from_core_module():
    core = importlib.import_module("noder.core")
    assert not hasattr(core, "Zone")


def test_zone_metrics():
    zone = make_cart()
    assert zone.dim() == 3
    assert zone.shape_of_coordinates() == [3, 3, 3]
    assert zone.number_of_points() == 27
    assert zone.number_of_cells() == 8


def test_typed_arrays_and_vertex_resize_are_zero_copy_and_coherent():
    zone = make_particles()
    old_strength = zone.field_array("StrengthX")
    old_values = old_strength.getPyArray()
    revision_before = zone.revision()

    assert isinstance(old_strength, Array)
    assert isinstance(zone.x_array(), Array)

    zone.resize_vertex_arrays(5)

    new_strength = zone.field_array("StrengthX")
    new_values = new_strength.getPyArray()
    assert zone.number_of_points() == 5
    assert np.shares_memory(new_values, new_strength.getPyArray())
    assert np.array_equal(new_values, [10.0, 20.0, 30.0, 0.0, 0.0])
    assert np.array_equal(old_values, [10.0, 20.0, 30.0])
    assert zone.revision() > revision_before
    zone.assert_fields_size_coherency()


def test_vertex_resize_rejects_cell_centered_fields():
    zone = make_particles()
    zone.new_fields("CellValue", container="FlowSolution#Centers")

    with pytest.raises(ValueError, match="cell-centered"):
        zone.resize_vertex_arrays(5)


def test_vertex_resize_supports_empty_particle_zone():
    zone = make_particles()

    zone.resize_vertex_arrays(0)

    assert zone.number_of_points() == 0
    assert zone.x_array().size() == 0
    assert zone.field_array("StrengthX").size() == 0
    zone.assert_fields_size_coherency()


def test_new_fields_vertex():
    zone = make_cart()
    field = zone.new_fields("field")
    assert np.array_equal(field, np.zeros((3, 3, 3), dtype=np.float64))


def test_new_fields_cell_center():
    zone = make_cart()
    field = zone.new_fields("field", container="FlowSolution#Centers")
    assert np.array_equal(field, np.zeros((2, 2, 2), dtype=np.float64))


def test_new_fields_dict():
    zone = make_cart()
    f1, f2 = zone.new_fields({"f1": 1.0, "f2": 2.0})
    assert np.array_equal(f1, np.full((3, 3, 3), 1.0))
    assert np.array_equal(f2, np.full((3, 3, 3), 2.0))


def test_fields_and_field():
    zone = make_cart()

    field = zone.field("q")
    assert field.shape == (3, 3, 3)
    assert np.allclose(field, 0.0)

    values = zone.fields(["q", "w"], return_type="dict")
    assert set(values) == {"q", "w"}
    assert values["q"].shape == (3, 3, 3)
    assert values["w"].shape == (3, 3, 3)

    zone.remove_fields("w")
    value = zone.field("w", behavior_if_not_found="pass")
    assert value is None

    with pytest.raises(RuntimeError):
        zone.fields("a", container="MissingContainer", behavior_if_not_found="raise")


def test_equation_creates_and_updates_field_with_numpy():
    zone = new_zone_from_dict("Block", {
        "ForceX": np.array([3, 0]),
        "ForceY": np.array([4, 0]),
        "ForceZ": np.array([0, 12]),
    })

    zone.equation("Magnitude = np.sqrt({ForceX}**2 + {ForceY}**2 + {ForceZ}**2)")

    solution = zone.pick().child_by_name("FlowSolution")
    magnitude = solution.pick().child_by_name("Magnitude")
    assert magnitude.type() == "DataArray_t"
    np.testing.assert_array_equal(magnitude.numpy(), [5.0, 12.0])

    zone.equation("Magnitude = {Magnitude} * 2")

    assert solution.pick().child_by_name("Magnitude") is magnitude
    np.testing.assert_array_equal(magnitude.numpy(), [10.0, 24.0])


def test_equation_uses_named_container():
    zone = make_cart()
    zone.new_fields({"Pressure": 1})
    zone.new_fields({"Pressure": 2}, container="FlowSolution#Centers")

    zone.equation("Shifted = {Pressure} + 3", container="FlowSolution#Centers")

    np.testing.assert_array_equal(
        zone.field("Shifted", container="FlowSolution#Centers"), np.full((2, 2, 2), 5)
    )
    assert zone.field("Shifted", behavior_if_not_found="pass") is None


@pytest.mark.parametrize(
    "name", ["MissingField", "OtherContainerField", "NestedField", "GridLocation"]
)
def test_equation_requires_direct_solution_fields(name):
    zone = make_particles()
    tree = new_tree(Base=zone)
    zone.new_fields("OtherContainerField", container="OtherSolution")
    solution = zone.pick().child_by_name("FlowSolution")
    nested = new_node("Nested", "UserDefinedData_t", parent=solution)
    new_node("NestedField", "DataArray_t", np.ones(3), parent=nested)
    expression = f"Result = {{{name}}} + 1"

    with pytest.raises(KeyError) as error:
        zone.equation(expression)

    message = str(error.value)
    assert expression in message
    assert f"field {name!r}" in message
    assert tree.zones()[0].path() in message
    assert solution.pick().child_by_name("Result") is None


def test_equation_accepts_coordinates_for_vertex_fields():
    zone = make_particles()

    zone.equation("Scaled = {StrengthX} * {CoordinateX}")
    zone.equation("Offset = {CoordinateY} + 1")

    np.testing.assert_array_equal(zone.field("Scaled"), [0, 20, 60])
    np.testing.assert_array_equal(zone.field("Offset"), [4, 5, 6])


@pytest.mark.parametrize("location", [None, "CellCenter"])
def test_equation_accepts_equal_size_coordinates(location):
    zone = make_cart()
    solution = new_node("FlowSolution", "FlowSolution_t", parent=zone)
    if location is not None:
        new_node("GridLocation", "GridLocation_t", location, parent=solution)
    new_node("ForceX", "DataArray_t", np.full(27, 2.0), parent=solution)

    zone.equation("Scaled = {ForceX} * {CoordinateX}")

    np.testing.assert_array_equal(zone.field("Scaled"), 2 * zone.x().ravel(order="F"))


def test_equation_rejects_coordinates_for_differently_sized_cell_fields():
    zone = make_cart()
    zone.new_fields("ForceX", container="FlowSolution#Centers")
    expression = "Scaled = {ForceX} * {CoordinateX}"

    with pytest.raises(KeyError, match=re.escape(expression)) as error:
        zone.equation(expression, container="FlowSolution#Centers")

    assert "field 'CoordinateX'" in str(error.value)
    assert zone.path() in str(error.value)


@pytest.mark.parametrize(("rhs", "error_type", "message"), [
    ("np.sqrt(,)", SyntaxError, "invalid syntax"),
    ("np.reshape({StrengthX}, (2, 2))", ValueError, "cannot reshape"),
    ("np.add({StrengthX}, 1, out={StrengthX})", ValueError, "read-only"),
])
def test_equation_propagates_evaluation_errors(rhs, error_type, message):
    zone = make_particles()

    with pytest.raises(error_type, match=message):
        zone.equation(f"StrengthX = {rhs}")

    np.testing.assert_array_equal(zone.field("StrengthX"), [10, 20, 30])


def test_xyz_and_all_fields():
    zone = make_cart()
    zone.new_fields("f")

    x, y, z = zone.xyz()
    assert x.shape == (3, 3, 3)
    assert y.shape == (3, 3, 3)
    assert z.shape == (3, 3, 3)

    all_fields = zone.all_fields()
    assert set(all_fields) == {"CoordinateX", "CoordinateY", "CoordinateZ", "f"}

    only_fields = zone.all_fields(include_coordinates=False, return_type="list")
    assert len(only_fields) == 1
    assert only_fields[0].shape == (3, 3, 3)


def test_infer_location_and_coherency():
    zone = make_cart()
    zone.new_fields("v", container="FlowSolution")
    zone.new_fields("c", container="FlowSolution#Centers")

    assert zone.infer_location("FlowSolution") == "Vertex"
    assert zone.infer_location("FlowSolution#Centers") == "CellCenter"

    zone.assert_fields_size_coherency()

    bad_container = Node("BadContainer", "FlowSolution_t")
    location = Node("GridLocation", "GridLocation_t")
    location.set_data("Vertex")
    bad_container.add_child(location)
    bad_field = Node("bad", "DataArray_t")
    bad_field.set_data(np.ones((2,), dtype=np.float64))
    bad_container.add_child(bad_field)
    zone.add_child(bad_container)

    with pytest.raises(RuntimeError):
        zone.assert_fields_size_coherency()


def test_update_shape():
    zone = Zone("Zone")
    with pytest.raises(RuntimeError):
        zone.update_shape()

    fs = Node("FlowSolution", "FlowSolution_t")
    data = Node("Data", "DataArray_t")
    data.set_data(np.ones((3, 2, 5), order="F"))
    fs.add_child(data)
    zone.add_child(fs)

    zone.update_shape()
    assert zone.number_of_points() == 30
    assert zone.number_of_cells() == 8

    data.set_data(np.arange(10))
    zone.update_shape()
    assert zone.number_of_points() == 10
    assert zone.number_of_cells() == 9

    other_data = Node("OtherData", "DataArray_t")
    other_data.set_data(np.ones((3, 9), order="F"))
    fs.add_child(other_data)
    with pytest.raises(RuntimeError):
        zone.update_shape()


def test_is_empty():
    empty_zone = Zone("EmptyZone")
    assert empty_zone.is_empty()

    full_zone = make_cart()
    assert not full_zone.is_empty()


def test_boundaries():
    zone = make_cart()
    zone.new_fields("f")

    boundaries = zone.boundaries()
    assert len(boundaries) == 6
    assert all(isinstance(b, Zone) for b in boundaries)
    assert boundaries[0].dim() == 2
    assert boundaries[0].number_of_points() == 9
