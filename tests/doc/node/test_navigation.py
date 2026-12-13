"""Executable documentation examples."""

import pytest

pytestmark = pytest.mark.doc


@pytest.mark.doc_example(target='noder.core.Navigation.child_by_name')
def test_child_by_name():
    # docs:start child_by_name
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    node = tree.pick().child_by_name("Zone_A")
    assert node is not None
    assert node.name() == "Zone_A"
    # docs:end child_by_name


@pytest.mark.doc_example(target='noder.core.Navigation.by_name')
def test_by_name():
    # docs:start by_name
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    node = tree.pick().by_name("Marker")
    assert node is not None
    assert node.name() == "Marker"
    # docs:end by_name


@pytest.mark.doc_example(target='noder.core.Navigation.all_by_name')
def test_all_by_name():
    # docs:start all_by_name
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    matches = tree.pick().all_by_name("Coords")
    assert len(matches) == 2
    # docs:end all_by_name


@pytest.mark.doc_example(target='noder.core.Navigation.by_name_regex')
def test_by_name_regex():
    # docs:start by_name_regex
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    node = tree.pick().by_name_regex(r"Zone_\w")
    assert node is not None
    assert node.name().startswith("Zone_")
    # docs:end by_name_regex


@pytest.mark.doc_example(target='noder.core.Navigation.all_by_name_regex')
def test_all_by_name_regex():
    # docs:start all_by_name_regex
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    matches = tree.pick().all_by_name_regex(r"Zone_\w")
    assert len(matches) == 2
    # docs:end all_by_name_regex


@pytest.mark.doc_example(target='noder.core.Navigation.by_name_glob')
def test_by_name_glob():
    # docs:start by_name_glob
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    node = tree.pick().by_name_glob("Zone_*")
    assert node is not None
    assert node.name().startswith("Zone_")
    # docs:end by_name_glob


@pytest.mark.doc_example(target='noder.core.Navigation.all_by_name_glob')
def test_all_by_name_glob():
    # docs:start all_by_name_glob
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    matches = tree.pick().all_by_name_glob("Zone_*")
    assert len(matches) == 2
    # docs:end all_by_name_glob


@pytest.mark.doc_example(target='noder.core.Navigation.child_by_type')
def test_child_by_type():
    # docs:start child_by_type
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    node = tree.pick().child_by_type("Zone_t")
    assert node is not None
    assert node.type() == "Zone_t"
    # docs:end child_by_type


@pytest.mark.doc_example(target='noder.core.Navigation.by_type')
def test_by_type():
    # docs:start by_type
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    node = tree.pick().by_type("UserDefinedData_t")
    assert node is not None
    assert node.name() == "Marker"
    # docs:end by_type


@pytest.mark.doc_example(target='noder.core.Navigation.all_by_type')
def test_all_by_type():
    # docs:start all_by_type
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    matches = tree.pick().all_by_type("DataArray_t")
    assert len(matches) == 2
    # docs:end all_by_type


@pytest.mark.doc_example(target='noder.core.Navigation.by_type_regex')
def test_by_type_regex():
    # docs:start by_type_regex
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    node = tree.pick().by_type_regex(r".*Defined.*")
    assert node is not None
    assert node.type() == "UserDefinedData_t"
    # docs:end by_type_regex


@pytest.mark.doc_example(target='noder.core.Navigation.all_by_type_regex')
def test_all_by_type_regex():
    # docs:start all_by_type_regex
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    matches = tree.pick().all_by_type_regex(r".*Array.*")
    assert len(matches) == 2
    # docs:end all_by_type_regex


@pytest.mark.doc_example(target='noder.core.Navigation.by_type_glob')
def test_by_type_glob():
    # docs:start by_type_glob
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    node = tree.pick().by_type_glob("*Defined*")
    assert node is not None
    assert node.type() == "UserDefinedData_t"
    # docs:end by_type_glob


@pytest.mark.doc_example(target='noder.core.Navigation.all_by_type_glob')
def test_all_by_type_glob():
    # docs:start all_by_type_glob
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    matches = tree.pick().all_by_type_glob("*Array*")
    assert len(matches) == 2
    # docs:end all_by_type_glob


@pytest.mark.doc_example(target='noder.core.Navigation.by_predicate')
def test_by_predicate():
    # docs:start by_predicate
    from noder import new_node

    tree = new_node("Simulation", "CGNSTree_t")
    zone = new_node("Zone_A", "Zone_t", parent=tree)
    pressure = new_node("Pressure", "DataArray_t", 101325.0, parent=zone)

    node = tree.pick().by_predicate(
        "/ n:Zone_A / n:Pressure & t:DataArray_t & d:>=100000 & l:1"
    )
    assert node is pressure
    # docs:end by_predicate


@pytest.mark.doc_example(target='noder.core.Navigation.all_by_predicate')
def test_all_by_predicate():
    # docs:start all_by_predicate
    from noder import new_node

    tree = new_node("Simulation", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", parent=tree)
    pressure_a = new_node("Pressure", "DataArray_t", 101325.0, parent=zone_a)
    new_node("Temperature", "DataArray_t", 280.0, parent=zone_a)
    new_node("Pressure", "DataArray_t", 99000.0, parent=zone_b)

    matches = tree.pick().all_by_predicate(
        "/ n:Zone_* / (n:Pressure | n:Temperature) & t:DataArray_t & d:>=100000"
    )
    assert matches == [pressure_a]
    # docs:end all_by_predicate


@pytest.mark.doc_example(target='noder.core.Navigation.child_by_data')
def test_child_by_data():
    # docs:start child_by_data
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    node = tree.pick().child_by_data("prefix_B")
    assert node is not None
    assert node.name() == "Zone_B"
    # docs:end child_by_data


@pytest.mark.doc_example(target='noder.core.Navigation.by_data')
def test_by_data():
    # docs:start by_data
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    node = tree.pick().by_data("prefix_A")
    assert node is not None
    assert node.name() == "Zone_A"
    # docs:end by_data


@pytest.mark.doc_example(target='noder.core.Navigation.by_data_glob')
def test_by_data_glob():
    # docs:start by_data_glob
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    node = tree.pick().by_data_glob("prefix_B")
    assert node is not None
    assert node.name() == "Zone_B"
    # docs:end by_data_glob


@pytest.mark.doc_example(target='noder.core.Navigation.all_by_data')
def test_all_by_data():
    # docs:start all_by_data
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    matches = tree.pick().all_by_data(3)
    assert len(matches) == 2
    # docs:end all_by_data


@pytest.mark.doc_example(target='noder.core.Navigation.all_by_data_glob')
def test_all_by_data_glob():
    # docs:start all_by_data_glob
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    matches = tree.pick().all_by_data_glob("prefix_*")
    assert len(matches) == 2
    # docs:end all_by_data_glob


@pytest.mark.doc_example(target='noder.core.Navigation.by_and')
def test_by_and():
    # docs:start by_and
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    node = tree.pick().by_and(name="Marker", type="UserDefinedData_t", data=7)
    assert node is not None
    assert node.name() == "Marker"
    # docs:end by_and


@pytest.mark.doc_example(target='noder.core.Navigation.all_by_and')
def test_all_by_and():
    # docs:start all_by_and
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    matches = tree.pick().all_by_and(type="DataArray_t", data=3)
    assert len(matches) == 2
    # docs:end all_by_and


@pytest.mark.doc_example(target='noder.core.Navigation.by_and_glob')
def test_by_and_glob():
    # docs:start by_and_glob
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    node = tree.pick().by_and_glob(name="Zone_*", type="Zone_t", data="prefix_*")
    assert node is not None
    assert node.name() == "Zone_A"
    # docs:end by_and_glob


@pytest.mark.doc_example(target='noder.core.Navigation.all_by_and_glob')
def test_all_by_and_glob():
    # docs:start all_by_and_glob
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    matches = tree.pick().all_by_and_glob(name="Zone_*", type="Zone_t", data="prefix_*")
    assert len(matches) == 2
    # docs:end all_by_and_glob


@pytest.mark.doc_example(target='noder.core.Node.get')
@pytest.mark.doc_example(target='noder.core.Node.group')
def test_node_get_group():
    # docs:start node_get_group
    from noder import new_node

    tree = new_node("root", "CGNSTree_t")
    zone_a = new_node("Zone_A", "Zone_t", "prefix_A", parent=tree)
    zone_b = new_node("Zone_B", "Zone_t", "prefix_B", parent=tree)
    new_node("Coords", "DataArray_t", 3, parent=zone_a)
    new_node("Marker", "UserDefinedData_t", 7, parent=zone_a)
    new_node("Coords", "DataArray_t", 3, parent=zone_b)
    node = tree.get(name="Zone_*", type="Zone_t", data="prefix_A")
    matches = tree.group(name="Zone_*", type="Zone_t", data="prefix_*")
    assert node is not None
    assert len(matches) == 2
    # docs:end node_get_group
