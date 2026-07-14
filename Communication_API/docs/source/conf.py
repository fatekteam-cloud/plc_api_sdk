# M-PLC Communication SDK - Sphinx Configuration
# https://www.sphinx-doc.org/en/master/usage/configuration.html

import os
import sys

# -- Project information -----------------------------------------------------
project = 'M-PLC Communication SDK - V1.0.7'
copyright = '2026, Fatek Automation Corp.'
author = 'Fatek Automation Corp.'

# The full version, including alpha/beta/rc tags
version = '1.0.7'
release = '1.0.7'

# -- General configuration ---------------------------------------------------
extensions = [
    'myst_parser',
    'sphinx.ext.todo',
    'sphinx.ext.autosectionlabel',
]

# Myst parser configuration
myst_heading_anchors = 3
myst_enable_extensions = [
    "colon_fence",
    "deflist",
    "html_admonition",
    "html_image",
    "replacements",
    "smartquotes",
]

# Source file suffixes
source_suffix = {
    '.rst': 'restructuredtext',
    '.md': 'markdown',
}

# Exclude patterns
exclude_patterns = [
    '_build',
    'Thumbs.db',
    '.DS_Store',
    'README.md',
]

# Suppress warnings
suppress_warnings = [
    'toc.not_readable',
    'myst.header',
    'autosectionlabel.*',
]

# -- Options for HTML output -------------------------------------------------
html_theme = 'furo'

# Custom CSS
html_css_files = [
    'custom.css',
]

# Use a custom template for the index page
html_sidebars = {
    '**': [
        'sidebar/brand.html',
        'sidebar/search.html',
        'sidebar/scroll-start.html',
        'sidebar/navigation.html',
        'sidebar/scroll-end.html',
        'sidebar/variant-selector.html',
    ],
    'index': [],
}

html_copy_source = False
html_show_sourcelink = False

html_title = 'M-PLC SDK Documentation - V1.0.7'
html_short_title = 'M-PLC SDK'

# Theme options
html_theme_options = {
    'sidebar_width': '220px',
    'page_width': '100%',
    'body_max_width': '100%',
    'logo_only': False,
    'display_version': True,
    'prev_next_buttons_location': 'both',
    'style_external_links': False,
    'vcs_pageview_mode': '',
    'style_nav_header_background': '#2980B9',
    'flyout_display': 'attached',
    'version_selector': True,
    'language_selector': True,
}

# -- Options for todo extension ----------------------------------------------
todo_include_todos = True

# -- Custom variables --------------------------------------------------------
rst_epilog = """
.. |version| replace:: 1.0.7
.. |year| replace:: 2026
"""