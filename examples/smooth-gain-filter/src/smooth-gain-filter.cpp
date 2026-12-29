// SPDX-License-Identifier: GPL-2.0-or-later
//
// Smooth gain: an OBS audio filter that changes volume without clicks.
// Walkthrough: docs/06-audio-filter.md

#include <obs-module.h>
#include <media-io/audio-math.h>

#include <atomic>
#include <cmath>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("smooth-gain-filter", "en-US")

namespace {

constexpr const char *S_GAIN = "gain_db";
constexpr float kSmoothingSeconds = 0.02f;

struct SmoothGain {
	// Written by update() on the thread that changed the setting, read by the audio callback
	std::atomic<float> target{1.0f};

	// Only touched by the audio callback once the filter exists
	float current = 1.0f;

	size_t channels = 0;
	float coefficient = 1.0f;
};

const char *get_name(void *)
{
	return obs_module_text("SmoothGain");
}

void update(void *data, obs_data_t *settings)
{
	auto *f = static_cast<SmoothGain *>(data);
	f->target.store(db_to_mul(static_cast<float>(obs_data_get_double(settings, S_GAIN))),
			std::memory_order_relaxed);
}

void *create(obs_data_t *settings, obs_source_t *)
{
	auto *f = new SmoothGain();

	audio_t *audio = obs_get_audio();
	f->channels = audio_output_get_channels(audio);
	f->coefficient = 1.0f - std::exp(-1.0f / (kSmoothingSeconds * audio_output_get_sample_rate(audio)));

	update(f, settings);
	f->current = f->target.load(std::memory_order_relaxed);
	return f;
}

void destroy(void *data)
{
	delete static_cast<SmoothGain *>(data);
}

// Runs for every audio packet: no locks, no allocations, no logging, no I/O.
obs_audio_data *filter_audio(void *data, obs_audio_data *audio)
{
	auto *f = static_cast<SmoothGain *>(data);
	const float target = f->target.load(std::memory_order_relaxed);
	const float start = f->current;
	float end = start;

	for (size_t c = 0; c < f->channels; c++) {
		auto *samples = reinterpret_cast<float *>(audio->data[c]);
		if (!samples)
			continue;

		// Every channel replays the same ramp
		float gain = start;
		for (uint32_t i = 0; i < audio->frames; i++) {
			gain += (target - gain) * f->coefficient;
			samples[i] *= gain;
		}
		end = gain;
	}

	f->current = end;
	return audio;
}

void get_defaults(obs_data_t *settings)
{
	obs_data_set_default_double(settings, S_GAIN, 0.0);
}

obs_properties_t *get_properties(void *)
{
	obs_properties_t *props = obs_properties_create();
	obs_property_t *p = obs_properties_add_float_slider(props, S_GAIN, obs_module_text("Gain"), -30.0, 30.0, 0.1);
	obs_property_float_set_suffix(p, " dB");
	return props;
}

} // namespace

const char *obs_module_description(void)
{
	return obs_module_text("Description");
}

bool obs_module_load(void)
{
	obs_source_info info = {};
	info.id = "guide_smooth_gain_filter";
	info.type = OBS_SOURCE_TYPE_FILTER;
	info.output_flags = OBS_SOURCE_AUDIO;
	info.get_name = get_name;
	info.create = create;
	info.destroy = destroy;
	info.update = update;
	info.get_defaults = get_defaults;
	info.get_properties = get_properties;
	info.filter_audio = filter_audio;
	obs_register_source(&info); // libobs copies the struct

	blog(LOG_INFO, "[smooth-gain-filter] loaded");
	return true;
}
