Input and output
================

The :mod:`noder.core.io` bindings provide eager and lazy CGNS/HDF5 and YAML
readers, plus HDF5 NumPy dataset helpers.

Eager and lazy reads
--------------------

``read()`` loads a complete file into memory. For CGNS/HDF5 files,
``LazyHdf5Reader`` and :func:`noder.read_from_path` provide metadata-first
access. YAML reads remain eager.

Lazy loading tracks child structure and payload values separately:

* ``loaded_children()`` returns the child nodes already materialized and does
  not load more. ``children_load_state()`` reports ``"unloaded"``,
  ``"partial"`` or ``"complete"``.
* ``child_count()``, ``has_data()``, ``data_is_scalar()``, ``data_is_string()``,
  and ``data_is_loaded()`` query metadata. They do not materialize child nodes
  or read payload values. HDF5 metadata may still be read to answer these
  queries.
* ``children()`` loads all direct children. Use
  ``ensure_children_loaded(minimum_children)`` to materialize them in batches.
  ``node_at_path()`` resolves only the nodes along the requested path.
  Navigation searches load child metadata as they traverse; predicates that
  inspect payload contents may also load payload values.
* ``data()``, ``numpy()``, ``interpret_data()``, ``no_data()``, and
  ``ensure_data_loaded()`` load a payload when it is still lazy. A loaded
  payload stays in memory until ``unload_data()`` releases it. While the reader
  is open, a later payload access can load it again.

``close()`` closes the reader's HDF5 file handle. Already materialized child
metadata and payloads remain usable, but operations that need further reads
from the file raise ``RuntimeError``. Close the reader after the lazy nodes no
longer need more file data. ``clear_expansion()`` detaches the lazy backend
from that node; use it only after that node no longer needs lazy reads.

.. automodule:: noder.core.io

.. autofunction:: noder.read_from_path

.. autofunction:: noder.core.io.read

.. autofunction:: noder.core.io.read_numpy

.. autofunction:: noder.core.io.write_numpy

.. autoclass:: noder.core.io.LazyHdf5Reader
   :members:
   :show-inheritance:
