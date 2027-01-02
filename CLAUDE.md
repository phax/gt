# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

GT2 (GetTyp/GetType) is a command-line file format detector written in C++ (C++98 style, ~70k lines).
It started on Windows with MSVC and also builds on macOS/POSIX with clang.
`legacy/` holds the original Turbo Pascal DOS version (GetTyp) as archives; it is not part of the C++ build.
This is an application, not a library: the phax runtime version class rule does not apply.

## Build

macOS / POSIX (run in `src/`):

```bash
make -f makefile.macos              # debug build    -> target/macos/bind/{gt2,gt_test,geew}
make -f makefile.macos GT_DEBUG=0   # optimised      -> target/macos/bin/
make -f makefile.macos clean
```

Sanitiser run (the best available regression check, there are no unit tests):

```bash
make -f makefile.macos PATH_BASE=/some/tmp/dir CXX="c++ -fsanitize=address,undefined -fno-sanitize=alignment,function"
ASAN_OPTIONS=detect_leaks=0 /some/tmp/dir/bind/gt2 'install/*' 'legacy/*' 'tools/*' -s -peall
```

`-fno-sanitize=alignment` is needed because the analysers read packed on-disk structs at unaligned offsets by design.
`gt_test` only tests `DirEntry` path splitting; verify changes by running `gt2` over real files (e.g. the repo itself, with `-s`, and with `-outxml`, `-outhtml`, `-l`).

Windows (cannot be built or tested from macOS): Cygwin `make` + MSVC via `src\_make_vs<N>.cmd` (`GT_VC`, `GT_DEBUG`, `GT_UNICODE`), output in `target\<N>`; see README.
The Windows build uses the recursive per-directory `makefile`s with `global.mak`, `settings.mak`, `comp_vc.mak`, `packages.mak` and builds DLLs (`gtbasic`, `gtdata`, `gtarc`, `gtexe`, `gtgen`).
`makefile.macos` is a separate flat makefile that reuses only the object lists from `packages.mak` and links one static executable per tool.
A new source file must be added to `packages.mak` (or the per-directory makefile) for both builds.

## Architecture

Module directories under `src/` (in dependency order):

- `00` - `gt_stdafx.hxx`, force-included into every file (`-FI` / `-include`), together with `basic/gt_dll.hxx`. Defines the fixed-size types `gtint8`..`gtuint64`, `file_t`, `pstring` (`basic_string<TCHAR>`), `ASSERT`, `DECLARE_SIZEOF` (compile-time struct size checks).
  On non-Windows it includes `gt_posix.hxx` instead of `windows.h`/`tchar.h`.
- `res` - string resources. `gt.prf` (ISO-8859-1, English + German) is compiled by `gtprf.pl` into `gt.hrc` (IDs) and, on Windows, `gtres.rc`; with `--posix <dir>` into `gt.hrc` and `gtres_strings.inc` (a sorted C table loaded by `basic/gt_stringloader.cxx`). Code refers to strings by `HRC_*` IDs (`rc (ID)`, `str_assign_from_res`). Only English is used.
- `basic` - file access (`File` maps the whole file into memory; `FileBuffer` reads typed values), string helpers, tables, output abstraction, command-line parameter registry, config file, error messages.
- `data` - signature tables (byte patterns for EXE packers/compilers, fixed file names and extensions).
- `arc`, `exe`, `gen` - the three analyser families: archives (one `gt_<format>.hxx` lister each), executables (DOS/NE/LE/PE), and generic formats (`gtgen_<format>.hxx`). Each has a `GT_RunDefaultPlugin_<X> (FileBuffer*)` entry point.
- `output` - stdout (coloured console), HTML and XML writers; all write through the `WindowsConsole` class (`gt_win32_console.cxx`, with a separate POSIX implementation in the same file).
- `app` - the shared `main ()`, command-line handling and directory scanning. It calls hooks that each program defines (`GetProgramName`, `GetBoolParam`, `HandleFilename`, `Run`, `HandleCleanup`, ...).
- `main_gt2` (`gt2`, `gt_test`, Windows-only `gt_pathmod`), `main_geew` (`geew`: compares EXE files) - the programs. `gt_mainlister.cxx::DefaultCallback` runs the ARC, EXE and GEN analysers in turn on each file.

On-disk structures are declared as plain structs with fixed-size `gt*` types and checked with `DECLARE_SIZEOF`; a failing size assertion means a type with platform-dependent size slipped in.

## Portability rules (Windows and POSIX share all sources)

- Windows-only code goes in `#ifdef _WIN32` (compiler-specific code in `#ifdef _MSC_VER`); keep the Windows path unchanged when porting.
- `gt_posix.hxx` provides the Win32/TCHAR names used by the code (narrow `TCHAR == char`, UTF-8). Add missing trivial equivalents there; put real OS behaviour (files, directories, console) in `#ifdef` blocks at the call site.
- Never use `long`/`unsigned long` for on-disk or 32-bit values (64 bit on macOS); use `gtint32`/`gtuint32`.
- UTF-16 text from files uses `WCHAR`/`LPCWSTR`/`wstring` (`char16_t`/`std::u16string` on POSIX, `wchar_t` on Windows), never `wchar_t` directly; wide literals use `GT_WSTR ("...")`. `str_assign (string&, LPCWSTR)` converts to UTF-8 on POSIX.
- Format strings keep the MSVC modifiers (`%I64d`, `%lu` for 32-bit values); on POSIX the `_stprintf` family and `_vsctprintf` rewrite them at runtime, and `gtprf.pl --posix` rewrites them in resource strings. Use the `_t*printf` macros, not plain `printf`, for such formats.
- Paths: `DirEntry::GetPathSep ()` is `\` on Windows and `/` on POSIX. Command-line switches are `/x` or `-x` on Windows, `-x` only on POSIX.
- The POSIX console turns invalid UTF-8 bytes (Latin-1/CP1252 literals in the sources and tables) into UTF-8 on output; source files stay ISO-8859-1/ASCII.

## Conventions

- Follow the surrounding style: `GT_CALL` calling convention macros, `GT_DECL_*`/`GT_IMPL_*`/`GT_EXPORT_*` DLL macros, `//----` separator lines around function headers, space before `(`.
- `docs/gt2.his` is the change history (newest entries on top of the current version block).
