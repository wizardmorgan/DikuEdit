# AGENTS.md

## Cursor Cloud specific instructions

### What this project is
This repo is **Diku Edit** (`WinDE`), a single **Windows C++/MFC desktop GUI application** for editing
DikuMUD/Magma MUD area files. See `README.md`. It is **not** a monorepo and has **no backend, database,
web server, or other runtime services**.

### Build / lint / test reality
- The project builds **only on Windows** with **Visual Studio 2012 / MSBuild** (platform toolset `v120`,
  `Win32`, statically-linked MFC). Entry points: `WinDE.sln` / `WinDE.vcxproj`.
- There is **no cross-platform build**: MFC + MSVC are Windows-only, so it **cannot be compiled on this
  Linux VM** (gcc/clang/MinGW cannot build MFC).
- There is **no lint config, no automated test suite, and no CI** in the repo. Verification is manual:
  run the GUI and load/edit area files. Do not expect `make`, `npm`, `pip`, etc. — there are no package
  manifests or dependency lockfiles.

### Running the app on this Linux VM (demonstration path only)
A prebuilt 32-bit binary is committed at `Debug/WinDE.exe`. It can be run under **Wine** on the VNC
desktop (`DISPLAY=:1`). This is a demonstration path, not a real dev workflow (real development still
requires Windows + Visual Studio).

One-time setup (only if Wine is not already present; heavyweight system deps, intentionally kept OUT of
the startup update script):
```bash
sudo dpkg --add-architecture i386
sudo apt-get update
sudo apt-get install -y --no-install-recommends wine wine32 wine64 xvfb x11-utils imagemagick xdotool
```

Run it (the VNC desktop on `:1` is what the Desktop pane / computer-use sees):
```bash
export WINEPREFIX=$HOME/.wine-winde WINEARCH=win32 DISPLAY=:1 WINEDEBUG=-all
wineboot --init          # first run only, creates the 32-bit prefix
cd Debug && wine WinDE.exe
```

### Non-obvious gotchas
- The app is a **dialog-based** MFC app: it has **no menu bar**. File actions are **small icon buttons**
  on the toolbar row at the top of the main window (the 3rd icon, a yellow folder, is "Open Area").
- On launch, a secondary "Diku MUD Area Editor" map window and a small "Movement" window spawn on top of
  the main window and **cover the left end of the toolbar** (hiding the Open button). Move them aside
  first, e.g. `xdotool windowmove <id> 1200 400`, then interact with the main window.
- The repo path is visible inside Wine as the `Z:` drive. In the Open dialog, type the full path with
  backslashes, e.g. `Z:\workspace\Areas\astral.are`. Sample area files live in `Areas/`.
- After loading an area, the bottom status bar shows counts (Rooms/Mobiles/Objects/…) and the bottom
  command box accepts MUD-style commands (e.g. `east`, `south`) to navigate between rooms.
