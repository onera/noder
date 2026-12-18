"""Executable examples for CGNS class methods in the API reference."""

import pytest

pytestmark = pytest.mark.doc


@pytest.mark.doc_example(target="noder._cgns.Base.dim")
@pytest.mark.doc_example(target="noder._cgns.Base.physical_dimension")
@pytest.mark.doc_example(target="noder._cgns.Base.set_cell_dimension")
@pytest.mark.doc_example(target="noder._cgns.Base.set_physical_dimension")
@pytest.mark.doc_example(target="noder._cgns.Base.zones")
@pytest.mark.doc_example(target="noder._cgns.Base.is_structured")
@pytest.mark.doc_example(target="noder._cgns.Base.is_unstructured")
@pytest.mark.doc_example(target="noder._cgns.Base.is_hybrid")
@pytest.mark.doc_example(target="noder._cgns.Base.number_of_points")
@pytest.mark.doc_example(target="noder._cgns.Base.number_of_cells")
@pytest.mark.doc_example(target="noder._cgns.Base.number_of_zones")
@pytest.mark.doc_example(target="noder._cgns.Base.get_elements_types")
@pytest.mark.doc_example(target="noder._cgns.Base.new_fields")
@pytest.mark.doc_example(target="noder._cgns.Base.fields")
@pytest.mark.doc_example(target="noder._cgns.Base.all_fields")
@pytest.mark.doc_example(target="noder._cgns.Base.assert_fields_size_coherency")
@pytest.mark.doc_example(target="noder._cgns.Base.remove_empty_zones")
@pytest.mark.doc_example(target="noder._cgns.Base.update_dimensions_from_zones")
@pytest.mark.doc_example(target="noder._cgns.new_base")
@pytest.mark.doc_example(target="noder._cgns.new_zone_from_arrays")
def test_base_methods():
    # docs:start base_methods
    import numpy as np

    from noder import new_base, new_zone_from_arrays

    x, y, z = np.meshgrid(
        np.arange(3.0), np.arange(3.0), np.arange(3.0), indexing="ij"
    )
    x, y, z = np.asfortranarray(x), np.asfortranarray(y), np.asfortranarray(z)
    zone = new_zone_from_arrays("Block", ["x", "y", "z"], [x, y, z])
    base = new_base("Base", [zone])

    assert base.dim() == 3
    assert base.physical_dimension() == 3
    base.set_cell_dimension(3)
    base.set_physical_dimension(3)
    base.update_dimensions_from_zones()
    assert [item.name() for item in base.zones()] == ["Block"]
    assert base.is_structured()
    assert not base.is_unstructured()
    assert not base.is_hybrid()
    assert base.number_of_zones() == 1
    assert base.number_of_points() == 27
    assert base.number_of_cells() == 8
    assert base.get_elements_types() == ["STRUCTURED"]

    created = base.new_fields("Pressure")
    assert created["Block"]["Pressure"].shape == (3, 3, 3)
    assert base.fields("Pressure", behavior_if_not_found="raise")["Block"]["Pressure"].shape == (3, 3, 3)
    assert set(base.all_fields(include_coordinates=False)["Block"]) == {"Pressure"}
    base.assert_fields_size_coherency()
    base.remove_empty_zones()
    # docs:end base_methods


@pytest.mark.doc_example(target="noder._cgns.Tree.bases")
@pytest.mark.doc_example(target="noder._cgns.Tree.base_names")
@pytest.mark.doc_example(target="noder._cgns.Tree.base")
@pytest.mark.doc_example(target="noder._cgns.Tree.set_unique_base_names")
@pytest.mark.doc_example(target="noder._cgns.Tree.set_unique_zone_names")
@pytest.mark.doc_example(target="noder._cgns.Tree.add")
@pytest.mark.doc_example(target="noder._cgns.Tree.zones")
@pytest.mark.doc_example(target="noder._cgns.Tree.zone_names")
@pytest.mark.doc_example(target="noder._cgns.Tree.is_structured")
@pytest.mark.doc_example(target="noder._cgns.Tree.is_unstructured")
@pytest.mark.doc_example(target="noder._cgns.Tree.is_hybrid")
@pytest.mark.doc_example(target="noder._cgns.Tree.number_of_points")
@pytest.mark.doc_example(target="noder._cgns.Tree.number_of_cells")
@pytest.mark.doc_example(target="noder._cgns.Tree.number_of_zones")
@pytest.mark.doc_example(target="noder._cgns.Tree.number_of_bases")
@pytest.mark.doc_example(target="noder._cgns.Tree.get_elements_types")
@pytest.mark.doc_example(target="noder._cgns.Tree.new_fields")
@pytest.mark.doc_example(target="noder._cgns.Tree.fields")
@pytest.mark.doc_example(target="noder._cgns.Tree.all_fields")
@pytest.mark.doc_example(target="noder._cgns.Tree.assert_fields_size_coherency")
@pytest.mark.doc_example(target="noder._cgns.Tree.remove_empty_zones")
def test_tree_methods():
    # docs:start tree_methods
    import numpy as np

    from noder import new_base, new_tree, new_zone_from_arrays

    x, y, z = np.meshgrid(
        np.arange(3.0), np.arange(3.0), np.arange(3.0), indexing="ij"
    )
    x, y, z = np.asfortranarray(x), np.asfortranarray(y), np.asfortranarray(z)
    zone_a = new_zone_from_arrays("ZoneA", ["x", "y", "z"], [x, y, z])
    zone_b = new_zone_from_arrays("ZoneB", ["x", "y", "z"], [x, y, z])
    base_b = new_base("BaseB", [zone_b])

    tree = new_tree(BaseA=[zone_a])
    tree.add(base_b)
    tree.set_unique_base_names()
    tree.set_unique_zone_names()

    assert len(tree.bases()) == 2
    assert tree.base_names() == ["BaseA", "BaseB"]
    assert tree.base("BaseA").name() == "BaseA"
    assert [zone.name() for zone in tree.zones()] == ["ZoneA", "ZoneB"]
    assert tree.zone_names() == ["ZoneA", "ZoneB"]
    assert tree.is_structured()
    assert not tree.is_unstructured()
    assert not tree.is_hybrid()
    assert tree.number_of_bases() == 2
    assert tree.number_of_zones() == 2
    assert tree.number_of_points() == 54
    assert tree.number_of_cells() == 16
    assert tree.get_elements_types() == ["STRUCTURED"]

    created = tree.new_fields(["Pressure", "Temperature"])
    assert set(created) == {"ZoneA", "ZoneB"}
    assert set(created["ZoneA"]) == {"Pressure", "Temperature"}
    assert set(tree.fields("Pressure", behavior_if_not_found="raise")) == {"ZoneA", "ZoneB"}
    assert set(tree.all_fields(include_coordinates=False)["ZoneA"]) == {"Pressure", "Temperature"}
    tree.assert_fields_size_coherency()
    tree.remove_empty_zones()
    # docs:end tree_methods


@pytest.mark.doc_example(target="noder._cgns.Zone.is_structured")
@pytest.mark.doc_example(target="noder._cgns.Zone.is_unstructured")
@pytest.mark.doc_example(target="noder._cgns.Zone.get_elements_types")
@pytest.mark.doc_example(target="noder._cgns.Zone.dim")
@pytest.mark.doc_example(target="noder._cgns.Zone.shape")
@pytest.mark.doc_example(target="noder._cgns.Zone.shape_of_coordinates")
@pytest.mark.doc_example(target="noder._cgns.Zone.number_of_points")
@pytest.mark.doc_example(target="noder._cgns.Zone.number_of_cells")
@pytest.mark.doc_example(target="noder._cgns.Zone.get_array_shapes")
@pytest.mark.doc_example(target="noder._cgns.Zone.update_shape")
@pytest.mark.doc_example(target="noder._cgns.Zone.is_empty")
def test_zone_geometry_methods():
    # docs:start zone_geometry_methods
    import numpy as np

    from noder import Zone, new_zone_from_arrays

    x, y, z = np.meshgrid(
        np.arange(3.0), np.arange(3.0), np.arange(3.0), indexing="ij"
    )
    x, y, z = np.asfortranarray(x), np.asfortranarray(y), np.asfortranarray(z)
    zone = new_zone_from_arrays("Block", ["x", "y", "z"], [x, y, z])

    assert zone.is_structured()
    assert not zone.is_unstructured()
    assert zone.get_elements_types() == ["STRUCTURED"]
    assert zone.dim() == 3
    assert zone.shape() == [3, 3, 3]
    assert zone.shape_of_coordinates() == [3, 3, 3]
    assert zone.number_of_points() == 27
    assert zone.number_of_cells() == 8
    assert zone.get_array_shapes() == ([3, 3, 3], [2, 2, 2])
    assert not zone.is_empty()
    zone.update_shape()

    # The array factories require at least one array; use Zone directly when
    # an intentionally empty zone is needed.
    empty_zone = Zone("Empty")
    assert empty_zone.is_empty()
    # docs:end zone_geometry_methods


@pytest.mark.doc_example(target="noder._cgns.Zone.xyz")
@pytest.mark.doc_example(target="noder._cgns.Zone.xy")
@pytest.mark.doc_example(target="noder._cgns.Zone.xz")
@pytest.mark.doc_example(target="noder._cgns.Zone.yz")
@pytest.mark.doc_example(target="noder._cgns.Zone.x")
@pytest.mark.doc_example(target="noder._cgns.Zone.y")
@pytest.mark.doc_example(target="noder._cgns.Zone.z")
@pytest.mark.doc_example(target="noder._cgns.Zone.x_array")
@pytest.mark.doc_example(target="noder._cgns.Zone.y_array")
@pytest.mark.doc_example(target="noder._cgns.Zone.z_array")
def test_zone_coordinate_methods():
    # docs:start zone_coordinate_methods
    import numpy as np

    from noder import new_zone_from_arrays

    x, y, z = np.meshgrid(
        np.arange(3.0), np.arange(3.0), np.arange(3.0), indexing="ij"
    )
    x, y, z = np.asfortranarray(x), np.asfortranarray(y), np.asfortranarray(z)
    zone = new_zone_from_arrays("Block", ["x", "y", "z"], [x, y, z])

    assert len(zone.xyz()) == 3
    assert len(zone.xy()) == len(zone.xz()) == len(zone.yz()) == 2
    np.testing.assert_array_equal(zone.x(), x)
    np.testing.assert_array_equal(zone.y(), y)
    np.testing.assert_array_equal(zone.z(), z)
    np.testing.assert_array_equal(zone.x_array().get_py_array(), x)
    np.testing.assert_array_equal(zone.y_array().get_py_array(), y)
    np.testing.assert_array_equal(zone.z_array().get_py_array(), z)
    # docs:end zone_coordinate_methods


@pytest.mark.doc_example(target="noder._cgns.Zone.new_fields")
@pytest.mark.doc_example(target="noder._cgns.Zone.remove_fields")
@pytest.mark.doc_example(target="noder._cgns.Zone.fields")
@pytest.mark.doc_example(target="noder._cgns.Zone.field")
@pytest.mark.doc_example(target="noder._cgns.Zone.field_array")
@pytest.mark.doc_example(target="noder._cgns.Zone.all_fields")
@pytest.mark.doc_example(target="noder._cgns.Zone.assert_fields_size_coherency")
@pytest.mark.doc_example(target="noder._cgns.Zone.infer_location")
@pytest.mark.doc_example(target="noder._cgns.Zone.has_fields")
def test_zone_field_methods():
    # docs:start zone_field_methods
    import numpy as np

    from noder import new_zone_from_arrays

    x, y, z = np.meshgrid(
        np.arange(3.0), np.arange(3.0), np.arange(3.0), indexing="ij"
    )
    x, y, z = np.asfortranarray(x), np.asfortranarray(y), np.asfortranarray(z)
    zone = new_zone_from_arrays("Block", ["x", "y", "z"], [x, y, z])

    pressure, temperature = zone.new_fields(["Pressure", "Temperature"])
    assert pressure.shape == temperature.shape == (3, 3, 3)
    assert zone.has_fields()
    assert zone.infer_location("FlowSolution") == "Vertex"
    assert zone.field("Pressure").shape == (3, 3, 3)
    fields = zone.fields(["Pressure", "Temperature"], return_type="dict")
    assert set(fields) == {"Pressure", "Temperature"}
    np.testing.assert_array_equal(zone.field_array("Pressure").get_py_array(), pressure)
    assert set(zone.all_fields(include_coordinates=False)) == {"Pressure", "Temperature"}
    zone.assert_fields_size_coherency()

    zone.remove_fields("Temperature")
    assert zone.has_fields()
    assert set(zone.all_fields(include_coordinates=False)) == {"Pressure"}
    # docs:end zone_field_methods


@pytest.mark.doc_example(target="noder._cgns.Zone.equation")
def test_zone_equation():
    # docs:start zone_equation
    import numpy as np

    from noder import new_zone_from_dict

    zone = new_zone_from_dict(
        "Line",
        {
            "x": np.array([0.0, 1.0, 2.0]),
            "ForceX": np.array([3.0, 0.0, 5.0]),
            "ForceY": np.array([4.0, 12.0, 12.0]),
        },
    )
    zone.equation("ForceMagnitude = np.hypot({ForceX}, {ForceY})")
    zone.equation("MomentZ = {CoordinateX} * {ForceY}")
    np.testing.assert_array_equal(zone.field("ForceMagnitude"), [5.0, 12.0, 13.0])
    np.testing.assert_array_equal(zone.field("MomentZ"), [0.0, 12.0, 24.0])
    # docs:end zone_equation


@pytest.mark.doc_example(target="noder._cgns.Zone.boundaries")
@pytest.mark.doc_example(target="noder._cgns.Zone.boundary")
@pytest.mark.doc_example(target="noder._cgns.Zone.imin")
@pytest.mark.doc_example(target="noder._cgns.Zone.imax")
@pytest.mark.doc_example(target="noder._cgns.Zone.jmin")
@pytest.mark.doc_example(target="noder._cgns.Zone.jmax")
@pytest.mark.doc_example(target="noder._cgns.Zone.kmin")
@pytest.mark.doc_example(target="noder._cgns.Zone.kmax")
def test_zone_boundary_methods():
    # docs:start zone_boundary_methods
    import numpy as np

    from noder import new_zone_from_arrays

    x, y, z = np.meshgrid(
        np.arange(3.0), np.arange(3.0), np.arange(3.0), indexing="ij"
    )
    x, y, z = np.asfortranarray(x), np.asfortranarray(y), np.asfortranarray(z)
    zone = new_zone_from_arrays("Block", ["x", "y", "z"], [x, y, z])

    boundaries = zone.boundaries()
    assert len(boundaries) == 6
    assert zone.boundary("i", "min").name() == "Block_imin"
    assert [face.name() for face in (
        zone.imin(), zone.imax(), zone.jmin(), zone.jmax(), zone.kmin(), zone.kmax()
    )] == ["Block_imin", "Block_imax", "Block_jmin", "Block_jmax", "Block_kmin", "Block_kmax"]
    # docs:end zone_boundary_methods


@pytest.mark.doc_example(target="noder._cgns.Zone.resize_vertex_arrays")
def test_zone_resize_vertex_arrays():
    # docs:start zone_resize_vertex_arrays
    import numpy as np

    from noder import new_zone_from_arrays

    zone = new_zone_from_arrays(
        "Particles",
        ["x", "y", "z"],
        [np.arange(3.0), np.arange(3.0), np.arange(3.0)],
    )
    zone.new_fields("Strength")
    zone.resize_vertex_arrays(5)
    assert zone.number_of_points() == 5
    assert zone.x().shape == (5,)
    assert zone.field("Strength").shape == (5,)
    zone.assert_fields_size_coherency()
    # docs:end zone_resize_vertex_arrays


@pytest.mark.doc_example(target="noder.cgns.add")
@pytest.mark.doc_example(target="noder.cgns.merge")
def test_cgns_add_and_merge_helpers():
    # docs:start cgns_add_and_merge_helpers
    import numpy as np

    from noder import add, merge, new_node, new_zone_from_arrays

    coordinates = np.asfortranarray(np.arange(3.0))
    zone_a = new_zone_from_arrays("ZoneA", ["x"], [coordinates])
    zone_b = new_zone_from_arrays("ZoneB", ["x"], [coordinates])
    tree = add(zone_a, SecondBase=[zone_b])
    assert tree.base_names() == ["Base", "SecondBase"]
    assert [zone.name() for zone in tree.zones()] == ["ZoneA", "ZoneB"]

    left = new_node("Settings", "UserDefinedData_t")
    new_node("Solver", "Descriptor_t", "Euler", parent=left)
    right = new_node("Settings", "UserDefinedData_t")
    new_node("Mesh", "Descriptor_t", "Structured", parent=right)
    combined = merge([left, right])

    assert combined is not left
    assert set(combined.get_children_names()) == {"Solver", "Mesh"}
    assert left.get_children_names() == ["Solver"]
    # docs:end cgns_add_and_merge_helpers
