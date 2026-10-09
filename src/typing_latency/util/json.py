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


def _encode_int_list_in_columns(lst: list[int], width: int) -> str:
    """Encode list of ints as JSON with fixed width for each int."""
    return '[' + ','.join(f'{x:>{width}}' for x in lst) + ']'


def _encode_as_lines(data: Mapping[str, Any]) -> str:
    """Encode as JSON, with one line per value, column align lists of ints."""
    max_key_len = max(len(key) for key in data)
    lines: list[str] = []
    for key, value in data.items():
        if isinstance(value, list) and value and isinstance(value[0], int):
            padded_key = f'"{key}"'.ljust(max_key_len + 2)
            lines.append(
                # Typing: First-element isinstance is enough;
                # Our lists are homogeneous
                f'{padded_key}: {_encode_int_list_in_columns(value, 4)}'  # pyright: ignore[reportUnknownArgumentType]
            )
        else:
            lines.append(f'"{key}": {json.dumps(value)}')
    return textwrap.dedent(f"""\
    {{
        {',\n        '.join(lines)}
    }}""")
