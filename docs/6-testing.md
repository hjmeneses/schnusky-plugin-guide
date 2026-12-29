# 6. Testing without going crazy

Opening OBS, adding the source, clicking around and closing it again gets old by the third time. This is the order that works for us, from fastest to slowest. Catch things as early as you can.

## 1. Check the shaders without opening OBS

Seconds instead of minutes. [Schnusky Plugin Tools](https://github.com/hjmeneses/schnusky-plugin-tools) compiles every shader in your repo for Windows and for Mac/Linux:

```powershell
check-shader.ps1 C:\src\my-plugin
```

It gives you the error with the line in **your** file. Windows and PowerShell 7 only, for now.

## 2. Test the math without OBS

If your plugin reads files or processes sound, keep that part in its own files, with nothing from OBS in them. Then you can test it with a tiny program.

[Natural Pitch](https://github.com/hjmeneses/schnusky-natural-pitch) runs its whole voice engine like that: we feed it a sound with a known note and check the note that comes out. [Animated Image](https://github.com/hjmeneses/schnusky-animated-image) feeds its decoder broken files on purpose, because sooner or later somebody will open one.

## 3. A real OBS, without the window

OBS's engine can run with no window at all. That's what [`tests/smoke.c`](../tests/smoke.c) does here: it loads the examples, draws them, and looks at the pixels.

```sh
cmake -S examples -B build -G Ninja && cmake --build build
xvfb-run -a ctest --test-dir build --output-on-failure
```

```
ok    gradient: left edge is the start color
ok    gradient: the swap button swaps the colors
ok    vignette: corners are darker and still opaque
ok    smooth gain: the change is a ramp, not a click
ok    no memory leaks
```

It's one file of C. Copy it and change what it checks.

**A test you've never seen fail isn't a test.** Break the shader on purpose once and make sure it complains.

## 4. The portable OBS

Now with your own eyes, in the [second OBS](1-get-something-on-screen.md#use-a-second-obs). Our list:

- [ ] Is this really the DLL I just built? (It's very easy to chase a bug in yesterday's file. Print the version in the log.)
- [ ] Add it, remove it, add it again, duplicate it.
- [ ] Close OBS and open it again. Did the settings stay?
- [ ] Put it in a group and in a nested scene. Crop it, scale it, rotate it.
- [ ] Put it on something half-transparent, with another filter on top.
- [ ] Hide it. Is it still using the GPU?
- [ ] Try P010, with Rec. 709 and with Rec. 2100 (PQ). [Why](5-things-that-bit-us.md#colors-and-transparency).
- [ ] Close OBS. Does it close by itself, and quickly? Does the log say `Number of memory leaks: 0`?

## 5. Linux from Windows

You don't need another computer. WSL runs Ubuntu 26.04 with OBS 33, window and all. Plugin Tools has a script that takes the package GitHub just built, installs it there, checks that it loads, draws and closes, and measures leaks.

If that's how you tested, say "tested on WSL". It isn't the same as a real Linux machine with its own graphics driver.

## 6. Mac

We don't have one. GitHub compiles it for us, and that catches a lot, but compiling isn't working. So our READMEs say it plainly: it builds, nobody has run it.

We looked into running macOS in a virtual machine. For graphics it's a dead end: there's no real GPU in there.

## Let the computer remember

Every time something bites us, we write a rule so it can't bite twice. Ours live in a `.gates.json` in each repo, and they block the `git push`:

```json
{
  "forbid": [
    {
      "pattern": "obs_hotkey_register_source\\s*\\(\\s*(context|source)\\b",
      "paths": ["src"],
      "why": "filters can't have hotkeys: register them on the parent, in filter_add"
    }
  ]
}
```

You'll forget. The rule won't.

---

Next: [7. Shipping it](7-shipping-it.md)
