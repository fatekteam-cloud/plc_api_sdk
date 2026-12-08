#!/usr/bin/env python3
"""
Build the static HTML SDK manuals from Markdown.

Why this exists
---------------
The SDK ships a user manual inside each installer, and the manual has to be
readable by double-clicking an .html file on a machine with no web server and
no network access. That rules out most documentation frameworks.

So: plain Markdown in, plain static HTML out, one small dependency
(`markdown`, pip installable) and no JavaScript required. Editing the manual
means editing a .md file and re-running this script.

Layout
------
    docs/manual/<flavour>/NN_name.md   ->  docs/build/manual/<flavour>/NN_name.html
    docs/manual/assets/style.css       ->  copied next to the HTML

`<flavour>` is `bin` or `ascii`. Every directory is built independently, so the
two protocols never share pages: each installer only ever carries its own.

Usage
-----
    python docs/manual/build_docs.py                # build everything
    python docs/manual/build_docs.py --flavour bin  # build one manual
    python docs/manual/build_docs.py --check        # verify only, write nothing

The CMake install step copies docs/build/manual/<flavour>/ into the SDK as
docs/, so the installer picks it up without any extra packaging rules.
"""

import argparse
import html
import os
import re
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT_ROOT = os.path.join(os.path.dirname(HERE), "build", "manual")
ASSETS = os.path.join(HERE, "assets")

# sdk_version.ini at the repository root is the single source of truth for the
# released version - the same file the CMake build and the NSIS installers read.
# It is optional here: when the manual is regenerated from a tree that does not
# contain it (e.g. an installed SDK), the version is simply left out.
VERSION_INI = os.path.join(os.path.dirname(os.path.dirname(HERE)), "sdk_version.ini")

# flavour directory -> (manual title, subtitle)
FLAVOURS = {
    "bin": ("FATEK Binary SDK", "M Series / Binary protocol"),
    "ascii": ("FATEK ASCII SDK", "FBs Series / ASCII protocol"),
}

# flavour directory -> key prefix in sdk_version.ini
VERSION_KEYS = {"bin": "binary", "ascii": "ascii"}

# Display order and titles of the pages. Any .md file not listed here is still
# built, it just lands at the end of the navigation.
PAGE_ORDER = [
    ("01_environment", "1. Library Environment"),
    ("02_quickstart", "2. Quick Start (C / C++)"),
    ("03_build_from_source", "3. Building from Source"),
    ("04_api_reference", "4. API Reference"),
    ("05_bindings", "5. C# and Python"),
]

# ---------------------------------------------------------------------------
# Markdown -> HTML
# ---------------------------------------------------------------------------

def _markdown_module():
    try:
        import markdown  # noqa: F401
        return markdown
    except ImportError:
        sys.stderr.write(
            "error: the 'markdown' package is required.\n"
            "       install it with:  python -m pip install markdown\n")
        raise SystemExit(2)


def convert(text, markdown):
    """Render one Markdown document to an HTML fragment."""
    md = markdown.Markdown(
        extensions=[
            "extra",        # tables, fenced code, attr_list, def_list, ...
            "toc",          # heading ids + the [[TOC]] placeholder below
            "sane_lists",
            "admonition",   # !!! note "..." blocks
        ],
        extension_configs={
            "toc": {"permalink": False, "toc_depth": "2-3"},
        },
        output_format="html5",
    )
    body = md.convert(text)
    toc = getattr(md, "toc", "")
    return body, toc


# ---------------------------------------------------------------------------
# Release version (sdk_version.ini)
# ---------------------------------------------------------------------------

def read_versions(path=None):
    """Return {flavour: "1.3.0"} from sdk_version.ini.

    Missing file or missing keys are not fatal: the manual then simply carries
    no version badge, which is the right behaviour when someone rebuilds the
    docs from an installed SDK that does not ship the ini.
    """
    path = path or VERSION_INI
    values = {}
    try:
        with open(path, encoding="utf-8-sig") as fh:
            for line in fh:
                line = line.strip()
                if not line or line[0] in ";#" or re.match(r"^\[.*\]$", line):
                    continue
                m = re.match(r"^([A-Za-z0-9_]+)\s*=\s*(.*)$", line)
                if m:
                    values[m.group(1)] = m.group(2).strip()
    except OSError:
        return {}

    versions = {}
    for flavour, prefix in VERSION_KEYS.items():
        parts = [values.get("%s_%s" % (prefix, p)) for p in
                 ("major", "minor", "patch", "build")]
        if all(parts):
            versions[flavour] = ".".join(parts[:3])
    return versions


# ---------------------------------------------------------------------------
# Page template
# ---------------------------------------------------------------------------

PAGE = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{title} - {manual}</title>
<link rel="stylesheet" href="assets/style.css">
</head>
<body>
<header class="topbar">
  <div class="topbar-inner">
    <span class="brand">{manual}</span>
    <span class="brand-sub">{subtitle}</span>
{version_block}
  </div>
</header>
<div class="layout">
  <nav class="sidebar">
    <div class="nav-title">Contents</div>
    <ul class="nav-pages">
{pages}
    </ul>
{toc_block}
  </nav>
  <main class="content">
{body}
  </main>
</div>
<footer class="footer">
  FATEK Automation &middot; {manual}{version_text} &middot; generated from docs/manual/{flavour}
</footer>
</body>
</html>
"""


def build_flavour(flavour, markdown, write=True, version=None):
    src_dir = os.path.join(HERE, flavour)
    out_dir = os.path.join(OUT_ROOT, flavour)

    if not os.path.isdir(src_dir):
        sys.stderr.write("error: missing source directory %s\n" % src_dir)
        return []

    # Collect pages: the known ones first, in order, then anything else.
    available = [f[:-3] for f in os.listdir(src_dir) if f.endswith(".md")]
    ordered = []
    for stem, label in PAGE_ORDER:
        if stem in available:
            ordered.append((stem, label))
            available.remove(stem)
    for stem in sorted(available):
        ordered.append((stem, stem.replace("_", " ").title()))

    if write:
        if os.path.isdir(out_dir):
            shutil.rmtree(out_dir)
        os.makedirs(out_dir)
        # Each manual carries its own copy of the stylesheet, so a flavour
        # folder can be copied or installed on its own without breaking.
        os.makedirs(os.path.join(out_dir, "assets"), exist_ok=True)
        for asset in os.listdir(ASSETS):
            shutil.copy2(os.path.join(ASSETS, asset),
                         os.path.join(out_dir, "assets", asset))

    manual, subtitle = FLAVOURS[flavour]

    # Release version, read from sdk_version.ini. Shown in the header of every
    # page and in the footer, so a printed page can be traced back to a build.
    if version:
        version_block = ('    <span class="brand-version">v%s</span>'
                         % html.escape(version))
        version_text = " v" + html.escape(version)
    else:
        version_block = ""
        version_text = ""

    rendered = []
    for stem, label in ordered:
        with open(os.path.join(src_dir, stem + ".md"), encoding="utf-8") as fh:
            text = fh.read()
        body, toc = convert(text, markdown)
        rendered.append((stem, label, body, toc))

    written = []
    for stem, label, body, toc in rendered:
        # Page list: every page, current one highlighted.
        items = []
        for other_stem, other_label in ordered:
            cls = ' class="current"' if other_stem == stem else ""
            items.append('      <li><a href="%s.html"%s>%s</a></li>'
                         % (other_stem, cls, html.escape(other_label)))
        pages = "\n".join(items)

        toc_block = ""
        if toc:
            toc_block = ('    <div class="nav-title">On this page</div>\n'
                         '    <div class="nav-toc">\n%s\n    </div>' % toc)

        out = PAGE.format(
            title=html.escape(label),
            manual=html.escape(manual),
            subtitle=html.escape(subtitle),
            pages=pages,
            toc_block=toc_block,
            body=body,
            flavour=flavour,
            version_block=version_block,
            version_text=version_text,
        )

        if write:
            path = os.path.join(out_dir, stem + ".html")
            with open(path, "w", encoding="utf-8", newline="\n") as fh:
                fh.write(out)
            written.append(path)
        else:
            written.append(stem + ".html")

    # index.html -> the first page, so opening the folder just works.
    if write and ordered:
        first = ordered[0][0]
        with open(os.path.join(out_dir, "index.html"), "w",
                  encoding="utf-8", newline="\n") as fh:
            fh.write('<!DOCTYPE html>\n<html><head><meta charset="utf-8">\n'
                     '<meta http-equiv="refresh" content="0; url=%s.html">\n'
                     '<title>%s</title></head>\n'
                     '<body><p>Redirecting to <a href="%s.html">%s</a>...</p>'
                     '</body></html>\n'
                     % (first, html.escape(manual), first, first))

    return written


# ---------------------------------------------------------------------------
# Validation
# ---------------------------------------------------------------------------

def _ids_in(path):
    with open(path, encoding="utf-8") as fh:
        return set(re.findall(r'id="([^"]+)"', fh.read()))


def check_links(out_dirs):
    """Every relative link must resolve, including #anchors on other pages.

    Anchor typos are the easiest thing to break when a heading is renumbered,
    and a dead anchor silently lands the reader at the top of the wrong page.
    """
    problems = []
    for out_dir in out_dirs:
        label = os.path.basename(out_dir)
        if not os.path.isdir(out_dir):
            problems.append("missing output directory: %s" % out_dir)
            continue
        for name in sorted(os.listdir(out_dir)):
            if not name.endswith(".html"):
                continue
            path = os.path.join(out_dir, name)
            with open(path, encoding="utf-8") as fh:
                text = fh.read()
            own_ids = None

            for href in re.findall(r'href="([^"]+)"', text):
                if href.startswith(("http://", "https://", "mailto:")):
                    continue
                target_part, _, anchor = href.partition("#")
                if not target_part:
                    # Same-page anchor.
                    if own_ids is None:
                        own_ids = _ids_in(path)
                    if anchor and anchor not in own_ids:
                        problems.append("%s/%s -> dead anchor #%s"
                                        % (label, name, anchor))
                    continue
                target = os.path.normpath(os.path.join(out_dir, target_part))
                if not os.path.exists(target):
                    problems.append("%s/%s -> broken link %s"
                                    % (label, name, href))
                    continue
                if anchor and target.endswith(".html"):
                    if anchor not in _ids_in(target):
                        problems.append("%s/%s -> dead anchor %s"
                                        % (label, name, href))
    return problems


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--flavour", choices=sorted(FLAVOURS),
                    help="build only this manual (default: all)")
    ap.add_argument("--check", action="store_true",
                    help="verify the built output without writing anything")
    args = ap.parse_args()

    markdown = _markdown_module()
    flavours = [args.flavour] if args.flavour else sorted(FLAVOURS)
    versions = read_versions()
    if not versions:
        sys.stderr.write("note: sdk_version.ini not found (%s) - "
                         "manuals will not show a version\n" % VERSION_INI)

    for flavour in flavours:
        version = versions.get(flavour)
        written = build_flavour(flavour, markdown, write=not args.check,
                                version=version)
        tag = (" v" + version) if version else ""
        if args.check:
            print("%-6s %d page(s) declared%s" % (flavour, len(written), tag))
        else:
            print("%-6s %d page(s)%s -> %s"
                  % (flavour, len(written), tag,
                     os.path.join(OUT_ROOT, flavour)))

    problems = check_links([os.path.join(OUT_ROOT, f) for f in flavours])
    if problems:
        print()
        for p in problems:
            print("BROKEN: " + p)
        return 1

    print("ok: all links and assets resolve")
    return 0


if __name__ == "__main__":
    sys.exit(main())
