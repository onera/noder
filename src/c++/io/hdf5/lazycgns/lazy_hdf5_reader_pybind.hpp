#ifndef IO_HDF5_LAZYCGNS_LAZY_HDF5_READER_PYBIND_HPP
#define IO_HDF5_LAZYCGNS_LAZY_HDF5_READER_PYBIND_HPP

#ifdef ENABLE_HDF5_IO

#include "io/hdf5/lazycgns/lazy_hdf5_reader.hpp"

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

namespace py = pybind11;

inline void bindLazyHdf5Reader(py::module_& module) {
    py::class_<io::hdf5::cgns::LazyHdf5Reader,
               std::shared_ptr<io::hdf5::cgns::LazyHdf5Reader>>(
        module,
        "LazyHdf5Reader",
        R"doc(
Lazy metadata-first reader for CGNS/HDF5 files.

The returned root is a regular Node. Direct children and payloads are loaded
on demand, so ``loaded_children()`` can be used for paged terminal views.
Metadata queries such as ``child_count()`` and ``has_data()`` do not read
payload values. Accessing ``Node.data()`` or ``Node.numpy()`` loads the
payload. Closing the reader keeps already loaded content available but stops
future reads from the file.
When ``safe_mode`` is true, malformed HDF5/CGNS nodes are replaced by
``Corrupted_t`` marker nodes and reported through ``has_warnings()``.
When ``strict_types`` is true, payloads use CGNS-compatible integer widths.
)doc")
        .def(
            py::init<const std::string&, char, bool, bool>(),
            py::arg("filename"),
            py::arg("order") = 'F',
            py::arg("safe_mode") = false,
            py::arg("strict_types") = true,
            R"doc(
Open a CGNS/HDF5 file for metadata-first, lazy access.

Parameters
----------
filename : str
    Path to the HDF5/CGNS file.
order : {``'C'``, ``'F'``}, default ``'F'``
    Memory order used when materializing numeric payloads.
safe_mode : bool, default ``False``
    Replace malformed nodes with ``Corrupted_t`` markers and record warnings
    instead of stopping at the first malformed node.
strict_types : bool, default ``True``
    Use CGNS-compatible fixed-width integer types when loading payloads.

Raises
------
RuntimeError
    If the file cannot be opened.
ValueError
    If ``order`` is not ``'C'`` or ``'F'``.
)doc")
        .def(
            "root",
            &io::hdf5::cgns::LazyHdf5Reader::root,
            "Return the lazy Node representing the HDF5 file root.")
        .def(
            "node_at_path",
            &io::hdf5::cgns::LazyHdf5Reader::nodeAtPath,
            py::arg("path"),
            R"doc(
Read only the nodes along a file path and return the selected lazy Node.

Path components are separated by ``/`` and are relative to the HDF5 root.
The root node's name may optionally be the first component. The selected node
is detached from the temporary ancestor chain and remains lazily backed.

Parameters
----------
path : str
    Slash-separated path to a group in the file.

Returns
-------
noder.core.Node or None
    The selected Node, or ``None`` if the path does not identify a group.
)doc")
        .def(
            "cgns_type_attribute",
            &io::hdf5::cgns::LazyHdf5Reader::cgnsTypeAttribute,
            py::arg("node"),
            R"doc(
Return the raw CGNS ``type`` attribute for a lazy Node from this reader.

Parameters
----------
node : noder.core.Node
    Node returned by this reader.

Returns
-------
str
    Stored HDF5 CGNS type token, such as ``"I4"``.
)doc")
        .def(
            "find_nodes_by_cgns_type",
            &io::hdf5::cgns::LazyHdf5Reader::findNodesByCgnsType,
            py::arg("cgns_type"),
            R"doc(
Find every file Node whose CGNS ``type`` attribute matches a token.

The search compares normalized tokens and loads child metadata as it traverses;
it does not load payload values.

Parameters
----------
cgns_type : str
    CGNS HDF5 type token to match, such as ``"I4"`` or ``"C1"``.

Returns
-------
list[noder.core.Node]
    Matching lazy Nodes in file traversal order.
)doc")
        .def(
            "filename",
            &io::hdf5::cgns::LazyHdf5Reader::filename,
            "Return the path of the file opened by this reader.")
        .def(
            "order",
            &io::hdf5::cgns::LazyHdf5Reader::order,
            "Return the normalized payload memory order, either ``'C'`` or ``'F'``.")
        .def("close", &io::hdf5::cgns::LazyHdf5Reader::close,
             "Close the HDF5 file. Cached Nodes remain usable, but future lazy reads fail.")
        .def(
            "is_open",
            &io::hdf5::cgns::LazyHdf5Reader::isOpen,
            "Return whether the reader's HDF5 file handle is open.")
        .def(
            "has_warnings",
            &io::hdf5::cgns::LazyHdf5Reader::hasWarnings,
            "Return whether safe-mode parsing has recorded malformed file content.")
        .def(
            "safe_mode",
            &io::hdf5::cgns::LazyHdf5Reader::safeMode,
            "Return whether malformed nodes are handled with warning markers.")
        .def(
            "strict_types",
            &io::hdf5::cgns::LazyHdf5Reader::strictTypes,
            "Return whether loaded payloads use CGNS-compatible fixed-width integer types.")
        .def(
            "ensure_children_loaded",
            &io::hdf5::cgns::LazyHdf5Reader::ensureChildrenLoaded,
            py::arg("node"),
            py::arg("minimum_children") = 0,
            R"doc(
Load a direct-child page for a lazy Node.

Parameters
----------
node : noder.core.Node
    Lazy Node whose direct children to load.
minimum_children : int, default ``0``
    Minimum number of direct children to materialize. Zero loads all remaining
    direct children; a positive value loads until at least that many are loaded.
)doc")
        .def(
            "ensure_data_loaded",
            &io::hdf5::cgns::LazyHdf5Reader::ensureDataLoaded,
            py::arg("node"),
            R"doc(
Load the payload for a lazy Node into memory.

Parameters
----------
node : noder.core.Node
    Lazy Node whose data to load. Nodes without a payload remain data-less.
)doc");
}

#endif // ENABLE_HDF5_IO

#endif // IO_HDF5_LAZYCGNS_LAZY_HDF5_READER_PYBIND_HPP
