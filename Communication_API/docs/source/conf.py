# M-PLC Communication SDK - Sphinx Configuration
# https://www.sphinx-doc.org/en/master/usage/configuration.html

import os
import sys
<<<<<<< HEAD

# -- Project information -----------------------------------------------------
project = 'M-PLC Communication SDK - V1.0.4'
copyright = '2026, Fatek Automation Corp.'
author = 'Fatek Automation Corp.'

=======

# -- Project information -----------------------------------------------------
project = 'M-PLC Communication SDK'
copyright = '2026, Fatek Automation Corp.'
author = 'Fatek Automation Corp.'

>>>>>>> 135de9e84a2b48d07a30217b66ab5a5b8d715a5a
# The full version, including alpha/beta/rc tags
version = '1.0.4'
release = '1.0.4'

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
html_theme_options = {
    'sidebar_width': '200px',
    'page_width': '100%',
}
html_title = 'M-PLC SDK Documentation - V1.0.4'
html_short_title = 'M-PLC SDK'

# Auto-section label configuration
autosectionlabel_prefix_document = True

# Theme options
html_theme_options = {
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
# These can be used in templates
rst_epilog = """
.. |version| replace:: 1.0.4
.. |year| replace:: 2026
"""