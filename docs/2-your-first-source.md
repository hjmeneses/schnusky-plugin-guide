# 2. Your first source

A "source" is anything you add with the **+** button. Follow along with [`gradient-source.c`](../examples/gradient-source/src/gradient-source.c). It's one file.

## The front door

Every plugin needs these:

```c
OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("gradient-source", "en-US")

bool obs_module_load(void)
{
	obs_register_source(&gradient_source);
	return true;
}
```

The first two lines are the "hi, I'm a plugin" handshake. Then OBS calls `obs_module_load` once when it starts, and that's where you say what you bring.

Do as little as possible in there. OBS waits for you before it opens, and so does the person staring at the splash screen.

## The list of answers

A source is a struct full of functions. OBS calls them when it needs something:

```c
static struct obs_source_info gradient_source = {
	.id = "guide_gradient_source",
	.type = OBS_SOURCE_TYPE_INPUT,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW | OBS_SOURCE_SRGB,
	.get_name = gradient_get_name,
	.create = gradient_create,
	.destroy = gradient_destroy,
	.update = gradient_update,
	...
```

| OBS asks | You answer in |
|---|---|
| What's your name in the menu? | `get_name` |
| Someone added you. Get ready | `create` |
| They removed you. Clean up | `destroy` |
| They changed a setting | `update` |
| What are your default settings? | `get_defaults` |
| What controls do I show? | `get_properties` |
| How big are you? | `get_width`, `get_height` |
| Draw yourself, now | `video_render` |

**Pick the `id` once and never touch it again.** It's saved in people's scene collections. Change it, and their source disappears. Put something of yours in it (`yourname_gradient`), because it's shared with every plugin out there.

## Settings

OBS saves them for you. You only pick a name for each one and use it in three places:

```c
obs_data_set_default_int(settings, "width", 1280);                       // get_defaults
obs_properties_add_int(props, "width", obs_module_text("Width"), 1, 16384, 1);  // get_properties
g->width = (uint32_t)obs_data_get_int(settings, "width");                // update
```

Same advice as the id: once people are using it, don't rename a setting.

`obs_module_text("Width")` looks the text up in `data/locale/en-US.ini`. Do it from day one, even with one language. Going back to hunt every string is a pain, and adding a language later is just one more file.

**Something that surprises people:** when you change the settings of a source with video, `update` doesn't run right there. OBS waits for the next frame. So don't call `obs_source_update` and expect the new value on the next line.

## Drawing

Drawing happens on the GPU, with a small program called an effect (a `.effect` file, which is almost HLSL). You load it in `create`:

```c
char *path = obs_module_file("effects/gradient.effect");
obs_enter_graphics();
g->effect = gs_effect_create_from_file(path, &errors);
obs_leave_graphics();
bfree(path);
```

`obs_enter_graphics` and `obs_leave_graphics` are the key to the GPU room. Anything that starts with `gs_` needs you inside. In `video_render` you're already in, so you don't ask again.

Always log `errors` if it fails. "It's black" is not much to go on. "Line 14: undeclared identifier" is.

Then, on every frame:

```c
gs_effect_set_vec4(g->p_color_a, &g->color_a);

while (gs_effect_loop(g->effect, "Draw"))
	gs_draw_sprite(NULL, 0, g->width, g->height);
```

There are a few extra lines in the example about sRGB and blending. They look like noise, but each one is there because of a bug. The stories are in [chapter 5](5-things-that-bit-us.md#colors-and-transparency).

## Give back what you borrow

OBS counts memory, and it tells on you. When it closes, the log says `Number of memory leaks: 0`, or some other number.

- Got memory from `bzalloc` or `bmalloc`? `bfree` it.
- `obs_module_file` gives you a string? `bfree` it.
- A function like `obs_source_get_settings` or `obs_get_source_by_name` hands you something? It's a loan. Return it with the matching `_release`.

In C++, `obs.hpp` has helpers such as `OBSSourceAutoRelease` that return it for you. Use them.

## Now play with it

- Add a third color.
- Make the angle spin: add a `video_tick` function. It gives you the seconds since the last frame.
- Add a checkbox to turn the spinning on and off.

Change the `id` too, so your copy and our example can live together.

---

Next: [3. Filters](3-filters.md)
