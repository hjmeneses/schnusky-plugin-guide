# 4. Docks

A dock is your own panel inside the OBS window. It's written in C++ with Qt, the same toolkit OBS uses. Follow along with [`scene-timer-dock.cpp`](../examples/scene-timer-dock/src/scene-timer-dock.cpp).

## Turn on Qt

In the template, set these two to `true` in `CMakePresets.json`:

```json
"ENABLE_FRONTEND_API": true,
"ENABLE_QT": true
```

## Add the panel

```cpp
auto *window = static_cast<QMainWindow *>(obs_frontend_get_main_window());
auto *timer = new SceneTimer(window);
obs_frontend_add_dock_by_id("guide-scene-timer", obs_module_text("SceneTimer"), timer);
```

You give OBS a normal Qt widget, and it takes care of the frame, the Docks menu entry and remembering where people put it. That memory goes by the id, so don't change it later. The title is free to change: ours went from "Shader Dock" to "Effects", and since the id stayed the same, OBS kept it where people had it.

New docks start hidden. Look in the **Docks** menu before you decide it's broken.

## Listen to OBS

```cpp
obs_frontend_add_event_callback(onEvent, this);
```

OBS tells you when the scene changes, the stream starts, the theme changes and so on. Remove the callback in your destructor. If you don't, OBS will call an object that's gone.

## What we learned from our docks

**Style sheets beat `setFont()`.** OBS themes are Qt style sheets, so `setFont` gets ignored. It happened to us while writing this example: the clock was supposed to be big. Use `setStyleSheet("font-size: 24pt;")`.

**Take the colors from the theme.** People use light themes, dark themes and strange ones. Read them from the widget's palette, and rebuild your style when `OBS_FRONTEND_EVENT_THEME_CHANGED` arrives.

**Build the heavy stuff when it's first opened.** The editor in [Markdown FX](https://github.com/hjmeneses/markdown-fx) added over half a second to OBS's startup, even for people who had it closed. Now we add an empty box and build the editor the first time it's shown. Load time went from 1.3 s to 0.6 s.
(Then a button that looked for the editor by name stopped working, because the editor didn't exist yet. There's always a second part.)

**Never make OBS wait for you.** The panel lives on the same thread as the whole OBS window. If you read 300 MB of files there, all of OBS freezes. Do it on another thread and come back with the result. Our [plugin manager](https://github.com/hjmeneses/schnusky-plugin-manager) learned that one.

**Don't read the GPU from the panel.** [Shader Dock](https://github.com/hjmeneses/shader-dock) shows a small preview of the source. At first the dock grabbed it itself, and dragging could hold up the video. Now the video thread takes the picture and the dock picks it up two frames later. Nobody notices two frames. Everybody notices a stutter.

**Don't animate the video with a Qt timer.** A 16 ms timer doesn't march in step with the frames, so the movement came out jerky. We measured a dot crossing the screen: it moved between 0 and 50 pixels per frame. Moving that step to the video thread left it between 25.5 and 27.

**The internet: don't use Qt for it.** [Here's why.](5-things-that-bit-us.md#downloads-that-fail-with-a-tls-error)

**Ask "do they all go through here?"** Filters don't show up in the general "a source changed" signal, so our dock missed changes made elsewhere. You have to connect to each filter's own `update` signal.

---

Next: [5. Things that bit us](5-things-that-bit-us.md)
