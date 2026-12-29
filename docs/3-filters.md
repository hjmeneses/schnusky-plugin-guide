# 3. Filters

A filter sits on top of a source and changes it. Almost everything from chapter 2 is the same. The big difference is that you start with somebody else's picture, or somebody else's sound.

## Video

Follow along with [`vignette-filter.c`](../examples/vignette-filter/src/vignette-filter.c). The heart of it:

```c
if (!obs_source_process_filter_begin_with_color_space(v->filter, format, space, OBS_ALLOW_DIRECT_RENDERING))
	return;

gs_effect_set_float(v->p_amount, v->amount);

gs_blend_state_push();
gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
obs_source_process_filter_end(v->filter, v->effect, 0, 0);
gs_blend_state_pop();
```

- **begin** takes a picture of the source under you.
- You set your knobs.
- **end** draws that picture through your effect. In the shader, it arrives as `image`.

The blend part matters. By then, the picture's colors are already multiplied by their transparency. If you let the GPU do it again, everything half-transparent comes out too dark. We shipped that one in [Light Trace](https://github.com/hjmeneses/light-trace), so check yours with a half-transparent source.

**When you have nothing to do, do nothing.** If the sliders are at zero, call `obs_source_skip_video_filter` and return. It draws the source untouched. Our [lens flare filter](https://github.com/hjmeneses/jjanamorphic-lens) used to run its 11 passes with everything at zero, for a picture identical to the original.

### Painting outside the lines

A filter can only paint inside its own size. Glows and shadows get cut at the edge. The way out is to report a bigger size in `get_width` and `get_height`, and draw the source with an offset inside it. The catch: the source then takes more room in the scene. [Live Glass](https://github.com/hjmeneses/live-glass) does it only when the shadow is on, so people's scenes don't shift for no reason.

### Hotkeys on a filter

They don't work the way you'd expect, and OBS doesn't tell you. [The fix is here](5-things-that-bit-us.md#hotkeys-that-never-show-up).

## Sound

Follow along with [`smooth-gain-filter.cpp`](../examples/smooth-gain-filter/src/smooth-gain-filter.cpp). OBS hands you a little packet of samples, you change them, and you give them back:

```cpp
obs_audio_data *filter_audio(void *data, obs_audio_data *audio)
{
	...
	for (uint32_t i = 0; i < audio->frames; i++)
		samples[i] *= gain;
	return audio;
}
```

Samples are floats, mostly between -1 and 1. Each channel comes in its own array, and some can be `NULL`, so check.

### The golden rule

That function runs many times per second and it can't be late. If it is, people hear it. So inside it:

- no `new`, `malloc` or growing vectors,
- no mutexes,
- no files, no network, no logging.

Get your memory ready in `create`. We take this seriously enough that [Natural Pitch](https://github.com/hjmeneses/schnusky-natural-pitch) has a check that blocks the `git push` if one of those shows up in the audio code.

### Talking to the audio from outside

The settings change on one thread while the sound runs on another. For a single number, `std::atomic<float>` is enough. That's what the example does.

### Never jump, always slide

If the volume goes from 1.0 to 0.1 between two samples, you hear a click. So don't set the new value: walk towards it over a few milliseconds. The example takes about 20 ms.

It applies to everything, not only volume. When Natural Pitch switches engines, it fades out for 10 ms, swaps, and fades back in.

### Be honest about delay

Some effects need to wait for more sound before they can work, and that delays the voice behind the video. Tell people. Natural Pitch shows its delay in the filter's own settings: about 19 ms in the normal mode, about 100 ms in the creative one, along with a note about compensating the video.

---

Next: [4. Docks](4-docks.md)
