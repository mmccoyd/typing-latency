"""JSON encoding utilities."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import io
import json
import logging
import textwrap
from collections.abc import Mapping
from typing import Any, cast

JSONType = dict[str, Any] | list[Any] | str | int | float | bool

logger = logging.getLogger(__name__)


def write_doc_to_log(
    log: io.TextIOWrapper | None,
    doc: Mapping[str, Any],
) -> None:
    """Write document map to log file as JSON, ending in a newline."""
    if log is not None:
        try:
            serial_out = json.dumps(doc, cls=CustomEncoder, indent=4)
            # Newline ends each doc, so the log file ends with one too
            log.write(serial_out + '\n')
        except TypeError:
            logger.exception('Error generating JSON for log file: ')
        except OSError:
            logger.exception('Error writing to log file: ')


class CustomEncoder(json.JSONEncoder):
    """Encode most values on one line. Column align most lists of ints."""

    def encode(self, o: Any) -> str:  # noqa: ANN401
        """Override formatting for our sensor data documents.

        Signature matches `json.JSONEncoder.encode`, which receives the
        top-level object being serialized — any JSON-shaped value. The
        isinstance check below gates the project's per-doc dispatch.
        """
        # Custom format applies to flat docs with int-list values
        # (start, ab, end, post_end). pre_start has nested objects
        # (host_static, user_input, host_dynamic) and falls through to
        # the default encoder, which pretty-prints them with indent=4.
        if isinstance(o, dict):
            doc = cast('dict[str, JSONType]', o)
            if doc.get('type') in ['start', 'ab', 'end', 'post_end']:
                return _encode_as_lines(doc)
        return super().encode(o)


def _is_int_list(value: object) -> bool:
    """Return whether value is a list of ints, some maybe None, with an int."""
    if not isinstance(value, list) or not value:
        return False
    # bool is an int subclass, but no column-aligned list holds one
    entries = cast('list[object]', value)
    ints = [
        x for x in entries if isinstance(x, int) and not isinstance(x, bool)
    ]
    return bool(ints) and len(ints) + entries.count(None) == len(entries)


def _encode_int_list_in_columns(lst: list[int | None], width: int) -> str:
    """Encode list of ints as JSON with fixed width for each, None as null."""
    # A null is 4 chars, so it fits a width of 4, matching the int outputs
    return (
        '['
        + ','.join(f'{"null" if x is None else x:>{width}}' for x in lst)
        + ']'
    )


def _encode_as_lines(data: Mapping[str, Any]) -> str:
    """Encode as JSON, with one line per value, column align lists of ints."""
    max_key_len = max(len(key) for key in data)
    lines: list[str] = []
    for key, value in data.items():
        # Ints with nulls among them too, as a failed transition's entry is
        if _is_int_list(value):
            padded_key = f'"{key}"'.ljust(max_key_len + 2)
            lines.append(
                f'{padded_key}: {_encode_int_list_in_columns(value, 4)}'
            )
        else:
            lines.append(f'"{key}": {json.dumps(value)}')
    return textwrap.dedent(f"""\
    {{
        {',\n        '.join(lines)}
    }}""")
