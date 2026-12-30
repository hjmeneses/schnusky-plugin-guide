# 5. Things that bit us

Real problems from real plugins, and what fixed them. Find your symptom, jump to the story.

| What you see | Go to |
|---|---|
| The Plugin Manager says "Legacy" | [The folder that moved](#the-folder-that-moved) |
| `apt` wants to remove OBS to install my plugin | [The plugin that wanted to replace OBS](#the-plugin-that-wanted-to-replace-obs) |
| It stopped compiling with OBS 33 | [Things OBS 33 took away](#things-obs-33-took-away) |
| My shader works on Windows but not on Mac or Linux | [It works on my machine](#it-works-on-my-machine) |
| I edit the shader and nothing changes | [The shader that wouldn't update](#the-shader-that-wouldnt-update) |
| The second pass does nothing | [The glow that wasn't there](#the-glow-that-wasnt-there) |
| The image changed but OBS shows the old one | [The picture that wouldn't change](#the-picture-that-wouldnt-change) |
| It crashes on OpenGL with a big effect | [Eight textures, not ten](#eight-textures-not-ten) |
| Washed-out or dark colors for some people | [Colors and transparency](#colors-and-transparency) |
| Black or missing things when I draw the scene from a filter | [Looking at the scene from inside the scene](#looking-at-the-scene-from-inside-the-scene) |
| My filter's hotkey isn't in Settings | [Hotkeys that never show up](#hotkeys-that-never-show-up) |
| Frames drop, OBS freezes | [Slow things](#slow-things) |
| Downloads fail with a TLS error | [Downloads that fail with a TLS error](#downloads-that-fail-with-a-tls-error) |
| Sound gets later and later | [The trumpet that kept falling behind](#the-trumpet-that-kept-falling-behind) |
| GitHub fails and my machine doesn't | [GitHub says no](#github-says-no) |

---

## Loading

### The folder that moved

**What happened.** OBS 33 changed where plugins live, on Windows and on Linux. The old layout still loads, but it's marked "Legacy", and OBS only promises to keep loading those until OBS 34.

```
Windows
  Before:  plugins\my-plugin\bin\64bit\my-plugin.dll
  Now:     plugins\my-plugin\my-plugin.dll

Linux, from a .deb
  Before:  /usr/lib/x86_64-linux-gnu/obs-plugins/my-plugin.so
           /usr/share/obs/obs-plugins/my-plugin/
  Now:     /usr/lib/x86_64-linux-gnu/obs-modules/plugins/my-plugin.so
           /usr/share/obs/obs-modules/plugins/my-plugin/
```

**The fix.** On Windows, put the DLL next to `data`. On Linux, change `obs-plugins` to `obs-modules/plugins`. In the template that's a few lines in `cmake/windows/helpers.cmake` and `cmake/linux/helpers.cmake`, and [our patch](../patches/template-obs33.patch) already changes them. If there's a copy in each place, OBS loads the new one and skips the old one.

OBS's own explanation is [here](https://obsproject.com/kb/legacy-plugin-developer-info).

### The plugin that wanted to replace OBS

**What happened.** OBS 32 doesn't look in the new Linux folder, so a plugin built for OBS 33 has no business being installed there. We were trying out [the pull request that brings OBS 33 to the template](https://github.com/obsproject/obs-plugintemplate/pull/172) on Ubuntu 26.04, which comes with OBS 32.1. We expected `apt` to say no. It said this:

```
Installing:
  plugintemplate-for-obs

REMOVING:
  obs-studio
```

**Why.** The package said `Breaks: obs-studio (<< 33~)`, which means "I can't be here together with an old OBS". Removing OBS is a perfectly good way to make that true, and nothing in the package said it needed OBS at all.

It's easy to miss. If you build with the OBS from the PPA, the package picks up a dependency on `obs-studio` on its own, and then `apt` does refuse.

**The fix.** Say what you need, not what you can't stand. In `cmake/linux/defaults.cmake`:

```cmake
set(CPACK_DEBIAN_PACKAGE_DEPENDS "obs-studio (>= 33~)")
```

Now `apt` stops and leaves OBS alone:

```
plugintemplate-for-obs : Depends: obs-studio (>= 33~) but 32.1.0-0ubuntu3 is to be installed
```

Our patch has it. To check your own package, run `dpkg-deb -f my-plugin.deb Depends Breaks`, and try the install with `apt-get install -s`, which only pretends.

### Things OBS 33 took away

If you're updating an older plugin, or following an older tutorial, these are gone:

| Gone | Use instead |
|---|---|
| `gs_image_file_t`, `gs_image_file_init`... | `gs_image_file_ex_t`, `gs_image_file_ex_init`... |
| `obs_frontend_add_dock` | `obs_frontend_add_dock_by_id` |
| `util/circlebuf.h` | `util/deque.h` |

`obs_properties_add_button` still works but is on its way out. Use `obs_properties_add_button2`.

One more thing: OBS refuses plugins built for a **newer** version than itself. Build against the oldest OBS you want to support.

### Two plugins, one library

**The risk.** Our [Depth Engine](https://github.com/hjmeneses/schnusky-depth-engine) carries the ONNX Runtime library, and so do other plugins. All of them live in the same process, and if two bring a file with the same name, you may end up using theirs.

**What we did.** We renamed our copy to something only we use and load it by its full path.

---

## Shaders

### It works on my machine

**What happened.** Light Trace was lovely on Windows. On Linux and Mac, the effect didn't even compile.

OBS uses Direct3D on Windows and translates your shader to OpenGL for the others. The translation is simple, and it lets things through that OpenGL then rejects. To make it worse, NVIDIA's OpenGL driver is forgiving, so testing with OpenGL on your PC may not catch it.

**What to avoid:**

| Don't | Do |
|---|---|
| `(float)i` | `float(i)` |
| `[unroll]`, `[loop]` | Leave them out |
| Variables called `input`, `output`, `sample` | Any other name |
| `vec4` (that's OpenGL's; Direct3D rejects it) | `float4` |
| `image.Sample()` in a loop whose length changes per pixel | `SampleLevel(..., 0.0)` |

**The fix.** Check every shader for both, on every push. That's why we wrote [Schnusky Plugin Tools](https://github.com/hjmeneses/schnusky-plugin-tools): it runs your shader through OBS's own translator and a strict compiler, without opening OBS.

### The shader that wouldn't update

**What happened.** You edit the `.effect`, remove the filter, add it again... and it's the old one.

**Why.** `gs_effect_create_from_file` remembers every file it has loaded until OBS closes.

**The fix.** While you're developing, or if your plugin reloads effects live, read the file yourself:

```c
char *text = os_quick_read_utf8_file(path);
effect = text ? gs_effect_create(text, path, &errors) : NULL;
bfree(text);
```

### The glow that wasn't there

**What happened.** Markdown FX had a glow with three passes, and it didn't glow. In Live Glass, a blur worked sideways but not up and down. Same bug, a few weeks apart.

**Why.** When a technique ends, OBS forgets all the values you gave the effect. The first pass had its numbers. The second got zeros.

**The fix.** Set every value again before each technique, even the ones that didn't change. A small `set_params()` function that you call every time is the easy way.

### The picture that wouldn't change

**What happened.** [SVG Vector](https://github.com/hjmeneses/svg-vector) noticed that you'd saved the file, read it again, drew it again... and OBS kept showing the old one. No error anywhere.

**Why.** The texture was created as static. On Direct3D, updating a static texture does nothing, and it doesn't complain.

**The fix.** If you're going to write to it again, create it with `GS_DYNAMIC`.

### Eight textures, not ten

**What happened.** One of our effects read ten textures in one pass. OBS has room for eight. It wrote past the end of the list, and on OpenGL it crashed.

**The fix.** Eight at most per pass. If you need more, split the pass or pack two images into one.

---

## Colors and transparency

This is the chapter's final boss. You can go months without knowing you have this bug, because your own setup looks fine.

### Washed out on a 10-bit canvas

**What happened.** Somebody picks P010 in Settings → Advanced → Color Format, and suddenly your source looks pale. It hit seven of our plugins.

**Why.** On a normal canvas, OBS stores colors the way your monitor expects them. On a 10-bit one, it stores "linear light", the actual amount of light. If your shader returns ready-made monitor colors, nobody converts them.

**The fix, option one.** Work in linear light and let the GPU convert when it needs to. It's what [`gradient-source`](../examples/gradient-source/src/gradient-source.c) does, and it comes out right on both:

```c
vec4_from_rgba_srgb(&g->color_a, color);   // color picker → linear
gs_enable_framebuffer_srgb(true);          // linear → whatever the canvas wants
```

**Option two.** If your shader is already written the other way, and rewriting it would change how it looks, draw it into a normal 8-bit texture first and copy that to the canvas. We have a small header for that, [`canvas-color.h`](https://github.com/hjmeneses/psx-fire/blob/main/src/canvas-color.h). Take it.

### Dark 10-bit videos

**What happened.** The reverse. Our lens flare filter made 10-bit and HDR videos come out dark.

**Why.** OBS hands you those videos in linear light, and our filter expected monitor colors.

**The fix.** Ask OBS to convert before you take the picture. We keep that in [`source-color.h`](https://github.com/hjmeneses/schnusky-loupe/blob/main/src/source-color.h). A filter that asks for the color space the way OBS's own filters do, like [`vignette-filter`](../examples/vignette-filter/src/vignette-filter.c), shouldn't need it.

### Transparency that goes wrong only sometimes

**What happened.** The soft edges of [PSX Fire](https://github.com/hjmeneses/psx-fire)'s flames looked wrong on an HDR canvas. In Markdown FX, each layer erased the ones below it.

**Why.** On HDR, OBS calls your source with blending turned off. We were assuming it was on.

**The fix.** Don't assume. Ask for the blending you need and put it back when you're done:

```c
gs_blend_state_push();
gs_enable_blending(true);
gs_blend_function_separate(GS_BLEND_SRCALPHA, GS_BLEND_INVSRCALPHA, GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
// draw
gs_blend_state_pop();
```

**How to catch all three.** Before a release, look at your plugin on NV12, on P010 with Rec. 709, and on P010 with Rec. 2100 (PQ). Use something half-transparent, and put another filter on top. Ten minutes.

---

## Looking at the scene from inside the scene

**What happened.** [Live Glass](https://github.com/hjmeneses/live-glass) bends whatever is behind it, so it needs a picture of the scene without itself. We took that picture while drawing the source. Cue the parade: the glass showed up inside its own background, nested scenes lost it, and one day everything after it vanished from the stream while the screenshots looked perfect.

**Why.** You were asking OBS to draw the scene while it was in the middle of drawing that scene. Some of the textures it reuses were already open.

**The fix.** Take the picture earlier, in `video_tick`, which runs before drawing starts. Go through the scene's items one by one and skip your own. And when the filter is turned off, don't take it at all. We were doing that too, on every frame, for nobody.

---

## Hotkeys that never show up

**What happened.** [Schnusky Loupe](https://github.com/hjmeneses/schnusky-loupe) registered its hotkeys, everything looked fine, and they never appeared in Settings.

**Why.** OBS treats filters as private sources, and private sources can't have hotkeys. The function returns "invalid" and says nothing.

**The fix.** Register them on the source your filter is attached to. OBS tells you which one in `filter_add`:

```c
static void my_filter_add(void *data, obs_source_t *parent)
{
	struct my_filter *f = data;
	f->hotkey = obs_hotkey_register_source(parent, "MyFilter.Toggle", obs_module_text("Toggle"), on_toggle, f);
}

static void my_filter_remove(void *data, obs_source_t *parent)
{
	UNUSED_PARAMETER(parent);
	struct my_filter *f = data;
	obs_hotkey_unregister(f->hotkey);
}
```

---

## Slow things

OBS has a few milliseconds to make each frame. At 60 fps it's about 16, shared among everybody. The usual suspects:

**Doing work nobody sees.** The cheapest optimization is not doing things. Slider at zero? Skip the pass. Source hidden? Free its textures. Markdown FX was doing 182 texture reads for every pixel, for glows that were switched off.

**Heavy work on the video thread.** SVG Vector used to draw the SVG right there. In our test with a complicated file, it dropped 65 of 156 frames. We moved it to a worker thread that leaves the result ready and lets the next frame pick it up. Zero dropped.

**Old requests piling up.** When someone drags a slider, you get dozens of changes. Number them, and have the worker skip everything but the last one.

**Huge images.** Someone will put a 6K photo under your filter. Our bokeh in [Schnusky FX](https://github.com/hjmeneses/schnusky-fx) went down to 18 fps with one. Now it has a "processing resolution" setting, and at 1080p it's back to 30.

**Speed × time.** Not slow, but close family. If your animation is `time * speed`, it jumps every time someone moves the speed slider. Keep a running total instead: `phase += speed * seconds`.

**How do I know?** OBS's Stats dock shows the average time to render a frame. To time a single pass there's `gs_timer`. Measure before and after, or you're guessing.

---

## Downloads that fail with a TLS error

**What happened.** Shader Dock downloads its list of effects. With Qt's network classes, all we got was "TLS initialization failed".

**Why.** OBS 33 doesn't ship the piece Qt needs for secure connections.

**The fix.** We moved to libcurl, which comes with OBS on Windows and with the system on Mac and Linux. Run it on its own thread, and make sure it stops quickly if OBS closes.

---

## The trumpet that kept falling behind

**What happened.** We wanted a 1960s superhero-style transition with a two-second trumpet. The first time, great. The second time, **all** of OBS's audio was a second late. It got worse with every play, and it stayed that way until we restarted.

**Why.** This one isn't in your plugin. In OBS 33.0.3, replaying a very short clip in a Media Source made its clock drift a little each time. OBS answers late audio by waiting longer, for everyone, and doesn't go back.

**How to spot it.** Look for `adding ... milliseconds of audio buffering` in the log. The source's name is on that line.

**What helped us.** Alternating between two ways of writing the same path (with and without `./`), so OBS thinks it's a new file and starts its clock over. Ugly. Works.

If you report something like this to OBS, write it yourself, in your own words, with the steps and the log. They [ask for human-written reports](https://github.com/obsproject/obs-studio/blob/master/CONTRIBUTING.md#aimachine-learning-policy).

---

## Small ones, still annoying

- **Sources in other scenes may be empty.** OBS unloads things like images while they're hidden. If you need a picture of one, call `obs_source_inc_showing` first and `obs_source_dec_showing` when you're done, and give it time to load.
- **Groups are scenes too.** `obs_enum_scenes` gives you both. If you only want scenes, skip the ones where `obs_source_is_group` says yes.
- **A render callback can run more than once per frame.** Someone with a vertical canvas has two video outputs, and `obs_add_main_render_callback` calls you for each one.
- **Files get replaced while you watch them.** If you reload when a file changes, wait until it stops growing, and keep showing the old one until the new one is ready. That's how Animated Image avoids the flicker.
- **A list with a fixed size will be outgrown.** We added a fifth slider to an array of four. The editor crashed when it opened.

---

## Qt, being Qt

- **A crash when opening our font picker.** We used `-1` as the id for the "All" button. For `QButtonGroup`, `-1` means "pick one for me", so asking for button `-1` gave us nothing, and we used that nothing.
- **Every color was off by one.** The style sheet had `%2`, `%3` and so on, but no `%1`. `QString::arg` fills them in order from the lowest one it finds. Replace the placeholders by name instead.
- **A button that said "Yes" in Spanish OBS.** OBS doesn't translate Qt's standard buttons. Set the text yourself.
- **Emoji came out as boxes on Windows.** Windows uses 16-bit characters, and most emoji don't fit in one. Watch out for libraries that cut text through `std::wstring`.

---

## GitHub says no

Your machine builds it. GitHub doesn't. Our greatest hits:

| What you see | What's going on | The fix |
|---|---|---|
| `exit 126`, or `command not found` in the format check | You copied the template on Windows, and the scripts lost their "executable" mark. The links in `build-aux` turned into plain files | `git update-index --chmod=+x <script>` for each one. Better: clone the template instead of copying files |
| `no newline at end of file` | Mac treats warnings as errors | End every file with an empty line |
| Mac complains about 64-bit to 32-bit conversions | Same strictness. `size_t` into an `int`, for example | Say it out loud: `(int)count` |
| Mac fails with `conflicting deployment targets`, using Qt | Qt's `moc` trips over newer Xcode versions | `AUTOMOC_COMPILER_PREDEFINES OFF`. It's in our patch |
| The release has no `.deb` | You build on Ubuntu 26.04, but `push.yaml` is looking for files from 24.04 | Change both. It's in our patch |
| The `.deb` doesn't build at all | Empty `email` in `buildspec.json` | Fill it in |
| Your images or folders aren't in the repo | The template's `.gitignore` ignores everything that isn't on its list | Add `!/images`, `!/docs` and so on |
| The format check fails on code that looks fine | Every `clang-format` version has its own opinions | Use the same version as the template: 19 |
| It reformats a library you included | It's checking other people's code too | Exclude `third_party` from the check |
| The Mac job says *cancelled* and no step failed | GitHub ran out of Macs | Run it again. It isn't you |

---

Next: [6. Testing without going crazy](6-testing.md)
