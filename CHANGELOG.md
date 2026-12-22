# Changelog

## Upcoming

## v2.4.0

### Added

- `bootstrap` sets the release file in `cd.yml`. With `--stblib`, CD publishes
  the header and a source archive with the documentation and examples.
  This repository publishes `build.c` the same way. Applications get Linux,
  macOS and Windows binaries. Both include `SHA256SUMS`.

### Changed

- Updated embedded Optly to v3.4.0.
- `build_dir(&options, "src")` names the executable after the project folder.
  You can still pass the output name as the third argument.
- The default recipe builds `src/` and each child of `examples/`. Uncomment
  the `build_file()` call in `main()` to build `app.c` too.
- `release` creates an annotated tag and pushes just that tag and `master`
  in one atomic push.
- CD runs the full CI suite on the tagged commit and publishes with `gh`.
  The branch workflow skips duplicate builds on release pushes. Manual
  releases now take an explicit tag.

## v2.3.0

### Added

- `bootstrap` writes a Strum test in `tests/hello/test.tspec` when it creates
  `src/main.c`. The test compiles the program and checks its output.
  `.gitattributes` keeps Git from changing line endings under `tests/`.
- The generated README shows how to build, test and run the program.
  With `--stblib` it also shows how to use the header.
- `bootstrap` adds a table of contents to the README. Run `./build toc` to
  update it after editing the headings, or to add one to an existing README.

### Changed

- `release` runs `./build test` after both builds and logs the result of each
  check. Pass `--show-output` to see output from successful checks too.
- `release` asks before committing all changes, tagging the version and
  pushing master and all tags to origin. **`--force` skips this prompt too.**
- The embedded Optly parser now supports all v3.3.0 flag types, required
  flags and structured errors. Help lists enum values below the flag.

### Fixed

- `./build` works right after `./build bootstrap`. It used to build
  `out/core` and then fail because the demo file `app.c` was missing.
- `bootstrap --stblib` rejects empty names and names starting with a digit
  before writing an invalid header.

## v2.2.0

### Fixed

- Self-rebuild on Windows: the running `build.exe` is renamed to
  `build.exe.old` and the new one is built in its place, runs in the
  foreground and passes on its exit code. It was `build.new.exe` started with
  `_execvp`, which hands the shell back at once and loses the exit code, and
  it was rebuilt on every run. `bootstrap` adds both names to `.gitignore`.
- A `./build` older than `build.c` rebuilds before it checks its arguments,
  so it takes a flag or a command just added to `build.c`. It said
  `Unknown command` until a plain `./build` rebuilt it.
- `compile_commands.json` and `release` work on Windows without admin rights.
  They used `tmpfile()`, which Windows creates in the root of the drive; the
  text is collected in memory now.
- `build_dir()`, `build_file()` and `build_children()` without options are
  ISO C99, so `build.c` compiles with `-std=c99 -pedantic` without warnings.
  `build_dir()` without an output name is an error when it runs (was: when
  it compiles).
- On Windows an argument with a space or a quote reaches the program as it
  is. `_spawnvp` joins the arguments with spaces, so `-DGREETING="hi"` from a
  flags file lost its quotes and a compiler under `C:\Program Files` was cut
  in two. The `+ ...` line shows the command line the way Windows gets it.
- `bootstrap` writes the same CI as build.c's own: the Windows jobs build
  strum and run the tests too, and strum is v1.4.0. A test checks that the
  two stay the same.
- `-rc=gcc` is `-r -c gcc`. A batch of short flags with `=` was skipped, so
  that line did a real build with the default compiler.
- A value on a bool flag is an error (exit code 2): `--dry-run=no` did a dry
  run.
- Colors on a Windows console: `build.c` turns on virtual terminal
  processing, without which the console printed the escape codes as text.
- On Windows `Could not stat build.c` says why. It printed whatever `errno`
  held.

### Added

- Sanitizers on Windows: clang gets `-fsanitize=address` or `undefined`,
  cl gets `/fsanitize=address`. Windows has no thread sanitizer and MinGW gcc
  has none, so these warn and build without one, as does cl with `thread` or
  `undefined` (cl ignored `--sanitizer` before). The program finds the
  sanitizer DLL on PATH, which a Developer Command Prompt sets up.
- `text_printf()` prints into a growing `Text`, `save_file()` writes a whole
  file.

### Changed

- `bootstrap` writes its files with LF line endings on Windows too (was:
  CRLF). Git stores them as LF either way.
- The bundled optly keeps only what `build.c` uses: bool, string and enum
  flags, commands and positionals. `optly_parse_args()` returns the number
  of errors.
- `write_file()` takes a string; `WRITE_FILE()` is gone.
- The tests are tspec version 2 and run on Windows too, with MinGW and with
  MSVC. They need strum v1.4.0.

## v2.1.1

### Fixed

- `./build test <args>` passes the arguments to the runner as is, in place of
  `tests` (was: after it, so the whole suite always ran). Put `--` before
  runner flags: `./build test -- -n tests/compile`. The positional is named
  `args` now (was `target`).

### Changed

- Bundled optly updated to v3.2.1: usage shows positional descriptions.

## v2.1.0

### Added

- `./build clean` removes the build output (`--outdir`) and
  `compile_commands.json`. Symlinks are removed, never followed, and an
  `--outdir` outside the project (`.`, `..`, an absolute path) is refused.
  `-r` only says what it would remove.

### Changed

- `./build test` passes `--log-level` and `--color` on to strum when they are
  not the defaults, so `./build -s test` is quiet too.

## v2.0.0

### Changed

- `--sanitizer <address|thread|undefined|none>` (default `address`) replaces
  `-t`/`--thread-sanitizer`. `none` builds debug without a sanitizer, for
  toolchains that lack one. `BuildOptions.thread_sanitizer` is now
  `BuildOptions.sanitizer` (the name).
- The default compilers are `cc` and `c++` (were `clang` and `clang++`;
  Windows keeps those). `$CC` and `$CXX` win over the defaults, `-c` and `-x`
  win over everything.
- Bundled optly updated to v3.2.0: usage shows the whole command path
  (`Usage: build release`), flag descriptions line up, unknown flags are
  errors, and a flag of `build` given after a command says where it goes
  (`Unknown flag: -r (a flag of 'build', put it before 'release')`).
- Errors the program cannot recover from are logged as FATAL: a self-rebuild
  that fails (build.c missing, compiler error, timestamp, restart) and an
  unhandled command. A missing flag value is now an ERROR, like every other
  argument error.
- `bootstrap --stblib` (`-l`) is now boolean flag that marks your project
   as STB-style library. To provide name for the library use `--name` flag
- `-s` (`--silent`) is now a shorthand for `--log-level warn`.
- Log levels get darker the lower they are: INFO cyan, VERBOSE dark cyan,
  DEBUG grey, TRACE dark grey. FATAL is bold white on dark red. Labels line up
  in every level.
- `./build test` without a `tests/` directory warns and exits 0 (was an error).
- Generated CI/CD workflows clone strum at a fixed tag (v1.2.0) instead of
  its master.
- Exit codes are fixed and listed in `--help`: 0 success, 1 a build, test or
  command failed, 2 wrong command line, 3 nothing to build. An unhandled
  command exits 1 (was 2).
- `main()` keeps only what you change: the command line, the commands and
  the targets. Option parsing, help and the build start and end moved to
  `build_options()`, `print_help()`, `build_begin()` and `build_end()`.
  Targets are one `&&` chain, project steps after a successful build go in
  `if (ok)`.
- `run_command(argv, dry_run)` lost its `silent` parameter and `BuildOptions`
  lost `silent`: the log level decides what gets printed.

### Added

- `bootstrap --name <name>` (`-n`) flag sets name of your project. Defaults to
  the name of the current folder.
- `--log-level <level>` (`-l`) sets the minimum log level: `trace`, `debug`,
  `verbose`, `info` (default), `warn`, `error` or `fatal`. `-v` is a shorthand
  for `--log-level verbose`. A non-default level is passed on to the child
  builds of `release`.
- Logging everywhere: `trace` shows every function call with its arguments,
  `debug` and `verbose` show what build.c decides and does along the way.
- `--color <auto|always|never>` (default `auto`): `auto` colors log output
  only on a terminal and when `NO_COLOR` is unset; `always` also colors pipes
  and files, e.g. CI logs.
- Every build writes `compile_commands.json` to the project root, one entry
  per source file, for clangd, clang-tidy and friends. A failed build keeps
  the old one, `-r` only says it would write it.
- `bootstrap --github <user>` (`-g`) sets the GitHub user in the README badges.
  Without it, bootstrap uses the owner of git remote `origin`, then your system
  user name, and tells you which one it picked.

## v1.1.0

### Added

- `bootstrap -l <name>` (`--stblib`) scaffolds an stb-style single header
  library: `<name>.h` with version macros, `<NAME>_DEF`, a `<name>_hello()`
  example and the license, plus a `src/main.c` that uses it.
- `bootstrap` generates `.clangd`: `-I.` and `-std=c99` for `.c`/`.h` files,
  and `-D<NAME>_IMPLEMENTATION` for the library header when `-l` is given.
- Bootstrap's CD workflow can be started manually; it then releases the latest
  `v*` tag reachable from the branch.
- `build_release_skip` at the top of `build.c`: names `release` never touches,
  on top of `.gitignore`. It also covers `.git` and every `CHANGELOG.md`.

### Changed

- `bootstrap` puts the current year and your system user name in the
  copyright line instead of a hardcoded one, and tells you where to fix it.
- `bootstrap` generates `.gitignore` with `**/.side_effects/`, and `/build`,
  `/out`, `/compile_commands.json` now only match at the project root.

### Fixed

- `.gitignore` entries starting with `**/` are honoured instead of being
  dropped as path patterns.
- Fixed MSVC warning about conversion from `uint32_t` to `uint16_t`

## v1.0.0

### Added

- Single-file C99 build system. Bootstrap with `cc -o build build.c`; `./build`
  rebuilds itself whenever `build.c` changes.
- Targets: `build_dir()` (whole tree -> one binary), `build_children()` (each
  file or subdirectory -> its own binary) and `build_file()` (one source -> one
  binary). C (`.c`) and C++ (`.cpp`, `.cc`, `.cxx`); one target cannot mix them.
- Per-target flags files: `build.flags` for directories, `<name>.flags` for
  single files. Whitespace-separated, missing files are ignored.
- GCC/Clang and MSVC (`cl`, `clang-cl`) command lines. Debug builds use
  AddressSanitizer, or ThreadSanitizer with `-t`.
- Options: `-d` debug, `-s` silent, `-o` output dir, `-c` C compiler,
  `-x` C++ compiler, `-r` dry run, `-t` thread sanitizer.
- Building blocks for custom build functions: `BuildSources`,
  `build_sources_add_file()`, `build_sources_add_dir()`, `build_target()`.
- Generic building blocks for custom steps and commands: `walk_dir()`,
  `gitignore_load()`, `gitignore_matches()`, `is_text_file()`,
  `edit_file_lines()`, `changelog_version()`, `version_parse()`,
  `version_format()`, `command_add_self()`.
- `test` command runs the `.tspec` suite in `tests/` (`--tspec-runner`,
  default `strum`).
- `bootstrap` command scaffolds `src/main.c`, `README.md`, `LICENSE`,
  `CHANGELOG.md`, `.gitignore`, `.clang-format` and GitHub CI/CD workflows.
  Existing files are never overwritten.
- `release` command: bumps the version from `CHANGELOG.md` (`--bump` or
  `--version`), checks that `## Upcoming` is filled in, adds the new heading,
  updates `#define *_VERSION_*` silently and `vX.Y.Z` references after asking
  (`--force` skips the prompts), then verifies `./build` and `./build -d`.
- `coffee` command. Obviously.
- Bundles a trimmed copy of [optly](https://github.com/strongleong/optly) for
  argument parsing.
- Builds on Linux, macOS and Windows (MinGW and MSVC).
