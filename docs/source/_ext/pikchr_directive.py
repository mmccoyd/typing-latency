"""Sphinx extension: render pikchr diagrams to inline SVG at build time.

Provides a ``pikchr`` directive that accepts either a file path (relative to
the Sphinx source directory) or inline pikchr source.  The rendered SVG is
inserted directly into the HTML output.

File reference::

    ```{pikchr} 01_intro/system_arch/system_overview.pikchr
    :alt: System overview diagram
    :align: center
    ```

Inline content::

    ```{pikchr}
    :alt: Simple example
    arrow; box "Hello!"; arrow
    ```

With ``:caption:`` the diagram becomes a numbered figure, as ``{figure}``
does, and ``:name:`` gives it a label for ``{numref}``.

A ``.pikchr`` file can pull in shared chunks with include lines,
resolved relative to the file itself::

    #include colors.pikchr

Pikchr has no include of its own and reads that line as a comment;
this extension splices the chunk in before rendering,
so define-before-use order is the order of the lines.
Includes can nest, and Sphinx rebuilds the page when any chunk changes.

Also usable standalone (no Sphinx required) for quick local preview::

    python3 pikchr_directive.py input.pikchr [output.svg]
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

# Shells out to the pikchr CLI, trims SVG margins, wraps result in HTML.
# Config: pikchr_cmd (default "pikchr") — set in conf.py if not on PATH.

from __future__ import annotations

import re
import subprocess
import tempfile
from html import escape
from itertools import batched
from pathlib import Path
from typing import TYPE_CHECKING, ClassVar

# Types only: standalone CLI mode runs without Sphinx installed
if TYPE_CHECKING:
    from sphinx.application import Sphinx
    from sphinx.util.docutils import SphinxDirective
    from sphinx.util.typing import ExtensionMetadata, OptionSpec

# ---------------------------------------------------------------------------
# Rendering helpers  (no Sphinx dependency — used by both extension and CLI)
# ---------------------------------------------------------------------------


def _trim_margins(svg: str, padding: int = 10) -> str:
    """Shrink the SVG viewBox to fit actual content.

    Pikchr allocates a canvas larger than the drawing needs.  This scans
    coordinate values in paths, text, and polygons, then rewrites the
    viewBox to a tight bounding box plus *padding* units on each side.
    """
    # Extract coordinates from all SVG element types pikchr emits
    path_coords = re.findall(r'[ML]([0-9.]+),([0-9.]+)', svg)
    text_coords = re.findall(r'<text x="([0-9.]+)" y="([0-9.]+)"', svg)
    poly_points = re.findall(r'points="([^"]+)"', svg)

    # Unpack polygon point strings into (x, y) pairs
    poly_coords = [
        (float(x), float(y))
        for pts in poly_points
        for x, y in batched(re.findall(r'[0-9.]+', pts), 2, strict=True)
    ]

    # Merge all x and y values into flat lists
    all_x = [float(c[0]) for c in path_coords + text_coords] + [
        c[0] for c in poly_coords
    ]
    all_y = [float(c[1]) for c in path_coords + text_coords] + [
        c[1] for c in poly_coords
    ]

    if not all_x or not all_y:
        return svg

    # Compute tight bounding box with padding
    min_x = max(0, min(all_x) - padding)
    min_y = max(0, min(all_y) - padding)
    max_x = max(all_x) + padding
    max_y = max(all_y) + padding

    # Rewrite the viewBox attribute in place
    new_vb = f'{min_x:.0f} {min_y:.0f} {max_x - min_x:.0f} {max_y - min_y:.0f}'
    return re.sub(r'viewBox="[^"]+"', f'viewBox="{new_vb}"', svg)


# An include line: ``#include other.pikchr``, path relative to the including
# file.
# Plain pikchr reads it as a comment, so a chunk still parses alone;
# only the expansion below makes the diagram whole.
_INCLUDE_RE = re.compile(r'^\s*#\s*include\s+(\S+)\s*$')


def _expand_includes(
    path: Path, seen: tuple[Path, ...] = ()
) -> tuple[str, list[Path]]:
    """Return *path*'s pikchr text with its ``#include`` lines expanded.

    Includes nest, so a shared chunk can pull in a smaller one.  The
    second value lists every file read, for Sphinx's rebuild tracking.
    """
    path = path.resolve()
    if path in seen:
        chain = ' -> '.join(str(p) for p in (*seen, path))
        msg = f'pikchr include cycle: {chain}'
        raise RuntimeError(msg)
    lines: list[str] = []
    deps: list[Path] = [path]
    for line in path.read_text().splitlines():
        match = _INCLUDE_RE.match(line)
        if match is None:
            lines.append(line)
            continue
        # Splice the chunk in place, keeping pikchr's define-before-use order
        child = path.parent / match.group(1)
        text, child_deps = _expand_includes(child, (*seen, path))
        lines.append(text.rstrip('\n'))
        deps.extend(child_deps)
    return '\n'.join(lines) + '\n', deps


def _run_pikchr(path: Path, pikchr_cmd: str, source: str) -> str:
    """Run the pikchr CLI on a file and return trimmed SVG.

    *source* names the diagram in errors, since *path* may be a temp file.
    Pikchr reports syntax errors on stdout, so both streams are shown.
    """
    result = subprocess.run(  # noqa: S603  command from conf.py, list args
        [pikchr_cmd, '--svg-only', str(path)],
        capture_output=True,
        text=True,
        check=False,
    )
    if result.returncode != 0:
        msg = f'pikchr failed on {source}:\n{result.stderr}{result.stdout}'
        raise RuntimeError(msg)
    return _trim_margins(result.stdout)


def _render_pikchr_string(
    source: str, pikchr_cmd: str, name: str = 'inline pikchr'
) -> str:
    """Render pikchr source text to trimmed SVG via a temp file.

    The pikchr CLI reads from a file, not stdin, so the text goes to a
    temp file first.  Includes must already be expanded.
    """
    with tempfile.NamedTemporaryFile(
        mode='w', suffix='.pikchr', delete_on_close=False
    ) as tmp:
        tmp.write(source)
        tmp.close()
        return _run_pikchr(Path(tmp.name), pikchr_cmd, name)


def _render_pikchr_file(path: Path, pikchr_cmd: str) -> str:
    """Render a .pikchr file, includes expanded, to trimmed SVG."""
    text, _deps = _expand_includes(path)
    return _render_pikchr_string(text, pikchr_cmd, name=str(path))


# CSS for the align option; left is the browser default and needs none
_ALIGN_STYLE = {'center': 'text-align: center', 'right': 'text-align: right'}


def _wrap_svg(svg: str, extra_classes: list[str], alt: str, align: str) -> str:
    """Wrap SVG in a ``<div>`` with class, alignment, and a11y attributes."""
    classes = ' '.join(['pikchr-diagram', *extra_classes])
    attr_parts = [f'class="{classes}"']
    if style := _ALIGN_STYLE.get(align):
        attr_parts.append(f'style="{style}"')
    if alt:
        # Accessibility: role="img" + aria-label for screen readers
        attr_parts.append('role="img"')
        # Escaped, so a quote in the alt can't end the attribute
        attr_parts.append(f'aria-label="{escape(alt, quote=True)}"')
    return f'<div {" ".join(attr_parts)}>\n{svg}\n</div>'


# ---------------------------------------------------------------------------
# Sphinx directive and extension setup  (imports Sphinx only here)
# ---------------------------------------------------------------------------


def _define_directive() -> type[SphinxDirective]:
    """Define the PikchrDirective class, importing Sphinx lazily.

    Returns the class.  Called once, from ``setup``, so standalone CLI
    mode never imports Sphinx.
    """
    from docutils import nodes
    from docutils.parsers.rst import directives
    from sphinx.util.docutils import SphinxDirective

    class PikchrDirective(SphinxDirective):
        """Render pikchr source as an inline SVG.

        Accepts an optional positional argument (path to a ``.pikchr`` file,
        relative to the Sphinx source directory).  If no path is given, the
        directive body is used as pikchr source.
        """

        # File-arg mode: {pikchr} path/to/file.pikchr
        # Inline mode:   {pikchr} followed by body content

        optional_arguments = 1
        final_argument_whitespace = False
        has_content = True

        # Supported directive options (all optional)
        option_spec: ClassVar[OptionSpec] = {
            'alt': directives.unchanged,
            'class': directives.class_option,
            'align': lambda arg: directives.choice(
                arg, ('left', 'center', 'right')
            ),
            # A caption makes the diagram a numbered figure, like {figure},
            # and name lets {numref} point at it
            'caption': directives.unchanged,
            'name': directives.unchanged,
        }

        def _render_svg(self) -> str:
            """Render the file argument, or else the body, to trimmed SVG."""
            pikchr_cmd: str = self.config.pikchr_cmd
            if self.arguments:
                pikchr_path = Path(self.env.srcdir) / self.arguments[0]
                if not pikchr_path.is_file():
                    msg = f'pikchr file not found: {pikchr_path}'
                    raise self.error(msg)
                # Expand includes here so every chunk becomes a rebuild
                # dependency of this page, not just the top-level file
                text, deps = _expand_includes(pikchr_path)
                for dep in deps:
                    self.env.note_dependency(str(dep))
                return _render_pikchr_string(
                    text, pikchr_cmd, name=str(pikchr_path)
                )
            if self.content:
                # Inline mode: join directive body lines as pikchr source
                return _render_pikchr_string(
                    '\n'.join(self.content), pikchr_cmd
                )
            msg = 'pikchr directive needs a file path or inline content'
            raise self.error(msg)

        def run(self) -> list[nodes.Node]:
            align = self.options.get('align', '')
            html = _wrap_svg(
                self._render_svg(),
                self.options.get('class', []),
                self.options.get('alt', ''),
                align,
            )
            # Raw HTML node — only works with the HTML builder
            raw = nodes.raw('', html, format='html')
            caption_text = self.options.get('caption')
            if caption_text is None:
                return [raw]

            # With a caption, wrap as a figure so numfig numbers it and
            # the caption's inline markup is parsed as in {figure}
            figure = nodes.figure('', raw)
            if align:
                figure['align'] = align
            inline, messages = self.state.inline_text(caption_text, self.lineno)
            caption = nodes.caption(caption_text, '', *inline)
            caption.source, caption.line = (
                self.state_machine.get_source_and_line(self.lineno)
            )
            figure += caption
            self.add_name(figure)
            return [figure, *messages]

    return PikchrDirective


def setup(app: Sphinx) -> ExtensionMetadata:
    """Sphinx extension entry point."""
    # Register conf.py config value: pikchr_cmd (path to pikchr binary)
    app.add_config_value('pikchr_cmd', 'pikchr', 'env')
    # Register the {pikchr} directive for use in RST / MyST sources
    app.add_directive('pikchr', _define_directive())
    return {'version': '0.1', 'parallel_read_safe': True}


# ---------------------------------------------------------------------------
# Standalone CLI — render without Sphinx
# ---------------------------------------------------------------------------
# Usage: python3 pikchr_directive.py input.pikchr [output.svg]
# Writes to stdout if no output path is given.

if __name__ == '__main__':
    import sys

    if len(sys.argv) < 2:
        print(  # noqa: T201  standalone CLI output
            'Usage: python3 pikchr_directive.py input.pikchr [output.svg]',
            file=sys.stderr,
        )
        sys.exit(1)

    in_path = Path(sys.argv[1])
    svg = _render_pikchr_file(in_path, 'pikchr')

    if len(sys.argv) >= 3:
        Path(sys.argv[2]).write_text(svg)
        print(f'Rendered: {sys.argv[2]}', file=sys.stderr)  # noqa: T201
    else:
        print(svg)  # noqa: T201
