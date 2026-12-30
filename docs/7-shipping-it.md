# 7. Shipping it

It works, and you want other people to have it. Most of this is already done for you.

## Let GitHub build it

The template comes with GitHub Actions. Push to `main` and it builds for Windows, macOS and Ubuntu. The files show up on the run's page, under Artifacts.

If it fails there and not on your machine, you're in good company: [GitHub says no](5-things-that-bit-us.md#github-says-no).

## Make a release

1. Change `version` in `buildspec.json`.
2. Commit, push, and wait for the green check.
3. Tag it with the same number, no `v` in front:

   ```sh
   git tag 1.0.0
   git push origin 1.0.0
   ```

GitHub creates a **draft** release with a `.zip` for Windows, a `.pkg` for macOS and a `.deb` for Ubuntu. Read it, check that nothing's missing, and publish it.

Look at that last part twice. We once had drafts with no `.deb`, and nothing had failed.

Open the Windows `.zip` too. The first thing inside should be a folder called `my-plugin`, with the DLL and `data` in it. If the DLL is loose at the top, whoever unzips it into `plugins` ends up with a plugin OBS can't find.

## Telling people how to install it

Assume they've never installed a plugin. This is what we put in every README:

> - **Windows:** with OBS closed, unzip the `.zip` into `C:\ProgramData\obs-studio\plugins`.
> - **Ubuntu:** `sudo apt install ./my-plugin-<version>-x86_64-linux-gnu.deb` (needs OBS 33 or newer)
> - **macOS:** install the `.pkg`.

Three things people will ask:

- **"Windows doesn't let me delete the old version."** If an installer put it there as administrator, a normal user can add files but not remove them. They need administrator permission.
- **"`apt` says it depends on `obs-studio (>= 33~)`."** Their OBS is too old, and `apt` is doing them a favor. Ubuntu 26.04 comes with OBS 32.1. They can get OBS 33 from the OBS team's PPA, `ppa:obsproject/obs-studio`. [Why we ask for it](5-things-that-bit-us.md#the-plugin-that-wanted-to-replace-obs).
- **"I installed the `.deb` and it isn't there."** It installs under `/usr`, but the OBS `.deb` from GitHub lives in `/usr/local` and doesn't look in `/usr`. The [Squircle README](https://github.com/hjmeneses/schnusky-squircle#macos-and-linux) shows the workaround.

## manifest.json

It's what the Plugin Manager shows: name, version, links. Our patch makes it from `buildspec.json`, so the version never disagrees with itself. The only thing to fill in is the description, in `cmake/manifest.json.in`.

## The license

Your plugin links with OBS, and OBS is GPL. In the OBS team's view that means yours has to be GPL-compatible too, with the source available. The template already comes with GPL-2.0.

Check the license of every library you add. Some very common ones don't mix with GPL version 2. Apache-2.0 is the classic: it only fits with version 3. We're not lawyers, so if there's money involved, ask one.

## The name

OBS doesn't want people to think your plugin is official. [Their rules](https://obsproject.com/forum/threads/forum-resource-and-ip-policy.195980/) apply even if you never post it on their forum:

| Name | |
|---|---|
| OBS CoolPlugin | No |
| CoolPlugin for OBS | Maybe. They decide case by case |
| Maria's CoolPlugin | Yes |

They'd also rather you didn't start your repo's name with `obs-`, and the OBS logo is off limits for your icon. We ended up renaming several repos. Choose well the first time and save yourself the trouble.

## The OBS forum

It's where most people look for plugins. Before you post there:

- A person reviews every submission, and they can say no.
- Say what it does, how to use it and where to report problems. Add screenshots.
- **If you used AI for any of it, say so:** what you used and how. They may turn down something written mostly by AI even if you say it, and hiding it is worse.

Read [the full policy](https://obsproject.com/forum/threads/forum-resource-and-ip-policy.195980/) before you post, because it changes. Not everything has to go there, either. A GitHub repo with a good README is a perfectly good home.

## Be straight with people

The line we like best in our READMEs isn't about features. It's this one:

> **Status:** version 0.1.2, built for OBS 33. Tested on Windows and on Ubuntu 26.04 (WSL). The macOS package is built from the same code but untested.

People know what they're getting, and somebody with a Mac may even write to tell you how it went.

---

That's it. Go make something weird. And when it bites you, [tell us](../../../issues), so we can add it to the list.
