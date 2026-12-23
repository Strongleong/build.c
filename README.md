# build.c

Crappy self-conained C/C++ build system that I build myself in C99

For better one use [nob.h](https://github.com/tsoding/nob.h) by @Tsoding

[![CI](https://github.com/Strongleong/build.c/actions/workflows/ci.yml/badge.svg)](https://github.com/Strongleong/build.c/actions/workflows/ci.yml) [![CD](https://github.com/Strongleong/build.c/actions/workflows/cd.yml/badge.svg)](https://github.com/Strongleong/build.c/actions/workflows/cd.yml)

## Table of Contents

- [How to use](#how-to-use)
- [How to configure](#how-to-configure)
- [Your own recipes](#your-own-recipes)
- [Bootstrap](#bootstrap)
- [Updating the contents](#updating-the-contents)
- [Release](#release)
- [Tests](#tests)
- [Related projects](#related-projects)

## How to use

This project uses [build.c](https://github.com/Strongleong/build.c) to build itself. Copy the file into your project.

```console
wget https://github.com/Strongleong/build.c/raw/refs/heads/master/build.c
```

```console
cc -o build build.c
./build --help
```

Run `./build bootstrap` in a new project. Run `./build` to compile it.

## How to configure

```
vscode build.c
```

Or whatever text editor you use asshole. Just open it and change the fucking code, it yours now.

You can just call `./build` when you done, it will recompile yourself
Search for CHANGEME strings insidue `build.c` to find places where you can change some stuff.

You can figure out the rest by yourself, smart boy

What? You thing there is too much shit in here that you do not want? Bitch just delete it.

## Your own recipes

Targets live in `main()`:

```c
if (is_fs("src", FS_DIR)) {
  build_dir(&options, "src");            // whole src/ -> out/<project folder>
}

build_children(&options, "examples");    // every file or dir in examples/ -> its own binary
// build_file(&options, "tools/foo.c");  // one file -> one binary
```

Extra compiler flags go to `build.flags` (or `foo.flags` for `foo.c`) next to the sources, or right into the call with `.flags = ...`.

Not enough? Write your own function you lazy asshole sniffer:

```c
static bool build_game(const BuildOptions *options) {
  BuildSources sources = {0};

  if (!build_sources_add_dir(&sources, "src/engine") ||
      !build_sources_add_file(&sources, "src/game.c")) {
    return false;
  }

  return build_target(options, "game" EXE_SUFFIX, &sources, (const char *const[]){"-lm", NULL}, NULL);
}
```

And call it from `main()` with the rest of them. There are more building blocks (`walk_dir`, `edit_file_lines`, `run_command` and stuff), they are listed at the top of `build.c`.

Add custom commands and flag in `main()` using embeded [Optly](https://github.com/Strongleong/Optly) library.

## Bootstrap

`build` have `bootstrap` command that auto-creates shit like readme, license and stuff.
It also creates ci/cd github workflows files and clang-format settings that I particularly like.

```console
./build bootstrap                        # C program, use the directory name
./build bootstrap -n mylib -l -g octo    # single-header library, github.com/octo/mylib
```

In the second example, `-l` (`--stblib`) adds `mylib.h` and a usage example in `src/main.c`.
The library name goes into C identifiers, so use letters, digits and underscores and don't start with a digit.
`-g` (`--github`) sets the owner in the README badges. By default it's the owner of the GitHub remote `origin`, then your system user name.

Both templates build and run the same way. This example uses a folder named `shredder`.

```console
./build
./out/shredder
./build test
```

`build_dir(&options, "src")` takes the executable name from the current folder, even if you passed `--name` to `bootstrap`.
Use `build_dir(&options, "src", "app")` for a fixed name. Windows adds `.exe`.
The starter [Strum](https://github.com/Strongleong/Strum) test in `tests/hello/test.tspec` compiles
`src/main.c` with `cc` and checks that it prints `Hello, World!`. Replace it when you change the program.

Bootstrap skips existing files. If you already have a `src/main.c`, it skips the hello test too.
Use `./build -r bootstrap` to see what it would write.

CI builds and runs tests on pushes and pull requests to `master`.
Both templates use the same workflows. `bootstrap` sets `jobs.ci.with.source`
in `.github/workflows/cd.yml` for you.

- `source: ''` publishes the Linux, macOS and Windows (MSVC) executables
  built by CI. The recipe should produce `out/<repository name>` (`.exe` on
  Windows). After downloading on Linux or macOS, run `chmod +x <file>`.
- `bootstrap -l -n mylib` sets `source: 'mylib.h'`. CD publishes the header
  and a `.tar.gz` with the header, README, license, changelog and `examples/`.
  If there is no `examples/`, it takes the starter example in `src/main.c`
  when present. This repository sets `source: 'build.c'`.

Both include `SHA256SUMS`. Download it alongside the files and run
`sha256sum --check --ignore-missing SHA256SUMS`. GitHub's automatic source
archives still contain the full project, including tests.

If you don't like how it scaffolds my general c project template the you can go fuck yourself asshole!

## Updating the contents

Added a section? Run `./build toc`. It updates the list under `## Table of Contents`
or puts one before the first section. `./build -r toc` leaves the file alone.

Use `##` for sections and `###` for subsections. Headings above the list and inside
fenced code blocks are ignored. Stick to plain Markdown headings.

## Release

```
./build release --bump patch    # or minor, or major
./build release --version 1.2.3
```

It takes the current version from the first `## vX.Y.Z` in `CHANGELOG.md` and checks that `## Upcoming` actually has something in it (`### Section` with `- items` under it).
Then it puts `## vX.Y.Z` right under `## Upcoming`, bumps every `#define WHATEVER_VERSION_MAJOR/MINOR/PATCH` and asks you about every `vX.Y.Z` it finds in the project.
Stuff from `.gitignore` and `build_release_skip` (top of `build.c`) is left alone.

Then it runs `./build`, `./build -d` and `./build test`, in that order.
You only see the output of a failed check unless you pass `--show-output`.

If all three pass, it asks once before running these commands.

```
git add .
git commit -am 'chore: version bumped to vX.Y.Z'
git tag -a vX.Y.Z -m 'Release version vX.Y.Z'
git push --atomic origin master tag vX.Y.Z
```

Enter means yes. Answer `n` to keep the edits without running Git.
`-f` / `--force` skips **all** prompts, including the push. Check `git status` first, as this commits unrelated changes too.
`./build -r release -b patch` previews the edits and commands without running them.

The push updates `master` and the new tag together. If the remote rejects
either update, both stay local. Other local tags stay put.

Pushing a `vX.Y.Z` tag starts CD. It runs CI on the tagged commit before
publishing the matching changelog entry and files. When the branch and
tag land together, the branch workflow skips its build and test jobs.

To publish an existing tag manually, open **Actions → CD → Run workflow**
and enter the tag, including the `v`. The same checks run before publication.

## Tests

`./build test` runs `tests/` with [strum](https://github.com/Strongleong/strum) v1.4.0 or newer.
Pass `./build test -t /path/to/runner` to use another runner.
On Windows run it from Git Bash with a `cc` on `PATH`, and clone with symlinks on: the test folders link to `build.c` (Developer Mode, then `git config --global core.symlinks true` before cloning).

## Related projects

- [Optly](https://github.com/Strongleong/Optly) — Command-line argument parsing in C.
- [Strum](https://github.com/Strongleong/Strum) — Run command-line tests from `.tspec` files.
- [logcie](https://github.com/Strongleong/logcie) — Single-header logging with custom sinks.
