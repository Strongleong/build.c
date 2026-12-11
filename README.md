# build.c

Crappy self-conained C/C++ build system that I build myself in C99

For better one use [nob.h](https://github.com/tsoding/nob.h) by @Tsoding

[![.github/workflows/ci.yml](https://github.com/Strongleong/build.c/actions/workflows/ci.yml/badge.svg)](https://github.com/Strongleong/build.c/actions/workflows/ci.yml)

[![.github/workflows/cd.yml](https://github.com/Strongleong/build.c/actions/workflows/cd.yml/badge.svg)](https://github.com/Strongleong/build.c/actions/workflows/cd.yml)

## How to use

Just copy it to your project and use it.

```
wget https://github.com/Strongleong/build.c/raw/refs/heads/master/build.c
cc build.c -o build
./build
```

This is it.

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
build_dir(&options, "src", "app");       // whole src/ -> one binary
build_children(&options, "examples");    // every file or dir in examples/ -> its own binary
build_file(&options, "tools/foo.c");     // one file -> one binary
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

## Bootstrap

`build` have `bootstrap` command that auto-creates shit like readme, license and stuff.
It also creates ci/cd github workflows files and clang-format settings that I particularly like.

```
./build bootstrap
```

CI builds and runs tests with [strum](https://github.com/Strongleong/strum) on every push.
CD makes a github release when you push a `vX.Y.Z` tag (or when you start it by hand, then it takes the latest tag).

If you don't like how it scaffolds my general c project template the you can go fuck yourself asshole!

## Release

```
./build release --bump patch    # or minor, or major
./build release --version 1.2.3
```

It takes the current version from the first `## vX.Y.Z` in `CHANGELOG.md` and checks that `## Upcoming` actually has something in it (`### Section` with `- items` under it).
Then it puts `## vX.Y.Z` right under `## Upcoming`, bumps every `#define WHATEVER_VERSION_MAJOR/MINOR/PATCH` and asks you about every `vX.Y.Z` it finds in the project.
After that it runs `./build` and `./build -d` to check you didn't break shit, and tells you what to commit, tag and push.

`--force` says yes to everything. `./build -r release ...` shows what it would do without touching anything.
Stuff from `.gitignore` and `build_release_skip` (top of `build.c`) is left alone.

## Tests

`./build test` runs `tests/` with [strum](https://github.com/Strongleong/strum) v1.4.0 or newer.
On Windows run it from Git Bash with a `cc` on `PATH`, and clone with symlinks on: the test folders link to `build.c` (Developer Mode, then `git config --global core.symlinks true` before cloning).
