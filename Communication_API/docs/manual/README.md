# SDK User Manual — source and build

The HTML user manual that ships inside the installers is generated from the
Markdown files in this folder. Edit the `.md` files, re-run the builder, done.

## Why not a documentation framework

The manual has to work when a customer double-clicks `index.html` on a machine
with no web server, no network and no Python. That rules out Sphinx, MkDocs and
anything else that needs a server or a JS bundle to render.

So: **Markdown in, static HTML out**, one pip dependency (`markdown`), no
JavaScript at all. The output is plain files that open in any browser.

## Layout

```text
docs/manual/
├── build_docs.py          the generator
├── assets/style.css       the single stylesheet
├── bin/                   Binary (M Series) manual — 5 pages
│   ├── 01_environment.md
│   ├── 02_quickstart.md
│   ├── 03_build_from_source.md
│   ├── 04_api_reference.md
│   └── 05_bindings.md
└── ascii/                 ASCII (FBs Series) manual — 5 pages
    └── (same filenames)
```

`bin/` and `ascii/` are built independently. That is the point: each installer
carries only the manual for its own protocol, and neither can accidentally
document the other's DLL names or error codes.

## Editing

Just edit the `.md` files. Supported syntax is standard Markdown plus:

| Feature | Syntax |
|---|---|
| Fenced code with language | ` ```cpp ` ... ` ``` ` |
| Tables | pipe tables |
| Callouts | `!!! note "Title"` / `!!! warning` / `!!! danger` / `!!! tip` / `!!! important`, body indented 4 spaces |
| Cross-page link | `[text](02_quickstart.html)` |
| Anchor link | `[text](04_api_reference.html#48-protocol-error-codes)` |

Anchors are derived from the heading text by lowercasing, dropping punctuation
and replacing spaces with `-`. Renumbering a heading therefore breaks inbound
anchors — the build checks for this.

## Building

```bat
python -m pip install markdown
python docs/manual/build_docs.py
```

Output:

```text
docs/build/manual/bin/*.html      + assets/style.css
docs/build/manual/ascii/*.html    + assets/style.css
```

Options:

| Flag | Effect |
|---|---|
| `--flavour bin` / `--flavour ascii` | build one manual only |
| `--check` | verify the existing output without writing |

The build fails (non-zero exit) if any link, anchor or stylesheet reference does
not resolve. That check exists because a dead anchor silently drops the reader
at the top of the wrong page, which is worse than an obvious 404.

`docs/build/` is gitignored — the Markdown is the source of truth.

## The release version comes from `sdk_version.ini`

The version shown in the manual header (and in the footer of every page) is not
written in the Markdown. It is read from **`sdk_version.ini`** at the repository
root — the same file the CMake build and the NSIS installers read, so the manual,
the DLL version resources and the installer file name can never disagree:

```ini
binary_major = 1
binary_minor = 3
binary_patch = 0
binary_build = 0

ascii_major  = 1
ascii_minor  = 3
ascii_patch  = 0
ascii_build  = 0
```

The two protocols are versioned separately because they ship as separate
products. `bin/` uses the `binary_*` keys, `ascii/` the `ascii_*` keys.

The same keys also drive the two language bindings, so their reported version
can never drift from the native libraries they wrap:

| Binding | Where the version shows up |
|---|---|
| C# | `MPlcSDK.dll` assembly / file / product version (CMake passes `-p:MPlcSdkVersion=…` to `dotnet`; a bare `dotnet build` reads `sdk_version.ini` itself) |
| Python | the `mplc.pyd` version resource, and `mplc.__version__` at run time |

To bump a release, edit that one file and re-run:

```bat
python docs/manual/build_docs.py      :: regenerate the HTML with the new badge
```

`build_docs.py` prints the version it picked up (`bin 5 page(s) v1.3.0 -> ...`).
When the file is missing — for example when the manual is regenerated from an
installed SDK that does not ship it — the badge is simply omitted instead of
failing the build.

## How it reaches the installer

1. `installer/build-installers.ps1` runs `build_docs.py` before configuring.
2. `CMakeLists.txt` (`INSTALL_DOCS`, on by default) installs the flavour that
   matches `FATEK_PROTOCOL` into `<install prefix>/docs`.
3. `installer/common.nsh` copies `<SDK_DIR>\docs` into `$INSTDIR\docs` and adds
   a Start Menu shortcut to `docs\index.html`.

So a Binary installer contains only `bin/` pages, and an ASCII installer only
`ascii/` pages. Nothing needs to be duplicated by hand.

If `build_docs.py` cannot run (no Python or no `markdown` package), the script
warns and the installer is built without documentation rather than failing the
whole release.

## Adding a page

1. Create `NN_name.md` in the flavour folder(s).
2. Add `("NN_name", "N. Title")` to `PAGE_ORDER` in `build_docs.py` so it gets a
   numbered slot in the navigation. A page not listed there is still built, it
   just sorts to the end.
3. Link to it from the neighbouring pages and from the last section of the
   previous chapter.
4. Rebuild and check the exit code.

## Keeping the content honest

The manual documents the *installed* SDK, so the reference must match the
headers, not the other way round. Two rules learned the hard way:

- Verify each API name against the shipped header before writing it down. The
  ASCII package, for example, has no `DEVICE_TYPE_*` macros even though the
  Binary package does; the manual says so explicitly.
- Compile the snippets. A snippet that looks right but calls a non-existent
  overload is worse than no snippet.
