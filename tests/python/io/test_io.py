import os, shutil
import subprocess
import sys
import pytest
import numpy as np
import noder
import noder.array.data_types as dtypes

try:
    import noder.core.io as gio
    import noder.tests.io as giocpp
    ENABLE_HDF5_IO = hasattr(gio, "write_numpy")
except ImportError:
    ENABLE_HDF5_IO = False

pytestmark = pytest.mark.skipif(not ENABLE_HDF5_IO, reason="HDF5 support not enabled in the build.")


def _write_handcrafted_lazy_cgns_file(filename):
    h5py = pytest.importorskip("h5py")
    with h5py.File(filename, "w", track_order=True) as h5file:
        h5file.attrs["name"] = np.bytes_("HDF5 MotherNode")
        h5file.attrs["label"] = np.bytes_("Root Node of HDF5 File")
        h5file.attrs["type"] = np.bytes_("MT")

        entries = [
            ("First", "I4", np.array([7], dtype=np.int32)),
            ("Second", "C1", np.frombuffer(b"BLADE\x00", dtype=np.int8)),
            ("Third", "MT", None),
        ]
        for name, cgns_type, payload in entries:
            group = h5file.create_group(name, track_order=True)
            group.attrs["name"] = np.bytes_(name)
            group.attrs["label"] = np.bytes_("DataArray_t")
            group.attrs["type"] = np.bytes_(cgns_type)
            if payload is not None:
                group.create_dataset(" data", data=payload)

        nested = h5file.create_group("Nested", track_order=True)
        nested.attrs["name"] = np.bytes_("Nested")
        nested.attrs["label"] = np.bytes_("UserDefinedData_t")
        nested.attrs["type"] = np.bytes_("MT")
        leaf = nested.create_group("Leaf", track_order=True)
        leaf.attrs["name"] = np.bytes_("Leaf")
        leaf.attrs["label"] = np.bytes_("DataArray_t")
        leaf.attrs["type"] = np.bytes_("I4")
        leaf.create_dataset(" data", data=np.array([42], dtype=np.int32))


def test_lazy_hdf5_reader_is_metadata_first_and_navigation_aware(tmp_path):
    filename = str(tmp_path / "lazy.cgns")
    _write_handcrafted_lazy_cgns_file(filename)

    reader = gio.LazyHdf5Reader(filename)
    root = reader.root()

    assert reader.is_open()
    assert root.children_load_state() == "unloaded"
    assert root.loaded_children() == []
    assert root.child_count() == 4
    assert root.children_load_state() == "unloaded"
    assert root.loaded_children() == []

    reader.ensure_children_loaded(root, 2)
    assert root.children_load_state() == "partial"
    assert [child.name() for child in root.loaded_children()] == ["First", "Second"]
    assert root.loaded_children()[0].has_data()
    assert root.loaded_children()[0].children_load_state() == "unloaded"

    first = root.loaded_children()[0]
    assert not first.data_is_loaded()
    assert first.data_is_scalar()
    assert not first.data_is_string()
    assert not first.data_is_loaded()
    np.testing.assert_array_equal(first.numpy(), np.array([7], dtype=np.int32))
    assert first.data_is_loaded()

    second = root.loaded_children()[1]
    assert second.data().extractString() == "BLADE"

    # Existing Navigation APIs resolve the remaining lazy metadata as needed.
    third = root.pick().by_name("Third")
    assert third is not None
    assert root.children_load_state() == "complete"
    assert [child.name() for child in root.loaded_children()] == [
        "First", "Second", "Third", "Nested"
    ]

    nested = root.pick().by_name("Nested")
    assert nested.child_count() == 1
    assert nested is not None
    assert nested.children_load_state() == "unloaded"
    leaf = root.pick().by_name("Leaf")
    assert leaf is not None
    assert int(leaf.numpy()[0]) == 42

    reader.close()
    assert not reader.is_open()


def test_lazy_reader_close_keeps_loaded_payloads_and_blocks_unloaded_reads(tmp_path):
    filename = str(tmp_path / "lazy-close.cgns")
    _write_handcrafted_lazy_cgns_file(filename)

    reader = gio.LazyHdf5Reader(filename)
    root = reader.root()
    reader.ensure_children_loaded(root)
    first = reader.node_at_path("First")
    second = reader.node_at_path("Second")
    assert first is not None
    assert second is not None

    np.testing.assert_array_equal(first.numpy(), np.array([7], dtype=np.int32))
    assert first.data_is_loaded()
    assert not second.data_is_loaded()

    reader.close()

    np.testing.assert_array_equal(first.numpy(), np.array([7], dtype=np.int32))
    with pytest.raises(RuntimeError, match="file is closed"):
        second.numpy()


def test_read_from_path_keeps_hdf5_payloads_lazy_and_detaches_result(tmp_path):
    filename = str(tmp_path / "read_from_path.cgns")
    _write_handcrafted_lazy_cgns_file(filename)

    selected = noder.read_from_path(filename, "Nested/Leaf")

    assert selected is not None
    assert selected.name() == "Leaf"
    assert selected.parent() is None
    assert not selected.data_is_loaded()
    np.testing.assert_array_equal(selected.numpy(), np.array([42], dtype=np.int32))


def test_lazy_reader_node_at_path_does_not_expand_unrelated_root_children(tmp_path):
    filename = str(tmp_path / "node_at_path.cgns")
    _write_handcrafted_lazy_cgns_file(filename)

    reader = gio.LazyHdf5Reader(filename)
    root = reader.root()
    selected = reader.node_at_path("Nested/Leaf")

    assert selected is not None
    assert selected.name() == "Leaf"
    assert selected.parent() is None
    assert root.loaded_children() == []
    assert root.children_load_state() == "unloaded"

    other = reader.node_at_path("First")
    assert other is not None
    assert other.name() == "First"
    np.testing.assert_array_equal(other.numpy(), np.array([7], dtype=np.int32))
    assert root.loaded_children() == []
    reader.close()


def test_hdf5_safe_mode_keeps_valid_nodes_and_marks_corruption(tmp_path):
    h5py = pytest.importorskip("h5py")
    filename = tmp_path / "safe-mode.cgns"
    with h5py.File(filename, "w", track_order=True) as h5file:
        h5file.attrs["name"] = np.bytes_("HDF5 MotherNode")
        h5file.attrs["label"] = np.bytes_("Root Node of HDF5 File")
        h5file.attrs["type"] = np.bytes_("MT")

        malformed = h5file.create_group("MissingLabel", track_order=True)
        malformed.attrs["name"] = np.bytes_("MissingLabel")
        malformed.attrs["type"] = np.bytes_("MT")

        zero = h5file.create_group("Zero", track_order=True)
        zero.attrs["name"] = np.bytes_("Zero")
        zero.attrs["label"] = np.bytes_("DataArray_t")
        zero.attrs["type"] = np.bytes_("I4")
        zero.create_dataset(" data", shape=(0,), dtype=np.int32)

        valid = h5file.create_group("Valid", track_order=True)
        valid.attrs["name"] = np.bytes_("Valid")
        valid.attrs["label"] = np.bytes_("UserDefinedData_t")
        valid.attrs["type"] = np.bytes_("MT")

    reader = gio.LazyHdf5Reader(str(filename), safe_mode=True)
    root = reader.root()
    root.ensure_children_loaded()
    assert reader.safe_mode()
    assert reader.has_warnings()
    assert [child.name() for child in root.loaded_children()] == [
        "Corrupted", "Zero", "Valid"
    ]
    marker = root.loaded_children()[0]
    assert marker.type() == "Corrupted_t"
    assert str(filename) in marker.data().extractString()
    assert "/MissingLabel" in marker.data().extractString()

    root.loaded_children()[1].numpy()
    assert [child.name() for child in root.loaded_children()] == [
        "Corrupted", "Zero", "Valid", "Corrupted.0"
    ]
    reader.close()

    eager = gio.read(str(filename), safe_mode=True)
    assert [child.name() for child in eager.children()] == [
        "Corrupted", "Valid", "Corrupted.0"
    ]
    assert [child.type() for child in eager.children()] == [
        "Corrupted_t", "UserDefinedData_t", "Corrupted_t"
    ]


def _new_cgns_tree():
    from noder.core import Node

    tree = Node("CGNSTree", "CGNSTree_t")
    version = Node("CGNSLibraryVersion", "CGNSLibraryVersion_t")
    version.set_data(np.array([4.0], dtype=np.float32))
    base = Node("Base", "CGNSBase_t")
    base.set_data(np.array([3, 3], dtype=np.int32))
    zone = Node("Zone", "Zone_t")
    zone.set_data(np.array([2, 1, 0], dtype=np.int32))

    base.add_child(zone)
    tree.add_children([version, base])
    return tree


def _write_handcrafted_cgns_dataset(filename, node_path, cgns_type, shape, *, dtype=np.int32, chunks=None):
    h5py = pytest.importorskip("h5py")
    with h5py.File(filename, "w", track_order=True) as h5file:
        h5file.attrs["name"] = np.bytes_("HDF5 MotherNode")
        h5file.attrs["label"] = np.bytes_("Root Node of HDF5 File")
        h5file.attrs["type"] = np.bytes_("MT")

        parent = h5file
        components = [component for component in node_path.strip("/").split("/") if component]
        for index, component in enumerate(components):
            parent = parent.create_group(component, track_order=True)
            parent.attrs["name"] = np.bytes_(component)
            parent.attrs["label"] = np.bytes_("DataArray_t")
            parent.attrs["type"] = np.bytes_("MT" if index < len(components) - 1 else cgns_type)

        dataset_kwargs = {"shape": shape, "dtype": dtype}
        if chunks is not None:
            dataset_kwargs["chunks"] = chunks
        else:
            dataset_kwargs["data"] = np.zeros(shape, dtype=dtype)
        parent.create_dataset(" data", **dataset_kwargs)


def _write_handcrafted_array_constructor_file(filename, node_path, *, shape=(2, 3), cgns_type="I4", chunks=None):
    _write_handcrafted_cgns_dataset(filename, node_path, cgns_type, shape, chunks=chunks)

@pytest.mark.parametrize("dtype", dtypes.floating_and_integral_types)
@pytest.mark.parametrize("order", ["C", "F"])
def test_write_and_read_numerical_numpy(tmp_path, dtype, order):
    os.makedirs(tmp_path, exist_ok=True)
    tmp_filename = str(tmp_path/'test.hdf5')
    a = np.array([[1,2,3],[4,5,6]],dtype=dtypes.to_numpy_dtype[dtype], order=order)
    gio.write_numpy(a, tmp_filename)
    b = gio.read_numpy(tmp_filename, order=order)
    assert np.all(a==b)
    assert a.flags['C_CONTIGUOUS'] == b.flags['C_CONTIGUOUS']
    assert a.flags['F_CONTIGUOUS'] == b.flags['F_CONTIGUOUS']

@pytest.mark.parametrize("input", ["tortilla", b"tortilla", list(b"tortilla")])
def test_write_and_read_str(tmp_path, input):
    os.makedirs(tmp_path, exist_ok=True)
    tmp_filename = str(tmp_path/'test.hdf5')
    a = np.array(input)
    gio.write_numpy(a, tmp_filename)
    b = gio.read_numpy(tmp_filename)

    a_str = ''.join(str(a.tobytes().decode('utf-8')).split('\x00'))
    b_str = ''.join(str(b.tobytes().decode('utf-8')).split('\x00'))

    assert a_str == b_str

def test_write_str_byte(tmp_path):
    os.makedirs(tmp_path, exist_ok=True)
    tmp_filename = str(tmp_path/'test.hdf5')
    
    test_string = b"hello world!"
    gio.write_numpy(np.array(test_string), tmp_filename)
    
    b = gio.read_numpy(tmp_filename)
    a_str = ''.join(str(test_string.decode('utf-8')).split('\x00'))
    b_str = ''.join(str(b.tobytes().decode('utf-8')).split('\x00'))

    assert a_str == b_str

def test_write_str_byte_list(tmp_path):
    os.makedirs(tmp_path, exist_ok=True)
    tmp_filename = str(tmp_path/'test.hdf5')
    
    test_string = b"hello world!"
    gio.write_numpy(np.array([test_string]), tmp_filename)
    
    b = gio.read_numpy(tmp_filename)
    a_str = ''.join(str(test_string.decode('utf-8')).split('\x00'))
    b_str = ''.join(str(b.tobytes().decode('utf-8')).split('\x00'))

    assert a_str == b_str

def test_write_nodes(tmp_path):
    os.makedirs(tmp_path, exist_ok=True)
    tmp_filename = str(tmp_path/'test.hdf5')

    giocpp.test_write_nodes(tmp_filename)

def test_read(tmp_path):
    os.makedirs(tmp_path, exist_ok=True)
    tmp_filename = str(tmp_path/'test.hdf5')

    node = giocpp.test_read(tmp_filename)

    b = node.pick().by_name("b")
    assert b is not None
    assert len(b.data().getPyArray()) == 5

    c = node.pick().by_name("c")
    assert c is not None
    assert c.data().extractString() == "toto"

def test_write_nodes_cgns_attrs_layout(tmp_path):
    os.makedirs(tmp_path, exist_ok=True)
    tmp_filename = str(tmp_path/'test_attrs.hdf5')

    from noder.core import new_node
    a = new_node("a", "DataArray_t")
    b = new_node("b", "DataArray_t")
    c = new_node("c", "DataArray_t")
    c.set_data(np.array([1, 2, 3], dtype=np.int32))
    a / b / c
    a.write(tmp_filename)


def _new_type_handling_tree():
    from noder import Node

    root = Node("Types", "UserDefinedData_t")
    payloads = {
        "Boolean": np.array([True, False], dtype=np.bool_),
        "Int8": np.array([-2, 3], dtype=np.int8),
        "Int16": np.array([-4, 5], dtype=np.int16),
        "UInt8": np.array([6, 7], dtype=np.uint8),
        "UInt16": np.array([8, 9], dtype=np.uint16),
        "Complex32": np.array([1 + 2j, 3 - 4j], dtype=np.complex64),
        "Complex64": np.array([5 + 6j, 7 - 8j], dtype=np.complex128),
    }
    for name, values in payloads.items():
        child = Node(name, "DataArray_t")
        child.set_data(values)
        root.add_child(child)
    return root, payloads


def test_cgns_strict_type_writes_promote_and_complex_roundtrip(tmp_path):
    h5py = pytest.importorskip("h5py")
    from noder import read

    filename = tmp_path / "strict_types.cgns"
    root, values = _new_type_handling_tree()
    root.write(str(filename))

    with h5py.File(filename, "r") as h5file:
        expected_types = {
            "Boolean": "I4", "Int8": "I4", "Int16": "I4",
            "UInt8": "U4", "UInt16": "U4", "Complex32": "X4", "Complex64": "X8",
        }
        for name, cgns_type in expected_types.items():
            assert h5file[f"Types/{name}"].attrs["type"].decode() == cgns_type

    loaded = read(str(filename))
    for name in ("Boolean", "Int8", "Int16"):
        node = loaded.get_at_path(f"Types/{name}", path_is_relative=True)
        np.testing.assert_array_equal(node.numpy(), values[name].astype(np.int32))
        assert node.numpy().dtype == np.dtype(np.int32)
    for name in ("UInt8", "UInt16"):
        node = loaded.get_at_path(f"Types/{name}", path_is_relative=True)
        np.testing.assert_array_equal(node.numpy(), values[name].astype(np.uint32))
        assert node.numpy().dtype == np.dtype(np.uint32)
    for name in ("Complex32", "Complex64"):
        node = loaded.get_at_path(f"Types/{name}", path_is_relative=True)
        np.testing.assert_array_equal(node.numpy(), values[name])

    lazy = gio.LazyHdf5Reader(str(filename))
    try:
        int8_node = lazy.node_at_path("Types/Int8")
        complex_node = lazy.node_at_path("Types/Complex32")
        assert int8_node.numpy().dtype == np.dtype(np.int32)
        np.testing.assert_array_equal(complex_node.numpy(), values["Complex32"])
    finally:
        lazy.close()


def test_cgns_non_strict_types_preserve_boolean_and_narrow_widths(tmp_path):
    h5py = pytest.importorskip("h5py")
    from noder import read

    filename = tmp_path / "non_strict_types.cgns"
    root, values = _new_type_handling_tree()
    root.write(str(filename), strict_types=False)

    with h5py.File(filename, "r") as h5file:
        assert h5file["Types/Boolean"].attrs["type"].decode() == "B1"
        assert h5file["Types/Int8"].attrs["type"].decode() == "I1"
        assert h5file["Types/UInt16"].attrs["type"].decode() == "U2"

    loaded = read(str(filename), strict_types=False)
    for name, original in values.items():
        node = loaded.get_at_path(f"Types/{name}", path_is_relative=True)
        np.testing.assert_array_equal(node.numpy(), original)
        assert node.numpy().dtype == original.dtype

    strict_loaded = read(str(filename))
    assert strict_loaded.get_at_path("Types/Boolean", path_is_relative=True).numpy().dtype == np.dtype(np.int32)


def test_lazy_reader_inspects_source_cgns_types_without_loading_payloads(tmp_path):
    filename = tmp_path / "inspect_source_types.cgns"
    root, values = _new_type_handling_tree()
    root.write(str(filename), strict_types=False)

    reader = gio.LazyHdf5Reader(str(filename), strict_types=True)
    try:
        boolean_nodes = reader.find_nodes_by_cgns_type(" b1 ")
        int8_nodes = reader.find_nodes_by_cgns_type("i1")
        assert [node.name() for node in boolean_nodes] == ["Boolean"]
        assert [node.name() for node in int8_nodes] == ["Int8"]

        boolean = boolean_nodes[0]
        assert boolean.path().endswith("Types/Boolean")
        assert reader.cgns_type_attribute(boolean) == "B1"
        assert not boolean.data_is_loaded()

        np.testing.assert_array_equal(boolean.numpy(), values["Boolean"].astype(np.int32))
        assert boolean.numpy().dtype == np.dtype(np.int32)
        assert reader.cgns_type_attribute(boolean) == "B1"
    finally:
        reader.close()


def test_save_this_node_only_applies_strict_type_policy(tmp_path):
    h5py = pytest.importorskip("h5py")
    from noder import Node

    filename = tmp_path / "save_strict_types.cgns"
    root = Node("Types", "UserDefinedData_t")
    flag = Node("Flag", "DataArray_t")
    flag.set_data(np.array([True, False], dtype=np.bool_))
    root.add_child(flag)
    root.write(str(filename))

    flag.save_this_node_only(str(filename), strict_types=False)
    with h5py.File(filename, "r") as h5file:
        assert h5file["Types/Flag"].attrs["type"].decode() == "B1"

    flag.save_this_node_only(str(filename), strict_types=True)
    with h5py.File(filename, "r") as h5file:
        assert h5file["Types/Flag"].attrs["type"].decode() == "I4"


@pytest.mark.parametrize(
    ("name_bytes", "expected_attr_bytes", "warns"),
    [(32, 33, False), (33, 65, True), (64, 65, True)],
)
def test_cgns_node_names_support_standard_and_extended_lengths(
    tmp_path, capfd, name_bytes, expected_attr_bytes, warns
):
    h5py = pytest.importorskip("h5py")
    from noder import new_node, read

    name = "N" * name_bytes
    filename = str(tmp_path / "long_cgns_name.cgns")
    parent = new_node("Parent", "UserDefinedData_t")
    child = new_node(name, "DataArray_t", data=np.array([7], dtype=np.int32))
    parent.add_child(child)

    parent.write(filename)

    warning = capfd.readouterr().err
    if warns:
        assert f"/Parent/{name}" in warning
        assert "non-standard extended name attribute" in warning
    else:
        assert warning == ""

    loaded = read(filename)
    assert loaded.pick().by_name(name).name() == name

    lazy_reader = gio.LazyHdf5Reader(filename)
    try:
        assert lazy_reader.node_at_path(f"Parent/{name}").name() == name
    finally:
        lazy_reader.close()

    with h5py.File(filename, "r") as h5file:
        node_group = h5file[f"Parent/{name}"]
        assert node_group.attrs.get_id("name").dtype.itemsize == expected_attr_bytes
        assert node_group.attrs.get_id("label").dtype.itemsize == 33
        assert h5file[" hdf5version"].shape == (33,)


def test_cgns_node_name_hard_limit_rejects_writes_without_truncating_file(tmp_path):
    from noder import new_node, read

    filename = str(tmp_path / "hard_name_limit.cgns")
    original = new_node("Original", "UserDefinedData_t")
    original.write(filename)

    too_long = new_node("N" * 65, "UserDefinedData_t")
    with pytest.raises(ValueError, match="maximum supported length is 64 bytes"):
        too_long.write(filename)

    assert read(filename).pick().by_name("Original") is not None


def test_save_this_node_only_preserves_extended_cgns_name(tmp_path, capfd):
    h5py = pytest.importorskip("h5py")
    from noder import Node, read

    filename = str(tmp_path / "save_extended_cgns_name.cgns")
    name = "N" * 33
    root = Node("root", "UserDefinedData_t")
    child = Node(name, "DataArray_t")
    child.set_data(np.array([1], dtype=np.int32))
    root.add_child(child)
    root.write(filename)
    capfd.readouterr()

    child.set_data(np.array([2], dtype=np.int32))
    child.save_this_node_only(filename)

    assert f"/root/{name}" in capfd.readouterr().err
    with h5py.File(filename, "r") as h5file:
        assert h5file[f"root/{name}"].attrs.get_id("name").dtype.itemsize == 65
    assert read(filename).pick().by_name(name).name() == name


def test_cgns_node_name_hard_limit_applies_to_eager_and_lazy_reads(tmp_path):
    h5py = pytest.importorskip("h5py")
    from noder import read

    filename = str(tmp_path / "too_long_cgns_name.cgns")
    name = "N" * 65
    with h5py.File(filename, "w", track_order=True) as h5file:
        h5file.attrs["name"] = np.bytes_("HDF5 MotherNode")
        h5file.attrs["label"] = np.bytes_("Root Node of HDF5 File")
        h5file.attrs["type"] = np.bytes_("MT")
        node_group = h5file.create_group(name, track_order=True)
        node_group.attrs["name"] = np.bytes_(name)
        node_group.attrs["label"] = np.bytes_("DataArray_t")
        node_group.attrs["type"] = np.bytes_("MT")

    with pytest.raises(RuntimeError, match="maximum supported length is 64 bytes"):
        read(filename)

    lazy_reader = gio.LazyHdf5Reader(filename)
    try:
        with pytest.raises(RuntimeError, match="maximum supported length is 64 bytes"):
            lazy_reader.node_at_path(name)
    finally:
        lazy_reader.close()


def test_write_cgns_tree_without_root_wrapper(tmp_path):
    os.makedirs(tmp_path, exist_ok=True)
    tmp_filename = str(tmp_path / "test_cgns_tree.cgns")

    tree = _new_cgns_tree()
    tree.write(tmp_filename)

    root_links = giocpp.list_root_links(tmp_filename)

    assert "CGNSTree" not in root_links
    assert "CGNSLibraryVersion" in root_links
    assert "Base" in root_links


def test_write_uses_runtime_hdf5_version_metadata(tmp_path):
    os.makedirs(tmp_path, exist_ok=True)
    tmp_filename = str(tmp_path / "test_hdf5_version.cgns")

    _new_cgns_tree().write(tmp_filename)

    assert giocpp.read_root_hdf5_version(tmp_filename) == giocpp.runtime_hdf5_version()


def test_write_link_nodes(tmp_path):
    os.makedirs(tmp_path, exist_ok=True)
    tmp_filename = str(tmp_path/'test_links.hdf5')
    giocpp.test_write_link_nodes(tmp_filename)

def test_read_links(tmp_path):
    os.makedirs(tmp_path, exist_ok=True)
    tmp_filename = str(tmp_path/'test_links.hdf5')

    node = giocpp.test_read_links(tmp_filename)
    link_node = node.pick().by_name("target_link")

    assert link_node is not None
    assert link_node.has_link_target()
    assert link_node.link_target_file() == "."
    assert link_node.link_target_path() == "/root/target"


@pytest.mark.parametrize("write_order", ["C", "F"])
@pytest.mark.parametrize("read_order", ["C", "F"])
def test_cgns_node_array_roundtrip_respects_requested_order(tmp_path, write_order, read_order):
    from noder import new_node, read

    data = np.array([[1, 2, 3], [4, 5, 6]], dtype=np.int32, order=write_order)
    root = new_node("root", "UserDefinedData_t")
    array_node = new_node("array", "DataArray_t", data=data)
    root.add_child(array_node)
    filename = str(tmp_path / "ordered.cgns")

    root.write(filename)
    loaded = read(filename, order=read_order).get_at_path("root/array").data().getPyArray()

    np.testing.assert_array_equal(loaded, data)
    assert loaded.flags["C_CONTIGUOUS"] is (read_order == "C" or loaded.ndim <= 1)
    assert loaded.flags["F_CONTIGUOUS"] is (read_order == "F" or loaded.ndim <= 1)

def test_read_rank_2_cgns_string_dataset(tmp_path):
    h5py = pytest.importorskip("h5py")
    from noder import read

    filename = tmp_path / "rank_2_string.cgns"
    with h5py.File(filename, "w", track_order=True) as h5file:
        h5file.attrs["name"] = np.bytes_("HDF5 MotherNode")
        h5file.attrs["label"] = np.bytes_("Root Node of HDF5 File")
        h5file.attrs["type"] = np.bytes_("MT")

        node = h5file.create_group("DimensionalUnits", track_order=True)
        node.attrs["name"] = np.bytes_("DimensionalUnits")
        node.attrs["label"] = np.bytes_("DimensionalUnits_t")
        node.attrs["type"] = np.bytes_("C1")
        node.attrs["flags"] = np.array([1], dtype=np.int32)

        data = np.zeros((32, 5), dtype=np.int8, order='F')
        for row, value in enumerate([b"Kilogram", b"Meter", b"Second", b"Kelvin", b"Radian"]):
            data[:len(value), row] = np.frombuffer(value, dtype=np.int8)
        node.create_dataset(" data", data=data)

    loaded = read(str(filename))
    array = loaded.pick().by_name("DimensionalUnits").data().getPyArray()

    assert array.shape == (32, 5), f"Expected (32, 5), got {array.shape}"
    assert array.dtype == '|S1', f"Expected |S1, got {array.dtype}"
    # Each column of the array corresponds to one input string (CGNS F-contiguous convention).
    assert array[:, 0].tobytes().rstrip(b'\x00') == b"Kilogram"
    assert array[:, 4].tobytes().rstrip(b'\x00') == b"Radian"

    # interpret_data("rows") returns strings column-by-column for 2D C1 data.
    assert loaded.pick().by_name("DimensionalUnits").interpret_data("rows") == [
        "Kilogram", "Meter", "Second", "Kelvin", "Radian"
    ]


def test_read_rank_2_cgns_string_dataset_lazy(tmp_path):
    h5py = pytest.importorskip("h5py")
    from noder import read_from_path
    from noder.core.io import LazyHdf5Reader

    filename = tmp_path / "rank_2_string_lazy.cgns"
    with h5py.File(filename, "w", track_order=True) as h5file:
        h5file.attrs["name"] = np.bytes_("HDF5 MotherNode")
        h5file.attrs["label"] = np.bytes_("Root Node of HDF5 File")
        h5file.attrs["type"] = np.bytes_("MT")

        node = h5file.create_group("DimensionalUnits", track_order=True)
        node.attrs["name"] = np.bytes_("DimensionalUnits")
        node.attrs["label"] = np.bytes_("DimensionalUnits_t")
        node.attrs["type"] = np.bytes_("C1")
        node.attrs["flags"] = np.array([1], dtype=np.int32)

        data = np.zeros((32, 5), dtype=np.int8, order='F')
        for row, value in enumerate([b"Kilogram", b"Meter", b"Second", b"Kelvin", b"Radian"]):
            data[:len(value), row] = np.frombuffer(value, dtype=np.int8)
        node.create_dataset(" data", data=data)

    # Lazy path via read_from_path.
    lazy_node = read_from_path(str(filename), "/DimensionalUnits")
    assert lazy_node is not None
    lazy_array = lazy_node.numpy()
    assert lazy_array.shape == (32, 5), f"Expected (32, 5), got {lazy_array.shape}"
    assert lazy_array.dtype == '|S1', f"Expected |S1, got {lazy_array.dtype}"
    assert lazy_array[:, 0].tobytes().rstrip(b'\x00') == b"Kilogram"
    assert lazy_array[:, 4].tobytes().rstrip(b'\x00') == b"Radian"
    assert lazy_node.interpret_data("rows") == ["Kilogram", "Meter", "Second", "Kelvin", "Radian"]

    # Lazy path via LazyHdf5Reader.
    reader = LazyHdf5Reader(str(filename))
    try:
        reader_node = reader.node_at_path("/DimensionalUnits")
        reader_array = reader_node.numpy()
        assert reader_array.shape == (32, 5)
        assert reader_array.dtype == '|S1'
        assert reader_node.interpret_data("rows") == ["Kilogram", "Meter", "Second", "Kelvin", "Radian"]
    finally:
        reader.close()


def test_read_empty_c1_dataset_eager_and_lazy(tmp_path):
    h5py = pytest.importorskip("h5py")
    from noder import read, read_from_path
    from noder.core.io import LazyHdf5Reader

    filename = tmp_path / "empty_descriptor.cgns"
    with h5py.File(filename, "w", track_order=True) as h5file:
        h5file.attrs["name"] = np.bytes_("HDF5 MotherNode")
        h5file.attrs["label"] = np.bytes_("Root Node of HDF5 File")
        h5file.attrs["type"] = np.bytes_("MT")

        descriptor = h5file.create_group("EmptyDescriptor", track_order=True)
        descriptor.attrs["name"] = np.bytes_("EmptyDescriptor")
        descriptor.attrs["label"] = np.bytes_("Descriptor_t")
        descriptor.attrs["type"] = np.bytes_("C1")
        descriptor.create_dataset(" data", shape=(0,), dtype=np.int8)

    # Empty C1 descriptors are valid in Maia-produced CGNS files. Noder's
    # Data API represents zero-size payloads as no data, but must read them.
    eager_node = read(str(filename), safe_mode=True).get(name="EmptyDescriptor")
    assert eager_node is not None
    assert eager_node.data() is None

    lazy_node = read_from_path(str(filename), "/EmptyDescriptor", safe_mode=True)
    assert lazy_node is not None
    assert lazy_node.data() is None

    reader = LazyHdf5Reader(str(filename), safe_mode=True)
    try:
        reader_node = reader.node_at_path("/EmptyDescriptor")
        assert reader_node is not None
        assert reader_node.data() is None
        assert not reader.has_warnings()
    finally:
        reader.close()


def test_rank_2_cgns_string_dataset_roundtrip_preserves_shape_and_dtype(tmp_path):
    h5py = pytest.importorskip("h5py")
    from noder import read, nodeToPyCGNS, pyCGNSToNode

    filename = tmp_path / "rank_2_string_roundtrip.cgns"
    with h5py.File(filename, "w", track_order=True) as h5file:
        h5file.attrs["name"] = np.bytes_("HDF5 MotherNode")
        h5file.attrs["label"] = np.bytes_("Root Node of HDF5 File")
        h5file.attrs["type"] = np.bytes_("MT")

        node = h5file.create_group("DimensionalUnits", track_order=True)
        node.attrs["name"] = np.bytes_("DimensionalUnits")
        node.attrs["label"] = np.bytes_("DimensionalUnits_t")
        node.attrs["type"] = np.bytes_("C1")
        node.attrs["flags"] = np.array([1], dtype=np.int32)

        data = np.zeros((32, 5), dtype=np.int8, order='F')
        for row, value in enumerate([b"Kilogram", b"Meter", b"Second", b"Kelvin", b"Radian"]):
            data[:len(value), row] = np.frombuffer(value, dtype=np.int8)
        node.create_dataset(" data", data=data)

    loaded = read(str(filename))
    du = loaded.pick().by_name("DimensionalUnits")

    # Verify read-time shape and dtype.
    array = du.numpy()
    assert array.shape == (32, 5), f"Expected (32, 5), got {array.shape}"
    assert array.dtype == "|S1", f"Expected |S1, got {array.dtype}"

    # Round-trip through pyCGNS must preserve shape and dtype.
    pytree = nodeToPyCGNS(loaded)
    reloaded = pyCGNSToNode(pytree)
    reloaded_du = reloaded.pick().by_name("DimensionalUnits")

    rt_array = reloaded_du.numpy()
    assert rt_array.shape == (32, 5), f"Roundtrip shape {rt_array.shape}"
    assert rt_array.dtype == "|S1", f"Roundtrip dtype {rt_array.dtype}"
    assert rt_array[:, 0].tobytes().rstrip(b"\x00") == b"Kilogram"
    assert rt_array[:, 4].tobytes().rstrip(b"\x00") == b"Radian"

    # interpret_data("rows") on round-tripped data returns one string per column.
    assert reloaded_du.interpret_data("rows") == [
        "Kilogram", "Meter", "Second", "Kelvin", "Radian"
    ]


def test_read_reports_exact_dataset_path_for_invalid_cgns_type(tmp_path):
    from noder import read

    filename = tmp_path / "invalid_type.cgns"
    _write_handcrafted_array_constructor_file(filename, "/Base/Zone", cgns_type="INVALID")

    with pytest.raises(RuntimeError) as error:
        read(str(filename))

    message = str(error.value)
    assert "for HDF5 dataset '/Base/Zone/ data'" in message
    assert "node path '/Base/Zone'" in message
    assert "CGNS type 'INVALID'" in message
    assert "shape [3, 2]" in message
    assert "Unsupported type in read: INVALID" in message


def test_read_reports_exact_dataset_path_for_array_shape_overflow(tmp_path):
    from noder import read

    filename = tmp_path / "overflow_shape.cgns"
    _write_handcrafted_array_constructor_file(
        filename,
        "/Base/Zone",
        shape=(2**32, 2**32),
        cgns_type="I4",
        chunks=(1, 1),
    )

    with pytest.raises(RuntimeError) as error:
        read(str(filename))

    message = str(error.value)
    assert "for HDF5 dataset '/Base/Zone/ data'" in message
    assert "node path '/Base/Zone'" in message
    assert "CGNS type 'I4'" in message
    assert "shape [4294967296, 4294967296]" in message
    assert "shape product overflow" in message


@pytest.mark.parametrize('order',['C','F'])
def test_slice_numpy_with_order(tmp_path, order):
    import numpy as np
    from noder import read_numpy, write_numpy

    a = np.array([[1,2],
                  [3,4]], order=order)

    expected_first_column = [1,3]

    assert a[:,0][0] == expected_first_column[0]
    assert a[:,0][1] == expected_first_column[1]

    write_numpy(a,str(tmp_path/"test.hdf"))
    b = read_numpy(str(tmp_path/"test.hdf"), order=order)

    assert b[:,0][0] == expected_first_column[0]
    assert b[:,0][1] == expected_first_column[1]


@pytest.mark.parametrize('order',['C','F'])
def test_slice_numpy_at_tree_with_order(tmp_path, order):
    import numpy as np
    from noder import new_node, read, Node

    a = np.array([[1,2],
                  [3,4]], order=order)

    expected_first_column = [1,3]

    assert a[:,0][0] == expected_first_column[0]
    assert a[:,0][1] == expected_first_column[1]
    
    t = new_node("a",data=a)
    t.write(str(tmp_path/"test.hdf"))

    r : Node = read(str(tmp_path/"test.hdf"))
    arr = r.pick().by_name("a").data().getPyArray()
    b = arr
    # if order == 'C':
    #     b = np.ascontiguousarray(arr)
    # elif order == 'F':
    #     b = np.asfortranarray(arr)


    # import pprint
    # assert False,f"{pprint.pformat(b.flags)}"

    assert b[:,0][0] == expected_first_column[0]
    assert b[:,0][1] == expected_first_column[1]



