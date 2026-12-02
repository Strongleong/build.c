# build.c

Crappy self-conained C/C++ build system that I build myself in C99

For better one use [nob.h](https://github.com/tsoding/nob.h) by @Tsoding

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

## Bootstrap

`build` have `bootstrap` command that auto-creates shit like readme, license and stuff.
It also creates github workflows files and clangd settings that I particularly like.

If you don't like how it scaffolds my general c project template the you can go fuck yourself asshole!
