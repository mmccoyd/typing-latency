"""Sphinx configuration for the fake computer's developer docs.

A standalone doc set, built and read locally rather than published.
Build from the repo root:

    uv run sphinx-build tlt_fake_computer/docs tlt_fake_computer/docs/build
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

# spellchecker:ignore pydata

import sys
from pathlib import Path

# The pikchr directive lives with the user docs.
# Share it rather than carry a copy: both doc sets build from the same checkout.
_repo_root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(_repo_root / 'docs' / 'source' / '_ext'))

# -- Project information -----------------------------------------------------

project = 'TLT fake computer'
copyright = '2026, Michael McCoyd'
author = 'Michael McCoyd'

# -- General configuration ---------------------------------------------------

extensions = [
    'myst_parser',
    'pikchr_directive',
]
# attrs_inline gives `[text]{.hid}` spans, colored in the CSS file.
myst_enable_extensions = ['colon_fence', 'attrs_inline']

# The build output and the folder README_DOCS live inside the source tree;
# keep them out of the page scan.
exclude_patterns = ['build', 'README_DOCS.md']

# -- Options for HTML output -------------------------------------------------

html_theme = 'pydata_sphinx_theme'
html_title = 'TLT fake computer'

# Change bar on the operation page's altered steps; see the CSS file's header.
html_static_path = ['_static']
html_css_files = ['custom_styles.css']
