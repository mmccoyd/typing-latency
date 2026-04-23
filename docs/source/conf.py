# Configuration file for the Sphinx documentation builder.
#
# For the full list of built-in configuration values, see the documentation:
# https://www.sphinx-doc.org/en/master/usage/configuration.html

# spellchecker:ignore typehints, sphinxcontrib

import sys
from pathlib import Path

# Local extensions live in docs/source/_ext/
sys.path.insert(0, str(Path(__file__).parent / "_ext"))

# -- Project information -----------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#project-information

project = 'Typing Latency Tester'
copyright = '2025, Michael McCoyd'
author = 'Michael McCoyd'
release = '0.1.0'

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
exclude_patterns = [
    '01_intro/system_arch/*.md'
]



# -- Options for HTML output -------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#options-for-html-output

html_theme = 'pydata_sphinx_theme'
html_static_path = ['_static']
html_title= 'Typing Latency Tester'
# html_short_title= 'Typing Latency Tester'

# Custom theme support, for text box
html_static_path = ['_static']
html_css_files = ['custom_styles.css']

html_theme_options = {
    'github_url': 'https://github.com/mmccoyd/typing-latency',
}
