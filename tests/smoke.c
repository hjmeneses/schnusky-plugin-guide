// SPDX-License-Identifier: GPL-2.0-or-later
//
// Loads the example plugins in a real libobs without the OBS window, then checks what they
// draw and what they do to audio. Needs an X display; xvfb-run is enough.
//
// Usage: smoke <folder with one subfolder per plugin>

#include <obs.h>
#include <obs-nix-platform.h>
#include <graphics/vec4.h>
#include <media-io/audio-io.h>
#include <util/bmem.h>
#include <util/platform.h>

#include <X11/Xlib.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#define W 320
#define H 180
#define RATE 48000
#define FRAMES 480

static int failures;

static void check(bool ok, const char *what)
{
	printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
	if (!ok)
		failures++;
}

static bool load(const char *root, const char *name)
{
	char bin[1024], data[1024];
	snprintf(bin, sizeof(bin), "%s/%s/%s.so", root, name, name);
	snprintf(data, sizeof(data), "%s/%s/data", root, name);

	obs_module_t *module = NULL;
	return obs_open_module(&module, bin, data) == MODULE_SUCCESS && obs_init_module(module);
}

// ---- video ----

static bool draw(obs_source_t *source, uint8_t pixels[H][W][4])
{
	bool ok = false;
	obs_enter_graphics();
	gs_texrender_t *target = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
	gs_stagesurf_t *stage = gs_stagesurface_create(W, H, GS_RGBA);

	if (gs_texrender_begin(target, W, H)) {
		struct vec4 clear;
		vec4_zero(&clear);
		gs_clear(GS_CLEAR_COLOR, &clear, 0.0f, 0);
		gs_ortho(0.0f, W, 0.0f, H, -100.0f, 100.0f);
		obs_source_video_render(source);
		gs_texrender_end(target);

		uint8_t *data;
		uint32_t linesize;
		gs_stage_texture(stage, gs_texrender_get_texture(target));
		if (gs_stagesurface_map(stage, &data, &linesize)) {
			for (int y = 0; y < H; y++)
				memcpy(pixels[y], data + y * linesize, W * 4);
			gs_stagesurface_unmap(stage);
			ok = true;
		}
	}

	gs_stagesurface_destroy(stage);
	gs_texrender_destroy(target);
	obs_leave_graphics();
	return ok;
}

static bool near_rgb(const uint8_t *p, int r, int g, int b)
{
	const int tolerance = 6;
	return abs(p[0] - r) <= tolerance && abs(p[1] - g) <= tolerance && abs(p[2] - b) <= tolerance;
}

static obs_source_t *make_gradient(long long a, long long b)
{
	obs_data_t *s = obs_data_create();
	obs_data_set_int(s, "width", W);
	obs_data_set_int(s, "height", H);
	obs_data_set_double(s, "angle", 0.0);
	obs_data_set_int(s, "color_a", a);
	obs_data_set_int(s, "color_b", b);
	obs_source_t *source = obs_source_create_private("guide_gradient_source", "gradient", s);
	obs_data_release(s);
	return source;
}

static void test_video(void)
{
	static uint8_t px[H][W][4];

	obs_source_t *gradient = make_gradient(0xFF0000FF, 0xFFFF0000); // red to blue
	check(gradient && obs_source_get_width(gradient) == W, "gradient: created with its size");
	check(draw(gradient, px), "gradient: draws");
	check(near_rgb(px[H / 2][0], 255, 0, 5), "gradient: left edge is the start color");
	check(near_rgb(px[H / 2][W - 1], 5, 0, 255), "gradient: right edge is the end color");
	check(near_rgb(px[H / 2][W / 2], 188, 0, 188), "gradient: the middle is mixed in linear light");

	obs_properties_t *props = obs_source_properties(gradient);
	obs_property_button_clicked(obs_properties_get(props, "swap"), gradient);
	obs_properties_destroy(props);
	os_sleep_ms(200); // video sources apply updates on the next frame
	draw(gradient, px);
	check(near_rgb(px[H / 2][0], 5, 0, 255), "gradient: the swap button swaps the colors");
	obs_source_release(gradient);

	obs_source_t *white = make_gradient(0xFFFFFFFF, 0xFFFFFFFF);
	obs_source_t *vignette = obs_source_create_private("guide_vignette_filter", "vignette", NULL);
	check(vignette != NULL, "vignette: created");
	obs_source_filter_add(white, vignette);
	check(draw(white, px), "vignette: draws");
	check(near_rgb(px[H / 2][W / 2], 255, 255, 255), "vignette: the center is untouched");
	check(px[0][0][0] < 170 && px[0][0][3] == 255, "vignette: corners are darker and still opaque");
	obs_source_filter_remove(white, vignette);
	obs_source_release(white);

	// Half-transparent white must stay half-transparent and premultiplied once, not twice
	obs_source_t *half = make_gradient(0x80FFFFFF, 0x80FFFFFF);
	draw(half, px);
	check(near_rgb(px[H / 2][W / 2], 188, 188, 188) && abs(px[H / 2][W / 2][3] - 128) <= 2,
	      "gradient: half-transparent is blended once");
	obs_source_filter_add(half, vignette);
	os_sleep_ms(200); // within one frame, libobs reuses the picture a filter already took
	draw(half, px);
	check(near_rgb(px[H / 2][W / 2], 188, 188, 188) && abs(px[H / 2][W / 2][3] - 128) <= 2,
	      "vignette: half-transparent looks the same as without the filter");
	obs_source_filter_remove(half, vignette);
	obs_source_release(vignette);
	obs_source_release(half);
}

// ---- audio ----

static float last_sample = -1.0f;
static float biggest_step;

static void on_audio(void *param, obs_source_t *source, const struct audio_data *audio, bool muted)
{
	(void)param;
	(void)source;
	(void)muted;
	const float *samples = (const float *)audio->data[0];
	for (uint32_t i = 0; i < audio->frames; i++) {
		if (last_sample >= 0.0f)
			biggest_step = fmaxf(biggest_step, fabsf(samples[i] - last_sample));
		last_sample = samples[i];
	}
}

static const char *tone_name(void *unused)
{
	(void)unused;
	return "tone";
}

static void *tone_create(obs_data_t *settings, obs_source_t *source)
{
	(void)settings;
	return source;
}

static void tone_destroy(void *data)
{
	(void)data;
}

static struct obs_source_info tone = {
	.id = "smoke_tone",
	.type = OBS_SOURCE_TYPE_INPUT,
	.output_flags = OBS_SOURCE_AUDIO,
	.get_name = tone_name,
	.create = tone_create,
	.destroy = tone_destroy,
};

static void push_audio(obs_source_t *source, int packets)
{
	static float samples[FRAMES];
	static uint64_t timestamp = 1000000000ULL;
	for (int i = 0; i < FRAMES; i++)
		samples[i] = 0.25f;

	for (int i = 0; i < packets; i++) {
		struct obs_source_audio audio = {
			.data = {(uint8_t *)samples, (uint8_t *)samples},
			.frames = FRAMES,
			.speakers = SPEAKERS_STEREO,
			.format = AUDIO_FORMAT_FLOAT_PLANAR,
			.samples_per_sec = RATE,
			.timestamp = timestamp,
		};
		obs_source_output_audio(source, &audio);
		timestamp += FRAMES * 1000000000ULL / RATE;
	}
}

static void test_audio(void)
{
	obs_register_source(&tone);
	obs_source_t *source = obs_source_create_private("smoke_tone", "tone", NULL);
	obs_source_t *filter = obs_source_create_private("guide_smooth_gain_filter", "gain", NULL);
	check(source && filter, "smooth gain: created");
	obs_source_filter_add(source, filter);
	obs_source_add_audio_capture_callback(source, on_audio, NULL);

	push_audio(source, 10);
	check(fabsf(last_sample - 0.25f) < 0.001f, "smooth gain: 0 dB changes nothing");

	obs_data_t *s = obs_data_create();
	obs_data_set_double(s, "gain_db", -20.0);
	obs_source_update(filter, s);
	obs_data_release(s);

	biggest_step = 0.0f;
	push_audio(source, 50);
	check(fabsf(last_sample - 0.025f) < 0.001f, "smooth gain: -20 dB is a tenth of the level");
	check(biggest_step < 0.001f, "smooth gain: the change is a ramp, not a click");

	obs_source_remove_audio_capture_callback(source, on_audio, NULL);
	obs_source_filter_remove(source, filter);
	obs_source_release(filter);
	obs_source_release(source);
}

// ---- setup ----

static bool start_obs(Display *display)
{
	obs_set_nix_platform(OBS_NIX_PLATFORM_X11_EGL);
	obs_set_nix_platform_display(display);
	if (!obs_startup("en-US", NULL, NULL))
		return false;

	struct obs_video_info video = {
		.graphics_module = "libobs-opengl",
		.fps_num = 30,
		.fps_den = 1,
		.base_width = W,
		.base_height = H,
		.output_width = W,
		.output_height = H,
		.output_format = VIDEO_FORMAT_NV12,
		.colorspace = VIDEO_CS_709,
		.range = VIDEO_RANGE_PARTIAL,
	};
	struct obs_audio_info audio = {.samples_per_sec = RATE, .speakers = SPEAKERS_STEREO};
	return obs_reset_video(&video) == OBS_VIDEO_SUCCESS && obs_reset_audio(&audio);
}

int main(int argc, char **argv)
{
	if (argc != 2) {
		fprintf(stderr, "usage: smoke <plugin folder>\n");
		return 2;
	}
	setvbuf(stdout, NULL, _IONBF, 0);

	Display *display = XOpenDisplay(NULL);
	if (!display) {
		fprintf(stderr, "no X display; run this under xvfb-run\n");
		return 2;
	}
	if (!start_obs(display)) {
		fprintf(stderr, "libobs did not start\n");
		return 2;
	}

	const char *names[] = {"gradient-source", "vignette-filter", "smooth-gain-filter"};
	for (size_t i = 0; i < 3; i++)
		check(load(argv[1], names[i]), names[i]);

	if (!failures) {
		test_video();
		test_audio();
	}

	obs_shutdown();
	check(bnum_allocs() == 0, "no memory leaks");
	XCloseDisplay(display);

	printf("%d failure(s)\n", failures);
	return failures ? 1 : 0;
}
