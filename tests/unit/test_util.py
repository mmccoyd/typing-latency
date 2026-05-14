"""Unit tests for `typing_latency.util.util`."""

import pathlib

from typing_latency.util import copy_to_unique_path


def test_copies_to_dest_when_free(tmp_path: pathlib.Path) -> None:
    """No existing dest — copies straight to the requested path."""
    src = tmp_path / 'src.png'
    src.write_bytes(b'A')
    dest = tmp_path / 'out.png'

    written = copy_to_unique_path(str(src), str(dest))

    assert written == dest
    assert dest.read_bytes() == b'A'


def test_first_collision_uses_suffix_1(tmp_path: pathlib.Path) -> None:
    """Dest exists — copies to `<stem>_1<ext>`."""
    src = tmp_path / 'src.png'
    src.write_bytes(b'B')
    dest = tmp_path / 'out.png'
    dest.write_bytes(b'existing')

    written = copy_to_unique_path(str(src), str(dest))

    assert written == tmp_path / 'out_1.png'
    assert written.read_bytes() == b'B'
    # Original dest must not be clobbered.
    assert dest.read_bytes() == b'existing'


def test_walks_past_taken_slots(tmp_path: pathlib.Path) -> None:
    """Dest plus `_1` and `_2` exist — copies to `_3`."""
    src = tmp_path / 'src.png'
    src.write_bytes(b'C')
    (tmp_path / 'out.png').write_bytes(b'orig')
    (tmp_path / 'out_1.png').write_bytes(b'one')
    (tmp_path / 'out_2.png').write_bytes(b'two')

    written = copy_to_unique_path(str(src), str(tmp_path / 'out.png'))

    assert written == tmp_path / 'out_3.png'
    assert written.read_bytes() == b'C'
    # No earlier slot got clobbered.
    assert (tmp_path / 'out.png').read_bytes() == b'orig'
    assert (tmp_path / 'out_1.png').read_bytes() == b'one'
    assert (tmp_path / 'out_2.png').read_bytes() == b'two'


def test_repeated_calls_stack_distinct_files(tmp_path: pathlib.Path) -> None:
    """Three calls in a row produce three distinct files."""
    src = tmp_path / 'src.png'
    src.write_bytes(b'D')
    dest = tmp_path / 'out.png'

    first = copy_to_unique_path(str(src), str(dest))
    second = copy_to_unique_path(str(src), str(dest))
    third = copy_to_unique_path(str(src), str(dest))

    assert first == dest
    assert second == tmp_path / 'out_1.png'
    assert third == tmp_path / 'out_2.png'
