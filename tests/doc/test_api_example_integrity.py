"""Checks that API examples are documented and runnable on their own."""

import fnmatch
import importlib.util
import re
import textwrap
from collections import defaultdict
from pathlib import Path

import pytest

import noder.core as core
import noder.core.io as io
import noder._cgns as cgns
import noder.array.array as python_array

pytestmark = pytest.mark.doc

PROJECT_ROOT = Path(__file__).resolve().parents[2]
_DOC_EXAMPLES_SPEC = importlib.util.spec_from_file_location(
    "noder_doc_examples", PROJECT_ROOT / "docs" / "doc_examples.py"
)
assert _DOC_EXAMPLES_SPEC is not None
assert _DOC_EXAMPLES_SPEC.loader is not None
_DOC_EXAMPLES_MODULE = importlib.util.module_from_spec(_DOC_EXAMPLES_SPEC)
_DOC_EXAMPLES_SPEC.loader.exec_module(_DOC_EXAMPLES_MODULE)

_START_MARKER = re.compile(r"^\s*#\s*docs:start\s+([\w-]+)\s*$", re.MULTILINE)
_END_MARKER = re.compile(r"^\s*#\s*docs:end\s+([\w-]+)\s*$", re.MULTILINE)


def _examples_by_marker():
    examples = _DOC_EXAMPLES_MODULE._collect_examples()
    entries = defaultdict(set)
    for target, target_entries in examples.items():
        for entry in target_entries:
            entries[entry].add(target)
    return entries


def _method_names(cls, *, special=(), only=None):
    selected = set(only) if only is not None else None
    for name, method in cls.__dict__.items():
        if selected is not None and name not in selected:
            continue
        if name.startswith("_") and name not in special:
            continue
        if callable(method) and getattr(method, "__doc__", None):
            yield name


def test_every_documented_api_method_has_an_example():
    documented_classes = [
        (core.Node, {"__init__", "__add__", "__truediv__"}, None),
        (core.Navigation, set(), None),
        (core._NodeGroup, set(), {"nodes"}),
        (core.Array, {"__init__", "__getitem__", "__setitem__"}, None),
        (core.Data, set(), None),
        (python_array.Array, set(), None),
        (cgns.Base, set(), None),
        (cgns.Tree, set(), None),
        (cgns.Zone, set(), None),
    ]
    lazy_reader = getattr(io, "LazyHdf5Reader", None)
    if lazy_reader is not None:
        documented_classes.append((lazy_reader, set(), None))

    example_targets = _DOC_EXAMPLES_MODULE._collect_examples()
    target_patterns = tuple(example_targets)
    missing = []
    for cls, special, only in documented_classes:
        for method in _method_names(cls, special=special, only=only):
            target = f"{cls.__module__}.{cls.__name__}.{method}"
            if not any(fnmatch.fnmatchcase(target, pattern) for pattern in target_patterns):
                missing.append(target)

    assert not missing, "API methods without examples:\n" + "\n".join(missing)


def _snippet(filename, marker):
    source = filename.read_text(encoding="utf-8")
    start = next(
        match for match in _START_MARKER.finditer(source) if match.group(1) == marker
    )
    end = next(
        match
        for match in _END_MARKER.finditer(source)
        if match.group(1) == marker and match.start() > start.start()
    )
    return textwrap.dedent(source[start.end() : end.start()]).strip()


def test_api_examples_run_without_test_module_globals():
    hdf5_available = hasattr(io, "write_numpy")
    hdf5_targets = {
        "noder.core.Node.reload_node_data",
        "noder.core.Node.save_this_node_only",
        "noder.core.Node.write",
        "noder.core.io.read",
        "noder.core.io.read_numpy",
        "noder.core.io.write_numpy",
        "noder.read_from_path",
    }

    for (filename, marker), targets in sorted(_examples_by_marker().items()):
        requires_hdf5 = any(
            target in hdf5_targets or target.startswith("noder.core.io.LazyHdf5Reader.")
            for target in targets
        )
        if requires_hdf5 and not hdf5_available:
            continue

        code = _snippet(filename, marker)
        try:
            exec(compile(code, f"{filename}:{marker}", "exec"), {"__name__": "__main__"})
        except Exception as error:
            pytest.fail(f"{filename}:{marker} is not self-contained: {error}")
