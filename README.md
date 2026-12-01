# Garimpo

[![Build](https://github.com/lpdutra/Garimpo_Search_Tool/actions/workflows/build.yml/badge.svg)](https://github.com/lpdutra/Garimpo_Search_Tool/actions/workflows/build.yml)

A fast, light file search and replace tool for macOS and Linux. Search folders by text, regular
expression or boolean expression, browse every match with a live preview, and replace safely with
automatic backups. Think of it as a graphical grep, or the find-in-files of an editor without
opening the project in one.

```sh
brew install --cask lpdutra/tap/garimpo   # macOS 26+ on Apple Silicon; see Install for Linux and others
```

![Garimpo searching a project with a regular expression, with the matching lines and the preview colored by syntax](docs/screenshot.png)

Garimpo is written in C++ with Qt Widgets and is built to stay small: the result list only paints
the rows on screen, matches are stored compactly, and a fixed pool of worker threads reads at most
one file each. A search over 13,000 source files with 66,000 matches runs in under half a second
and the app stays under 100 MB of memory with all those results open.

## Features

- **Search** one or more folders (`;`-separated) with include/exclude file masks, folders to skip,
  subfolders, hidden files, and size and date filters.
- **Pattern modes**
  - *Text*: literal match, optionally case-sensitive and whole-word.
  - *Regex*: Perl-compatible regular expressions (PCRE2), Unicode-aware.
  - *Expression*: terms combined with `AND`, `OR`, `NOT` (or `&`, `|`, `!`, `-`), parentheses,
    `"exact phrases"` and `/regex/` terms. Adjacent terms are ANDed. Evaluated per line or per file.
  - An empty pattern lists every file accepted by the masks; *File names only* matches names instead.
- **Results** grouped by file with highlighted matches, a path filter and sorting, plus a preview
  with line numbers that scrolls to the selected match. Alt+Down / Alt+Up (⌥↓ / ⌥↑ on macOS) move
  between matches, Ctrl+G / Ctrl+Shift+G (⌘G / ⇧⌘G) between files. Return or a double-click opens
  the editor at the matching line.
- **Syntax highlighting** in the preview for 25 languages, among them ABL/Progress 4GL (`.p .i .w .cls
  .df`), SQL, C#, Java, JavaScript/TypeScript, Python, shell scripts, XML/HTML, JSON and YAML. Only the
  lines on screen are colored, so big files stay quick; files over a size limit (2 MB by default,
  set in Settings) get a **Highlight Syntax** button instead. Clicking the language name in the preview
  picks another one for a file whose extension is misleading.
- **Keyboard shortcuts** for every command, changed in Settings › Shortcuts. The result list's context
  menu shows them: Open with Default App is F9, Show in File Manager is F10, and Copy Path / Name /
  Folder / Line are ⇧⌘C / ⌥⌘C / ⇧⌘D / ⇧⌘L (Ctrl instead of ⌘ on Linux).
- **Tabs**: every search opens in a tab that can be renamed, reordered, searched again, or saved
  as a `.garimpo` file and reopened. Open tabs come back on the next launch.
- **Replace** with a preview of every changed line, per-file and per-line selection, regex groups
  (`$1`, `${name}`), original encoding and line endings preserved, and **Undo Last Replace**.
- **Documents**: optionally search inside DOCX, ODT, RTF and PDF files. PDF text comes from
  `pdftotext` (poppler) when it is installed. Extracted text is cached and refreshed when the file
  changes.
- **Memory**: folders, patterns, replacements and masks are remembered per field; favorite
  folders can be pinned. The form reopens with the last search.
- **Encodings**: UTF-8, UTF-16 with BOM and Windows-1252 are detected; binary files are skipped.
- **Export** to text (`path:line:column: text`), CSV or HTML, and print.
- **Command-line tool** `garimpo` sharing the same engine.

## Install

With [Homebrew](https://brew.sh) on macOS or Linux:

```sh
brew tap lpdutra/tap

# macOS 26+ on Apple Silicon: ready-made app (Garimpo.app plus the garimpo command)
brew install --cask garimpo

# Linux, or macOS 15+ on Apple Silicon: prebuilt package that uses Homebrew's Qt
# (compiled from source on other systems, e.g. Intel Macs)
brew install garimpo

brew install poppler            # optional, for PDF search
```

If Homebrew refuses to load the formula from an untrusted tap, run `brew trust lpdutra/tap` first.

On Linux without Homebrew, the simplest way is the AppImage attached to each
[release](https://github.com/lpdutra/Garimpo_Search_Tool/releases): a single file with Qt inside
that runs without installing anything. The x86_64 one runs on Ubuntu 22.04, Debian 12, Fedora 36
or newer; the aarch64 one on Ubuntu 24.04, Debian 13, Fedora 40 or newer.

```sh
chmod +x Garimpo-*-linux-x86_64.AppImage
./Garimpo-*-linux-x86_64.AppImage
```

The ready-made Mac app is also attached to each release as a zip. It is not notarized,
so after unzipping it by hand, run `xattr -dr com.apple.quarantine Garimpo.app` (or choose
**Open Anyway** in System Settings › Privacy & Security) before the first launch. The cask does
this for you.

## Build

Requirements: CMake 3.21+, a C++20 compiler, Qt 6.4+ (Core, Gui, Widgets, PrintSupport, Test) and zlib.

macOS (Homebrew):

```sh
brew install qtbase cmake ninja
brew install poppler            # optional, for PDF search
scripts/build.sh                # build.noindex/Garimpo.app
scripts/build.sh --install      # also copy it to /Applications
```

The app links to the Homebrew Qt libraries. `scripts/build.sh --standalone` copies Qt into the
bundle so it runs on a Mac without Homebrew, and `scripts/build.sh --package` zips that bundle
for a release.

Debian / Ubuntu:

```sh
sudo apt install build-essential cmake ninja-build qt6-base-dev zlib1g-dev poppler-utils
scripts/build.sh --install      # installs garimpo-gui, garimpo and a desktop entry into ~/.local
```

Fedora:

```sh
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel zlib-devel poppler-utils
scripts/build.sh --install
```

`-DGARIMPO_BUILD_APP=OFF` builds only the command-line tool (Qt Core only, no display needed).

## Command line

```sh
garimpo search ~/Projects -p "TODO" -m "*.cpp;*.md"
garimpo search ~/Projects -x -p 'invoice AND (paid OR "due date") NOT draft' --file-scope -l
garimpo search ~/Docs -p "contract" --docs --json > results.garimpo
garimpo replace ~/Projects -e -p 'oldName\((\w+)\)' -r 'newName($1)' --dry-run
garimpo undo
garimpo cache clean
```

On macOS the tool is inside the bundle: `ln -s /Applications/Garimpo.app/Contents/Helpers/garimpo ~/.local/bin/garimpo`.
Run `garimpo --help` for every option.

## Settings and data

- **Editor command** (Settings ▸ General) runs in your login shell with `{file}`, `{line}` and
  `{column}` replaced, e.g. `code -g {file}:{line}:{column}`. When empty, files open in their
  default app.
- History, session, document cache and replace backups live in
  `~/Library/Application Support/Garimpo` (macOS) or `~/.local/share/Garimpo` (Linux).
  `GARIMPO_HOME` points them elsewhere.

## Project layout

```
src/core     search engine: walker, matchers, expressions, decoding, documents, replace, storage
src/app      Qt Widgets app
src/cli      command-line tool
tests        core test suite (Qt Test)
resources    macOS bundle files, icon and Linux desktop entry
scripts      build script
```

## License

Garimpo is released under the [MIT License](LICENSE). The ready-made Mac app and the AppImages
bundle the Qt libraries, which are available under the
[GNU LGPL v3](https://www.qt.io/licensing/open-source-lgpl-obligations) and are linked dynamically.
