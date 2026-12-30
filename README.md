# Schnusky Plugin Guide

**How to make plugins for OBS Studio, told by people who broke them first.**

We've built about twenty OBS plugins: glass effects, voice filters, animated titles, docks, a PlayStation fire. Every one of them taught us something the hard way. This guide is what we wish somebody had told us before we started: how to get a plugin running, and what to do when it doesn't.

It isn't a reference manual. OBS already has [one](https://docs.obsproject.com/), and you'll want it open in another tab. This is the friend sitting next to you saying "oh yeah, that one got me too".

<img src="images/examples.png" alt="OBS Studio with the example plugins running: a purple to orange gradient source with a vignette filter, and a small Scene Timer dock" width="820">

<sub>Three of the examples in this repo running in OBS 33: a source, a filter and a dock.</sub>

## Where to start

| | |
|---|---|
| **Never made a plugin?** | [1. Get something on screen](docs/1-get-something-on-screen.md), then follow the numbers |
| **Something's broken right now?** | [5. Things that bit us](docs/5-things-that-bit-us.md) starts with a list of symptoms |
| **It works, now you want to share it?** | [7. Shipping it](docs/7-shipping-it.md) |

1. [Get something on screen](docs/1-get-something-on-screen.md): do you even need a plugin, setup, first build
2. [Your first source](docs/2-your-first-source.md): the parts every plugin has
3. [Filters](docs/3-filters.md): change video, change sound
4. [Docks](docs/4-docks.md): your own panel inside OBS
5. [Things that bit us](docs/5-things-that-bit-us.md): the problems, and how we fixed them
6. [Testing without going crazy](docs/6-testing.md)
7. [Shipping it](docs/7-shipping-it.md): GitHub builds, releases, names, the OBS forum

## If you only read one thing

1. **Start from the [official template](https://github.com/obsproject/obs-plugintemplate).** It's a little behind OBS 33, so we made [a patch](patches/template-obs33.patch).
2. **Test in a second, portable OBS.** Never in the one you stream with.
3. **When something is weird, read the log first.** Help → Log Files → View Current Log.
4. **Check your shaders for OpenGL too.** Working on your Windows machine says nothing about Mac and Linux.
5. **The audio callback is sacred.** No memory allocation, no locks, no files, no logging.
6. **Don't do slow work on the UI thread or the video thread.** Everybody sees it when you do.
7. **Say what you tested and what you didn't.** People forgive "untested on Mac". They don't forgive finding out.

## The examples

Small on purpose, so you can read each one in a sitting. Copy them, break them, build on them.

| Example | What it does | Read along |
|---|---|---|
| [`gradient-source`](examples/gradient-source) | A two-color gradient, drawn on the GPU | [Chapter 2](docs/2-your-first-source.md) |
| [`vignette-filter`](examples/vignette-filter) | Darkens the edges of any source | [Chapter 3](docs/3-filters.md) |
| [`smooth-gain-filter`](examples/smooth-gain-filter) | Volume control that doesn't click | [Chapter 3](docs/3-filters.md#sound) |
| [`scene-timer-dock`](examples/scene-timer-dock) | How long the current scene has been live | [Chapter 4](docs/4-docks.md) |

On Ubuntu 26.04 with OBS 33 installed you can build them all in one go:

```sh
sudo apt install build-essential cmake ninja-build pkg-config qt6-base-dev libsimde-dev libx11-dev
cmake -S examples -B build -G Ninja
cmake --build build
OBS_PLUGINS_PATH="$PWD/build/out" obs
```

On Windows and macOS, drop the one you want into the template. [Chapter 1](docs/1-get-something-on-screen.md) shows how.

## What's been tested

- **Examples:** built and run in OBS 33.0.3 on Ubuntu 26.04, with a [smoke test](tests/smoke.c) that checks the pixels, the sound and the memory. They have not been run on Windows or macOS.
- **Template patch:** built from start to finish on Ubuntu 26.04. With its `.deb`, the gradient example loads and draws in OBS 33.0.2, and `apt` refuses to install it on OBS 32.1. The Windows and macOS changes are the ones our own plugins use in their GitHub builds.
- **The stories:** they come from the commit history of [our plugins](https://github.com/hjmeneses), and one from trying out a change to the official template. Each one links to where it happened.

Everything here is about OBS 33. OBS moves, so if something no longer matches, [open an issue](../../issues).

## How this was made

I build these plugins with my coding companion, Claude (Anthropic), and this guide too: Claude wrote the text and the examples from our plugins' history and ran the tests above. If you plan to publish on the OBS forum, read [what they ask about AI](docs/7-shipping-it.md#the-obs-forum) first.

This is a third-party guide. It isn't affiliated with or endorsed by the OBS Project.

## License

GPL-2.0-or-later, like OBS Studio and its plugin template.
