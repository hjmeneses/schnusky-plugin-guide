# 1. Get something on screen

The goal of this chapter: your own plugin, compiled by you, showing up in OBS. Pretty comes later.

## Do you even need a plugin?

A plugin is the most powerful option and also the most work. Try the cheap ones first:

| You want to... | Try this first |
|---|---|
| Show something you can build as a web page | A Browser source |
| Automate things: change scenes, hide sources | A Lua or Python script (Tools → Scripts) |
| Control OBS from another program | obs-websocket, which comes with OBS |
| Make a one-pass visual effect | A shader with [obs-shaderfilter](https://github.com/exeldro/obs-shaderfilter) |
| Several passes, memory between frames, real-time audio, a new file format, a native panel | OK, now you need a plugin |

Several of our effects started as an obs-shaderfilter shader. It's a great way to find out if an idea looks good before you spend a week on it.

## What you need

- **Windows:** Visual Studio 2022 with "Desktop development with C++", CMake 3.28 or newer, and Git.
- **macOS:** Xcode, CMake and Git.
- **Linux:** Ubuntu 26.04 is the easy path, because it's the one OBS 33 supports.

  ```sh
  sudo apt install git build-essential cmake ninja-build pkg-config libsimde-dev
  ```

  You also need OBS itself, from the `.deb` on its [releases page](https://github.com/obsproject/obs-studio/releases). It includes the files for building plugins.

**No compiler and no wish to install one?** Push the template to GitHub and let Actions build it for you. You download a zip with the DLL inside. It's slower, but it works.

## Grab the template

The OBS team keeps [obs-plugintemplate](https://github.com/obsproject/obs-plugintemplate). It downloads OBS and its dependencies, builds for the three systems and packages everything. Don't write that yourself.

As of December 2026 it still targets OBS 31, and that causes trouble with OBS 33 (Ubuntu 24.04 is gone, the plugin folders changed). Our patch brings it up to date:

```sh
git clone https://github.com/hjmeneses/schnusky-plugin-guide
git clone https://github.com/obsproject/obs-plugintemplate my-plugin
cd my-plugin
git apply ../schnusky-plugin-guide/patches/template-obs33.patch
```

<details>
<summary>What the patch changes</summary>

- Builds against OBS 33.0.2 instead of 31.1.1.
- Installs to the new plugin folders on Windows and Linux, so OBS doesn't tag you as "Legacy".
- Makes the `.deb` ask for OBS 33 or newer, so nobody installs it on an OBS that can't load it.
- Uses the `ubuntu-26.04` and `macos-26` machines on GitHub.
- On Ubuntu, gets OBS from its official release instead of the PPA.
- Generates `manifest.json`, which is what the Plugin Manager reads.
- Fixes three small bugs in the template's scripts.
- Stops a Qt error on GitHub's Macs, and keeps the downloaded OBS out of your source package.

If `git apply` complains, the template has moved on since we wrote this. Good news, probably: check whether it already supports OBS 33 and skip the patch.
</details>

**The official template is getting there too.** At the end of December 2026 there's an open [pull request](https://github.com/obsproject/obs-plugintemplate/pull/172) that moves it to the new folders and adds `manifest.json`. It can also build a second package for OBS 32 and older (`ENABLE_BUILD_LEGACY`), which our patch doesn't do. It leaves the OBS version (31.1.1) and the GitHub machines as they were, so those you'd still change yourself. Use one or the other, not both: they change the same files.

Now open `buildspec.json` and put your own `name`, `displayName`, `author`, `website`, `email` and `bundleId`. Don't leave the email empty: the Linux package refuses to build without one.

## Put something in it

Straight from the template, the plugin only writes a line in the log. Let's give it the gradient:

```sh
cp ../schnusky-plugin-guide/examples/gradient-source/src/gradient-source.c src/
cp -r ../schnusky-plugin-guide/examples/gradient-source/data/. data/
```

In `CMakeLists.txt`, change `src/plugin-main.c` to `src/gradient-source.c`.

## Build it

| System | Configure | Build |
|---|---|---|
| Windows | `cmake --preset windows-x64` | `cmake --build --preset windows-x64` |
| macOS | `cmake --preset macos` | `cmake --build --preset macos` |
| Linux | `cmake --preset ubuntu-x86_64` | `cmake --build --preset ubuntu-x86_64` |

On Windows and macOS, the first configure takes a while because it's building a piece of OBS. Get a coffee. After that it's quick.

## Put it where OBS looks

OBS 33 wants every plugin in its own folder, like this:

```
my-plugin/
├── my-plugin.dll        (.so on Linux)
└── data/
    ├── manifest.json
    ├── locale/en-US.ini
    └── effects/...
```

And that folder goes here:

| System | Folder |
|---|---|
| Windows | `C:\ProgramData\obs-studio\plugins\` |
| Windows, portable OBS | `plugins\` inside the portable folder |
| Linux | `~/.local/share/obs-studio/plugins/` |
| macOS | `~/Library/Application Support/obs-studio/plugins/`, as a `my-plugin.plugin` bundle |

On Windows, this puts the folder together for you:

```powershell
cmake --install build_x64 --config RelWithDebInfo --prefix release
```

On Linux, the build leaves the pieces in `build_x86_64/rundir`, and you copy them:

```sh
P=~/.local/share/obs-studio/plugins/my-plugin
mkdir -p $P/data
cp build_x86_64/rundir/RelWithDebInfo/my-plugin.so $P/
cp -r build_x86_64/rundir/RelWithDebInfo/my-plugin/. $P/data/
```

**A nice trick while you're developing:** set the environment variable `OBS_PLUGINS_PATH` to a folder that has your plugin's folder inside. OBS loads it from there and you don't have to install anything.

## Use a second OBS

Please don't test in the OBS you stream with. A bad plugin can crash it, and you'll find out five minutes before going live.

On Windows, download the portable zip and unzip it anywhere. Start it with `--portable` and it keeps its own settings. In portable mode OBS ignores `ProgramData`, so your everyday plugins won't get in the way either.

## Did it work?

Open OBS and look in **+ → Gradient**. If it's not there, go to **Help → Log Files → View Current Log** and search for your plugin's name:

| The log says | What it means |
|---|---|
| Nothing at all | OBS never found it. Check the folder and the name: the folder, the file and the plugin must be called the same |
| `Module '...' not loaded` | It found it but couldn't open it. Usually a missing DLL |
| `compiled with newer libobs` | You built against a newer OBS than the one you're running |
| `Source '...' already exists! Duplicate library?` | Two plugins registered the same id. Did you copy our example and leave the id as it was? |
| `Failed to initialize module` | Your `obs_module_load` returned `false` |

---

Next: [2. Your first source](2-your-first-source.md)
