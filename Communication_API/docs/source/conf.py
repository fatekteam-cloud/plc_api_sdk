import os
import sys
import shutil

project = 'M-PLC Communication SDK - V1.0.11'

version = '1.0.11'
release = '1.0.11'

extensions = [
    'myst_parser',
    'sphinx.ext.todo',
    'sphinx.ext.autosectionlabel',
]

myst_heading_anchors = 3
myst_enable_extensions = [
    "colon_fence",
    "deflist",
    "html_admonition",
    "html_image",
    "replacements",
    "smartquotes",
]

source_suffix = {
    '.rst': 'restructuredtext',
    '.md': 'markdown',
}

exclude_patterns = [
    '_build',
    'Thumbs.db',
    '.DS_Store',
    'README.md',
]

suppress_warnings = [
    'toc.not_readable',
    'myst.header',
    'autosectionlabel.*',
]

html_theme = 'furo'

# ✅ CRITICAL: Tell Sphinx where static files are
html_static_path = ['_static']

html_css_files = [
    'custom.css',
]

html_js_files = [
    'custom.js',
]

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

html_title = 'M-PLC SDK Documentation - V1.0.11'
html_short_title = 'M-PLC SDK'

html_theme_options = {
    'sidebar_width': '220px',
    'page_width': '100%',
    'body_max_width': '100%',
    'logo_only': False,
    'display_version': False,
    'prev_next_buttons_location': 'both',
    'style_external_links': False,
    'footer_theme_attribution': False,
}

html_show_copyright = False

todo_include_todos = True

rst_epilog = """
.. |version| replace:: 1.0.11
.. |year| replace:: 2026
"""

# ============================================================
# ✅ SETUP HOOK - FORCE COPY CUSTOM FILES TO BUILD
# ============================================================

def copy_custom_files(app, exception):
    """Copy custom.css and custom.js to build/_static if they don't exist"""
    if exception is not None:
        return
    
    # Get paths
    source_static = os.path.join(app.srcdir, '_static')
    build_static = os.path.join(app.outdir, '_static')
    
    # Ensure build/_static exists
    os.makedirs(build_static, exist_ok=True)
    
    # Copy custom.css
    src_css = os.path.join(source_static, 'custom.css')
    dst_css = os.path.join(build_static, 'custom.css')
    if os.path.exists(src_css):
        shutil.copy2(src_css, dst_css)
        print(f"✓ Copied custom.css to {dst_css}")
    else:
        print(f"✗ WARNING: custom.css not found at {src_css}")
    
    # Copy custom.js
    src_js = os.path.join(source_static, 'custom.js')
    dst_js = os.path.join(build_static, 'custom.js')
    if os.path.exists(src_js):
        shutil.copy2(src_js, dst_js)
        print(f"✓ Copied custom.js to {dst_js}")
    else:
        print(f"✗ WARNING: custom.js not found at {src_js}")

def setup(app):
    """Register Sphinx hook"""
    app.connect('build-finished', copy_custom_files)