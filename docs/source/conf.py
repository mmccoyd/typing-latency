"""Sphinx configuration for the documentation site.

For the full list of built-in configuration values, see
https://www.sphinx-doc.org/en/master/usage/configuration.html
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

# spellchecker:ignore typehints, sphinxcontrib

import sys
from pathlib import Path

# Local extensions live in docs/source/_ext/
sys.path.insert(0, str(Path(__file__).parent / '_ext'))

# -- Project information -----------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#project-information

project = 'Typing Latency Tester'
copyright = '2025, Michael McCoyd'  # noqa: A001  Sphinx reads this name
author = 'Michael McCoyd'
release = '0.1.0-beta.1'

# -- General configuration ---------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#general-configuration

extensions = [
    'sphinx.ext.apidoc',
    'sphinx.ext.autodoc',
    'sphinx.ext.napoleon',  # load before typehints
    'sphinx_autodoc_typehints',  # load after autodoc
    'sphinx.ext.viewcode',
    'myst_parser',
    'sphinx_design',
    'sphinxcontrib.typer',
    'pikchr_directive',
]
myst_enable_extensions = ['colon_fence']

templates_path = ['_templates']
# `_name.md` files are include fragments, pulled in by `{include}`.
# Excluding them keeps Sphinx from also building each as an orphan page.
exclude_patterns = [
    '01_intro/system_arch/*.md',
    '01_intro/refresh/*.md',
    '01_intro/refresh/include/*.md',
    '06_examples/pwm/*.md',
    '**/_*.md',
]

# Number figures that have captions, so they can be referenced as "Fig. 1".
numfig = True

# Default is {'figure': 'Fig. %s', ...}; the colon separates number from caption.
numfig_format = {'figure': 'Fig. %s:'}


# -- Options for HTML output -------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#options-for-html-output

html_theme = 'pydata_sphinx_theme'
html_static_path = ['_static']
html_title = 'Typing Latency Tester'

# The home page's browser title, used by `_templates/layout.html`.
# Without it the home page reads "<project> — <project>",
# as its heading and `html_title` are both the project name.
html_context = {
    'home_title': "Typing Latency Tester — measure your system's typing latency",
}

# Custom theme support, for text box
html_css_files = ['custom_styles.css']

html_theme_options = {
    'github_url': 'https://github.com/mmccoyd/typing-latency',
}
