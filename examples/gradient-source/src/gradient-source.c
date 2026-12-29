// SPDX-License-Identifier: GPL-2.0-or-later
//
// Gradient source: an OBS input source that draws a two-color gradient on the GPU.
// Walkthrough: docs/04-video-source.md

#include <obs-module.h>
#include <graphics/vec2.h>
#include <graphics/vec4.h>

#include <math.h>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("gradient-source", "en-US")

#define LOG_PREFIX "[gradient-source] "

#define S_WIDTH "width"
#define S_HEIGHT "height"
#define S_ANGLE "angle"
#define S_COLOR_A "color_a"
#define S_COLOR_B "color_b"

struct gradient {
	obs_source_t *source;

	gs_effect_t *effect;
	gs_eparam_t *p_size;
	gs_eparam_t *p_direction;
	gs_eparam_t *p_color_a;
	gs_eparam_t *p_color_b;

	uint32_t width;
	uint32_t height;
	struct vec2 direction;
	struct vec4 color_a;
	struct vec4 color_b;
};

static const char *gradient_get_name(void *type_data)
{
	UNUSED_PARAMETER(type_data);
	return obs_module_text("Gradient");
}

static void gradient_update(void *data, obs_data_t *settings)
{
	struct gradient *g = data;

	g->width = (uint32_t)obs_data_get_int(settings, S_WIDTH);
	g->height = (uint32_t)obs_data_get_int(settings, S_HEIGHT);

	const float radians = RAD((float)obs_data_get_double(settings, S_ANGLE));
	vec2_set(&g->direction, cosf(radians), sinf(radians));

	// Color pickers store sRGB values; the shader mixes in linear light.
	vec4_from_rgba_srgb(&g->color_a, (uint32_t)obs_data_get_int(settings, S_COLOR_A));
	vec4_from_rgba_srgb(&g->color_b, (uint32_t)obs_data_get_int(settings, S_COLOR_B));
}

static void gradient_destroy(void *data)
{
	struct gradient *g = data;

	obs_enter_graphics();
	gs_effect_destroy(g->effect);
	obs_leave_graphics();

	bfree(g);
}

static void *gradient_create(obs_data_t *settings, obs_source_t *source)
{
	struct gradient *g = bzalloc(sizeof(*g));
	g->source = source;

	char *path = obs_module_file("effects/gradient.effect");
	char *errors = NULL;

	obs_enter_graphics();
	g->effect = gs_effect_create_from_file(path, &errors);
	obs_leave_graphics();

	if (!g->effect)
		blog(LOG_ERROR, LOG_PREFIX "could not load '%s': %s", path ? path : "effects/gradient.effect",
		     errors ? errors : "file missing or invalid");

	bfree(errors);
	bfree(path);

	if (!g->effect) {
		gradient_destroy(g);
		return NULL;
	}

	g->p_size = gs_effect_get_param_by_name(g->effect, "size");
	g->p_direction = gs_effect_get_param_by_name(g->effect, "direction");
	g->p_color_a = gs_effect_get_param_by_name(g->effect, "color_a");
	g->p_color_b = gs_effect_get_param_by_name(g->effect, "color_b");

	gradient_update(g, settings);
	return g;
}

static void gradient_render(void *data, gs_effect_t *effect)
{
	UNUSED_PARAMETER(effect); // NULL, because of OBS_SOURCE_CUSTOM_DRAW
	struct gradient *g = data;

	struct vec2 size;
	vec2_set(&size, (float)g->width, (float)g->height);

	gs_effect_set_vec2(g->p_size, &size);
	gs_effect_set_vec2(g->p_direction, &g->direction);
	gs_effect_set_vec4(g->p_color_a, &g->color_a);
	gs_effect_set_vec4(g->p_color_b, &g->color_b);

	// The shader outputs linear light; let the GPU encode it to sRGB on write.
	const bool previous = gs_framebuffer_srgb_enabled();
	gs_enable_framebuffer_srgb(true);

	// Ask for the blending we need: on an HDR canvas OBS calls us with it turned off.
	gs_blend_state_push();
	gs_enable_blending(true);
	gs_blend_function_separate(GS_BLEND_SRCALPHA, GS_BLEND_INVSRCALPHA, GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);

	while (gs_effect_loop(g->effect, "Draw"))
		gs_draw_sprite(NULL, 0, g->width, g->height);

	gs_blend_state_pop();
	gs_enable_framebuffer_srgb(previous);
}

static uint32_t gradient_get_width(void *data)
{
	const struct gradient *g = data;
	return g->width;
}

static uint32_t gradient_get_height(void *data)
{
	const struct gradient *g = data;
	return g->height;
}

static void gradient_get_defaults(obs_data_t *settings)
{
	// Colors are 0xAABBGGRR.
	obs_data_set_default_int(settings, S_WIDTH, 1280);
	obs_data_set_default_int(settings, S_HEIGHT, 720);
	obs_data_set_default_double(settings, S_ANGLE, 45.0);
	obs_data_set_default_int(settings, S_COLOR_A, 0xFFE0568A);
	obs_data_set_default_int(settings, S_COLOR_B, 0xFF50C8FF);
}

static bool swap_clicked(obs_properties_t *props, obs_property_t *property, void *data)
{
	UNUSED_PARAMETER(props);
	UNUSED_PARAMETER(property);
	struct gradient *g = data;

	obs_data_t *settings = obs_source_get_settings(g->source); // adds a reference
	const long long a = obs_data_get_int(settings, S_COLOR_A);
	const long long b = obs_data_get_int(settings, S_COLOR_B);
	obs_data_set_int(settings, S_COLOR_A, b);
	obs_data_set_int(settings, S_COLOR_B, a);
	obs_source_update(g->source, settings);
	obs_data_release(settings);

	return true; // refresh the properties window
}

static obs_properties_t *gradient_get_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();
	obs_property_t *p;

	p = obs_properties_add_int(props, S_WIDTH, obs_module_text("Width"), 1, 16384, 1);
	obs_property_int_set_suffix(p, " px");
	p = obs_properties_add_int(props, S_HEIGHT, obs_module_text("Height"), 1, 16384, 1);
	obs_property_int_set_suffix(p, " px");
	p = obs_properties_add_float_slider(props, S_ANGLE, obs_module_text("Angle"), 0.0, 360.0, 0.5);
	obs_property_float_set_suffix(p, "°");

	obs_properties_add_color_alpha(props, S_COLOR_A, obs_module_text("ColorA"));
	obs_properties_add_color_alpha(props, S_COLOR_B, obs_module_text("ColorB"));
	obs_properties_add_button2(props, "swap", obs_module_text("Swap"), swap_clicked, data);

	return props;
}

static struct obs_source_info gradient_source = {
	.id = "guide_gradient_source",
	.type = OBS_SOURCE_TYPE_INPUT,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW | OBS_SOURCE_SRGB,
	.icon_type = OBS_ICON_TYPE_COLOR,
	.get_name = gradient_get_name,
	.create = gradient_create,
	.destroy = gradient_destroy,
	.update = gradient_update,
	.get_defaults = gradient_get_defaults,
	.get_properties = gradient_get_properties,
	.video_render = gradient_render,
	.get_width = gradient_get_width,
	.get_height = gradient_get_height,
};

const char *obs_module_description(void)
{
	return obs_module_text("Description");
}

bool obs_module_load(void)
{
	obs_register_source(&gradient_source);
	blog(LOG_INFO, LOG_PREFIX "loaded");
	return true;
}
