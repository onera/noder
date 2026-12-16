"""Executable documentation examples."""

import numpy as np

import pytest

from noder import new_node

try:
    import noder.core.io as gio
    ENABLE_HDF5_IO = hasattr(gio, "write_numpy")
except ImportError:
    ENABLE_HDF5_IO = False

def get_all_paths_list(node, pathlist):
    pathlist += [ node.path() ]
    for child in node.children():
        get_all_paths_list(child, pathlist)

def get_all_paths(node):
    paths = []
    get_all_paths_list(node, paths)
    return paths

def _new_cgns_tree_with_base():
    tree = new_node("CGNSTree", "CGNSTree_t")
    new_node(
        "CGNSLibraryVersion",
        "CGNSLibraryVersion_t",
        np.array([4.0], dtype=np.float32),
        parent=tree,
    )
    base = new_node(
        "Base", "CGNSBase_t", np.array([3, 3], dtype=np.int32), parent=tree
    )
    return tree, base

if __name__ == '__main__':
    test_print_tree()

pytestmark = pytest.mark.doc


@pytest.mark.doc_example(target='noder.core.Node.add_child')
def test_add_child():
    # docs:start add_child
    from noder import new_node

    # Create nodes with the factory, then attach the child.
    a = new_node("a", "DataArray_t")
    b = new_node("b", "DataArray_t")

    a.add_child(b) # add b to a

    # check if we got the expected result
    expected_path_of_b = "a/b"
    assert b.path() == expected_path_of_b
    # docs:end add_child


@pytest.mark.doc_example(target='noder.core.Node.__init__')
def test_init():
    # docs:start init
    from noder import new_node

    node = new_node("zone", "Zone_t")
    assert node.name() == "zone"
    assert node.type() == "Zone_t"
    # docs:end init


@pytest.mark.doc_example(target='noder.core.Node.pick')
def test_pick():
    # docs:start pick
    from noder import new_node

    root = new_node("root", "DataArray_t")
    child = new_node("child", "DataArray_t", parent=root)

    assert root.pick().by_name("child") is child
    # docs:end pick


@pytest.mark.doc_example(target='noder.core.Node.name')
def test_name():
    # docs:start name
    from noder import new_node

    node = new_node("zone", "DataArray_t")
    assert node.name() == "zone"
    # docs:end name


@pytest.mark.doc_example(target='noder.core.Node.set_name')
def test_set_name():
    # docs:start set_name
    from noder import new_node

    node = new_node("zone", "DataArray_t")
    node.set_name("zone_updated")
    assert node.name() == "zone_updated"
    # docs:end set_name


@pytest.mark.doc_example(target='noder.core.Node.type')
def test_type():
    # docs:start type
    from noder import new_node

    node = new_node("zone", "Zone_t")
    assert node.type() == "Zone_t"
    # docs:end type


@pytest.mark.doc_example(target='noder.core.Node.set_type')
def test_set_type():
    # docs:start set_type
    from noder import new_node

    node = new_node("zone", "DataArray_t")
    node.set_type("UserDefinedData_t")
    assert node.type() == "UserDefinedData_t"
    # docs:end set_type


@pytest.mark.doc_example(target='noder.core.Node.data')
def test_data():
    # docs:start data
    from noder import new_node
    import numpy as np

    node = new_node("values", "DataArray_t", np.array([1, 2, 3], dtype=np.int32))
    assert np.array_equal(node.data().get_py_array(), np.array([1, 2, 3], dtype=np.int32))
    # docs:end data


@pytest.mark.doc_example(target='noder.core.Node.set_data')
def test_set_data():
    # docs:start set_data
    from noder import new_node
    import numpy as np

    node = new_node("values", "DataArray_t")
    node.set_data([1.0, 2.0, 3.0])  # list/tuple are accepted and converted
    assert np.array_equal(node.data().get_py_array(), np.array([1.0, 2.0, 3.0]))
    # docs:end set_data


@pytest.mark.doc_example(target='noder.core.Node.children')
def test_children():
    # docs:start children
    from noder import new_node

    root = new_node("root", "DataArray_t")
    new_node("a", "DataArray_t", parent=root)
    new_node("b", "DataArray_t", parent=root)
    assert [child.name() for child in root.children()] == ["a", "b"]
    # docs:end children


@pytest.mark.doc_example(target='noder.core.Node.has_children')
def test_has_children():
    # docs:start has_children
    from noder import new_node

    root = new_node("root", "DataArray_t")
    assert not root.has_children()
    new_node("child", "DataArray_t", parent=root)
    assert root.has_children()
    # docs:end has_children


@pytest.mark.doc_example(target='noder.core.Node.parent')
def test_parent():
    # docs:start parent
    from noder import new_node

    root = new_node("root", "DataArray_t")
    child = new_node("child", "DataArray_t", parent=root)
    assert child.parent() is root
    # docs:end parent


@pytest.mark.doc_example(target='noder.core.Node.root')
def test_root():
    # docs:start root
    from noder import new_node

    root = new_node("root", "DataArray_t")
    child = new_node("child", "DataArray_t", parent=root)
    leaf = new_node("leaf", "DataArray_t", parent=child)
    assert leaf.root() is root
    # docs:end root


@pytest.mark.doc_example(target='noder.core.Node.level')
def test_level():
    # docs:start level
    from noder import new_node

    root = new_node("root", "DataArray_t")
    child = new_node("child", "DataArray_t", parent=root)
    leaf = new_node("leaf", "DataArray_t", parent=child)
    assert leaf.level() == 2
    # docs:end level


@pytest.mark.doc_example(target='noder.core.Node.position')
def test_position():
    # docs:start position
    from noder import new_node

    root = new_node("root", "DataArray_t")
    a = new_node("a", "DataArray_t", parent=root)
    b = new_node("b", "DataArray_t", parent=root)
    assert a.position() == 0
    assert b.position() == 1
    # docs:end position


@pytest.mark.doc_example(target='noder.core.Node.detach')
def test_detach():
    # docs:start detach
    from noder import new_node

    root = new_node("root", "DataArray_t")
    child = new_node("child", "DataArray_t", parent=root)
    child.detach()
    assert child.parent() is None
    assert root.get_children_names() == []
    # docs:end detach


@pytest.mark.doc_example(target='noder.core.Node.attach_to')
def test_attach_to():
    # docs:start attach_to
    from noder import new_node

    root = new_node("root", "DataArray_t")
    child = new_node("child", "DataArray_t")
    child.attach_to(root)
    assert child.path() == "root/child"
    # docs:end attach_to


@pytest.mark.doc_example(target='noder.core.Node.add_children')
def test_add_children():
    # docs:start add_children
    from noder import new_node

    root = new_node("root", "DataArray_t")
    root.add_children(
        [
            new_node("a", "DataArray_t"),
            new_node("b", "DataArray_t"),
            new_node("c", "DataArray_t"),
        ]
    )
    assert root.get_children_names() == ["a", "b", "c"]
    # docs:end add_children


@pytest.mark.doc_example(target='noder.core.Node.siblings')
def test_siblings():
    # docs:start siblings
    from noder import new_node

    root = new_node("root", "DataArray_t")
    a = new_node("a", "DataArray_t", parent=root)
    b = new_node("b", "DataArray_t", parent=root)
    new_node("c", "DataArray_t", parent=root)
    assert [n.name() for n in b.siblings(include_myself=False)] == ["a", "c"]
    # docs:end siblings


@pytest.mark.doc_example(target='noder.core.Node.has_siblings')
def test_has_siblings():
    # docs:start has_siblings
    from noder import new_node

    root = new_node("root", "DataArray_t")
    a = new_node("a", "DataArray_t", parent=root)
    new_node("b", "DataArray_t", parent=root)
    assert a.has_siblings()
    # docs:end has_siblings


@pytest.mark.doc_example(target='noder.core.Node.get_children_names')
def test_get_children_names():
    # docs:start get_children_names
    from noder import new_node

    root = new_node("root", "DataArray_t")
    new_node("a", "DataArray_t", parent=root)
    new_node("b", "DataArray_t", parent=root)
    assert root.get_children_names() == ["a", "b"]
    # docs:end get_children_names


@pytest.mark.doc_example(target='noder.core.Node.swap')
def test_swap():
    # docs:start swap
    from noder import new_node

    left = new_node("left", "DataArray_t")
    right = new_node("right", "DataArray_t")
    b = new_node("b", "DataArray_t", parent=left)
    c = new_node("c", "DataArray_t", parent=right)
    b.swap(c)
    assert b.path() == "right/b"
    assert c.path() == "left/c"
    # docs:end swap


@pytest.mark.doc_example(target='noder.core.Node.copy')
def test_copy():
    # docs:start copy
    from noder import new_node
    import numpy as np

    root = new_node("root", "DataArray_t", np.array([1.0, 2.0]))
    shallow = root.copy()
    deep = root.copy(deep=True)
    assert np.shares_memory(root.data().get_py_array(), shallow.data().get_py_array())
    assert not np.shares_memory(root.data().get_py_array(), deep.data().get_py_array())
    # docs:end copy


@pytest.mark.doc_example(target='noder.core.Node.get_at_path')
def test_get_at_path():
    # docs:start get_at_path
    from noder import new_node

    root = new_node("root", "DataArray_t")
    child = new_node("child", "DataArray_t", parent=root)
    assert root.get_at_path("root/child") is child
    # docs:end get_at_path


@pytest.mark.doc_example(target='noder.core.Node.path')
def test_path():
    # docs:start path
    from noder import new_node

    root = new_node("root", "DataArray_t")
    child = new_node("child", "DataArray_t", parent=root)
    assert child.path() == "root/child"
    # docs:end path


@pytest.mark.doc_example(target='noder.core.Node.descendants')
def test_descendants():
    # docs:start descendants
    from noder import new_node

    root = new_node("root", "DataArray_t")
    new_node("a", "DataArray_t", parent=root)
    new_node("b", "DataArray_t", parent=root)
    assert [n.name() for n in root.descendants()] == ["root", "a", "b"]
    # docs:end descendants


@pytest.mark.doc_example(target='noder.core.Node.merge')
def test_merge():
    # docs:start merge
    from noder import new_node

    left = new_node("Root", "DataArray_t")
    new_node("A", "DataArray_t", parent=left)
    right = new_node("Root", "DataArray_t")
    new_node("B", "DataArray_t", parent=right)
    left.merge(right)
    assert left.get_children_names() == ["A", "B"]
    # docs:end merge


@pytest.mark.doc_example(target='noder.core.Node.has_link_target')
def test_has_link_target():
    # docs:start has_link_target
    from noder import new_node

    node = new_node("link", "DataArray_t")
    assert not node.has_link_target()
    node.set_link_target(".", "/root/target")
    assert node.has_link_target()
    # docs:end has_link_target


@pytest.mark.doc_example(target='noder.core.Node.link_target_file')
def test_link_target_file():
    # docs:start link_target_file
    from noder import new_node

    node = new_node("link", "DataArray_t")
    node.set_link_target("external.cgns", "/CGNSTree/Base")
    assert node.link_target_file() == "external.cgns"
    # docs:end link_target_file


@pytest.mark.doc_example(target='noder.core.Node.link_target_path')
def test_link_target_path():
    # docs:start link_target_path
    from noder import new_node

    node = new_node("link", "DataArray_t")
    node.set_link_target("external.cgns", "/CGNSTree/Base")
    assert node.link_target_path() == "/CGNSTree/Base"
    # docs:end link_target_path


@pytest.mark.doc_example(target='noder.core.Node.set_link_target')
def test_set_link_target():
    # docs:start set_link_target
    from noder import new_node

    node = new_node("link", "DataArray_t")
    node.set_link_target(".", "/root/target")
    assert node.has_link_target()
    # docs:end set_link_target


@pytest.mark.doc_example(target='noder.core.Node.clear_link_target')
def test_clear_link_target():
    # docs:start clear_link_target
    from noder import new_node

    node = new_node("link", "DataArray_t")
    node.set_link_target(".", "/root/target")
    node.clear_link_target()
    assert not node.has_link_target()
    # docs:end clear_link_target


@pytest.mark.doc_example(target='noder.core.Node.get_links')
def test_get_links():
    # docs:start get_links
    from noder import new_node

    root = new_node("root", "DataArray_t")
    link = new_node("link", "DataArray_t", parent=root)
    link.set_link_target(".", "/root/target")
    assert tuple(root.get_links()[0]) == (".", ".", "/root/link", "/root/target", 5)
    # docs:end get_links


@pytest.mark.doc_example(target='noder.core.Node.set_parameters')
def test_set_parameters():
    # docs:start set_parameters
    from noder import new_node

    root = new_node("root", "DataArray_t")
    root.set_parameters("Parameters", scalar=3.5, nested={"x": 1})
    params = root.get_parameters("Parameters", transform_numpy_scalars=True)
    assert params["scalar"] == 3.5
    assert params["nested"]["x"] == 1
    # docs:end set_parameters


@pytest.mark.doc_example(target='noder.core.Node.get_parameters')
def test_get_parameters():
    # docs:start get_parameters
    from noder import new_node

    root = new_node("root", "DataArray_t")
    root.set_parameters("Parameters", values=[1, 2, 3])
    params = root.get_parameters("Parameters")
    assert params["values"].shape == (3,)
    # docs:end get_parameters


@pytest.mark.doc_example(target='noder.core.Node.reload_node_data')
@pytest.mark.skipif(not ENABLE_HDF5_IO, reason="HDF5 support not enabled in the build.")
def test_reload_node_data():
    # docs:start reload_node_data
    from noder import new_node
    from pathlib import Path
    import tempfile
    import numpy as np

    with tempfile.TemporaryDirectory() as tmpdir:
        filename = str(Path(tmpdir) / "reload_node_data_example.cgns")
        root = new_node("root", "DataArray_t")
        value = new_node("value", "DataArray_t", np.array([3], dtype=np.int32), parent=root)
        root.write(filename)
        value.set_data(np.array([9], dtype=np.int32))
        value.reload_node_data(filename)
        assert int(value.data().get_py_array()[0]) == 3
    # docs:end reload_node_data


@pytest.mark.doc_example(target='noder.core.Node.save_this_node_only')
@pytest.mark.skipif(not ENABLE_HDF5_IO, reason="HDF5 support not enabled in the build.")
def test_save_this_node_only():
    # docs:start save_this_node_only
    from noder import new_node
    from pathlib import Path
    import tempfile
    import numpy as np
    import noder.core.io as gio

    with tempfile.TemporaryDirectory() as tmpdir:
        filename = str(Path(tmpdir) / "save_this_node_only_example.cgns")
        root = new_node("root", "DataArray_t")
        mutable_node = new_node(
            "mutable", "DataArray_t", np.array([1], dtype=np.int32), parent=root
        )
        root.write(filename)
        mutable_node.set_data(np.array([99], dtype=np.int32))
        mutable_node.save_this_node_only(filename)
        read_root = gio.read(filename)
        assert int(read_root.get_at_path("root/mutable").data().get_py_array()[0]) == 99
    # docs:end save_this_node_only


@pytest.mark.doc_example(target='noder.core.Node.print_tree')
def test_print_tree():
    # docs:start print_tree
    from noder import new_node

    root = new_node("root", "DataArray_t")
    root.add_children([new_node("a", "DataArray_t"), new_node("b", "DataArray_t")])
    tree_text = root.print_tree()
    assert "root" in tree_text
    assert "a" in tree_text
    # docs:end print_tree


@pytest.mark.doc_example(target='noder.core.Node.write')
@pytest.mark.skipif(not ENABLE_HDF5_IO, reason="HDF5 support not enabled in the build.")
def test_write():
    # docs:start write
    from pathlib import Path
    from tempfile import TemporaryDirectory

    from noder import new_node
    import noder.core.io as gio

    with TemporaryDirectory() as temporary_directory:
        filename = str(Path(temporary_directory) / "write_example.cgns")
        root = new_node("root", "DataArray_t")
        new_node("child", "DataArray_t", parent=root)
        root.write(filename)
        read_root = gio.read(filename)
        assert read_root.get_at_path("root/child") is not None
    # docs:end write
