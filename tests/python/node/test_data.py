from noder.core import Array, Node


def test_data_is_scalar():
    node = Node("value")
    node.set_data(12)
    assert node.data().isScalar()


def test_data_extract_string():
    payload = Array("abc")
    node = Node("node")
    node.set_data(payload)
    assert node.data().extractString() == "abc"


def test_data_snake_case_aliases():
    payload = Array("abc")
    node = Node("node")
    node.set_data(payload)
    data = node.data()

    assert data.has_string() == data.hasString()
    assert data.is_none() == data.isNone()
    assert data.is_scalar() == data.isScalar()
    assert data.extract_string() == data.extractString()
    assert data.get_py_array().tolist() == data.getPyArray().tolist()
