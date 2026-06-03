# Simple Sphinx configuration

project = 'M-PLC Communication SDK'
copyright = '2026, Fatek Automation'
author = 'Fatek Automation'
version = '1.0.3'
release = '1.0.3'

extensions = [
    'myst_parser',
    'sphinx.ext.todo',
]

source_suffix = {
    '.rst': 'restructuredtext',
    '.md': 'markdown',
}

html_theme = 'sphinx_rtd_theme'
html_title = 'M-PLC SDK Documentation'

# Where your MD files are
exclude_patterns = ['_build', 'Thumbs.db', '.DS_Store']

# Suppress warnings
suppress_warnings = ['toc.not_readable', 'myst.header']