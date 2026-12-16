# Release artifacts

This directory holds the released SDK packages. Nothing here is built
automatically: `installer/build-installers.ps1` still produces the installers in
`Communication_API/installer/`, and they are copied into this tree when a
release is published.

## Layout

```text
release\
└── <version>\
    ├── Binary\
    │   ├── x64\  Fatek_Binary_x64_Setup_V<version>.exe
    │   └── x86\  Fatek_Binary_x86_Setup_V<version>.exe
    └── ASCII\
        ├── x64\  Fatek_ASCII_x64_Setup_V<version>.exe
        └── x86\  Fatek_ASCII_x86_Setup_V<version>.exe
```

For the current release that is:

```text
release\1.3.4\Binary\x64\Fatek_Binary_x64_Setup_V1.3.4.exe
release\1.3.4\Binary\x86\Fatek_Binary_x86_Setup_V1.3.4.exe
release\1.3.4\ASCII\x64\Fatek_ASCII_x64_Setup_V1.3.4.exe
release\1.3.4\ASCII\x86\Fatek_ASCII_x86_Setup_V1.3.4.exe
```

## Producing a release

The version is not typed anywhere — it comes from
`Communication_API/sdk_version.ini`, so the folder name and the installer file
names always agree with the binaries inside them.

The VS Code task **Package: rebuild ALL then package installers** runs both
steps below in one go (build + package + publish). The manual commands are:

1. Build and package all four installers:

   ```bat
   powershell -ExecutionPolicy Bypass -File Communication_API\installer\build-installers.ps1 ^
       -Arch Both -Protocol Both -Clean
   ```

2. Copy them into the release tree. The helper does this in one step:

   ```bat
   powershell -ExecutionPolicy Bypass -File Communication_API\installer\publish-release.ps1
   ```

   It also runs `sync-readme-version.ps1`, which restamps the version in this
   file and in the three root READMEs, so the documentation follows
   `sdk_version.ini` without anyone editing it by hand.

   or copy by hand:

   ```bat
   set VER=1.3.4
   for %%P in (Binary ASCII) do for %%A in (x64 x86) do (
       mkdir release\%VER%\%%P\%%A
       copy Communication_API\installer\Fatek_%%P_%%A_Setup_V%VER%.exe release\%VER%\%%P\%%A\
   )
   ```

`sdk_version.ini` holds independent keys for the two products (`binary_*` and
`ascii_*`), so Binary and ASCII may carry different version numbers. When they
do, name the folders after the version of the protocol they contain rather than
forcing a single number.

## What is tracked

The directory layout (the `.gitkeep` files keep the four empty folders in git)
and this README. The `.exe` files are build artefacts and are ignored by
`.gitignore`, exactly like the installers in `Communication_API/installer/`.
