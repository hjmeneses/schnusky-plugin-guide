// SPDX-License-Identifier: GPL-2.0-or-later
//
// Vignette filter: an OBS video filter that darkens the edges of its source.
// Walkthrough: docs/05-video-filter.md

#include <obs-module.h>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("vignette-filter", "en-US")

#define LOG_PREFIX "[vignette-filter] "

#define S_AMOUNT "amount"
#define S_RADIUS "radius"
#define S_SOFTNESS "softness"

struct vignette {
	obs_source_t *filter;

	gs_effect_t *effect;
	gs_eparam_t *p_amount;
	gs_eparam_t *p_radius;
	gs_eparam_t *p_softness;

	float amount;
	float radius;
	float softness;
};

static const enum gs_color_space supported_spaces[] = {
	GS_CS_SRGB,
	GS_CS_SRGB_16F,
	GS_CS_709_EXTENDED,
};

static const char *vignette_get_name(void *type_data)
{
	UNUSED_PARAMETER(type_data);
	return obs_module_text("Vignette");
}

static void vignette_update(void *data, obs_data_t *settings)
{
	struct vignette *v = data;
	v->amount = (float)obs_data_get_int(settings, S_AMOUNT) / 100.0f;
	v->radius = (float)obs_data_get_int(settings, S_RADIUS) / 100.0f;
	v->softness = (float)obs_data_get_int(settings, S_SOFTNESS) / 100.0f;
}

static void vignette_destroy(void *data)
{
	struct vignette *v = data;

	obs_enter_graphics();
	gs_effect_destroy(v->effect);
	obs_leave_graphics();

	bfree(v);
}

static void *vignette_create(obs_data_t *settings, obs_source_t *filter)
{
	struct vignette *v = bzalloc(sizeof(*v));
	v->filter = filter;

	char *path = obs_module_file("effects/vignette.effect");
	char *errors = NULL;

	obs_enter_graphics();
	v->effect = gs_effect_create_from_file(path, &errors);
	obs_leave_graphics();

	if (!v->effect)
		blog(LOG_ERROR, LOG_PREFIX "could not load '%s': %s", path ? path : "effects/vignette.effect",
		     errors ? errors : "file missing or invalid");

	bfree(errors);
	bfree(path);

	if (!v->effect) {
		vignette_destroy(v);
		return NULL;
	}

	v->p_amount = gs_effect_get_param_by_name(v->effect, "amount");
	v->p_radius = gs_effect_get_param_by_name(v->effect, "radius");
	v->p_softness = gs_effect_get_param_by_name(v->effect, "softness");

	vignette_update(v, settings);
	return v;
}

static void vignette_render(void *data, gs_effect_t *effect)
{
	UNUSED_PARAMETER(effect);
	struct vignette *v = data;

	const enum gs_color_space space = obs_source_get_color_space(obs_filter_get_target(v->filter),
								     OBS_COUNTOF(supported_spaces), supported_spaces);
	const enum gs_color_format format = gs_get_format_from_space(space);

	if (!obs_source_process_filter_begin_with_color_space(v->filter, format, space, OBS_ALLOW_DIRECT_RENDERING))
		return; // libobs already drew the source unfiltered, or there is nothing to draw

	gs_effect_set_float(v->p_amount, v->amount);
	gs_effect_set_float(v->p_radius, v->radius);
	gs_effect_set_float(v->p_softness, v->softness);

	// The captured image has premultiplied alpha
	gs_blend_state_push();
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
	obs_source_process_filter_end(v->filter, v->effect, 0, 0);
	gs_blend_state_pop();
}

static enum gs_color_space vignette_get_color_space(void *data, size_t count, const enum gs_color_space *preferred)
{
	UNUSED_PARAMETER(count);
	UNUSED_PARAMETER(preferred);
	const struct vignette *v = data;

	// This filter only scales the color, so it hands on whatever its input uses
	return obs_source_get_color_space(obs_filter_get_target(v->filter), OBS_COUNTOF(supported_spaces),
					  supported_spaces);
}

static void vignette_get_defaults(obs_data_t *settings)
{
	obs_data_set_default_int(settings, S_AMOUNT, 70);
	obs_data_set_default_int(settings, S_RADIUS, 40);
	obs_data_set_default_int(settings, S_SOFTNESS, 60);
}

static obs_properties_t *vignette_get_properties(void *data)
{
	UNUSED_PARAMETER(data);
	obs_properties_t *props = obs_properties_create();
	obs_property_t *p;

	p = obs_properties_add_int_slider(props, S_AMOUNT, obs_module_text("Amount"), 0, 100, 1);
	obs_property_int_set_suffix(p, "%");
	p = obs_properties_add_int_slider(props, S_RADIUS, obs_module_text("Radius"), 0, 100, 1);
	obs_property_int_set_suffix(p, "%");
	p = obs_properties_add_int_slider(props, S_SOFTNESS, obs_module_text("Softness"), 1, 100, 1);
	obs_property_int_set_suffix(p, "%");

	return props;
}

static struct obs_source_info vignette_filter = {
	.id = "guide_vignette_filter",
	.type = OBS_SOURCE_TYPE_FILTER,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_SRGB,
	.get_name = vignette_get_name,
	.create = vignette_create,
	.destroy = vignette_destroy,
	.update = vignette_update,
	.get_defaults = vignette_get_defaults,
	.get_properties = vignette_get_properties,
	.video_render = vignette_render,
	.video_get_color_space = vignette_get_color_space,
};

const char *obs_module_description(void)
{
	return obs_module_text("Description");
}

bool obs_module_load(void)
{
	obs_register_source(&vignette_filter);
	blog(LOG_INFO, LOG_PREFIX "loaded");
	return true;
}
