// SPDX-License-Identifier: GPL-2.0-or-later
//
// Scene timer: an OBS dock that shows how long the current scene has been live.
// Walkthrough: docs/07-dock.md

#include <obs-module.h>
#include <obs-frontend-api.h>
#include <obs.hpp>

#include <QElapsedTimer>
#include <QLabel>
#include <QMainWindow>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("scene-timer-dock", "en-US")

namespace {

constexpr const char *kDockId = "guide-scene-timer";

class SceneTimer : public QWidget {
public:
	explicit SceneTimer(QWidget *parent) : QWidget(parent)
	{
		auto *layout = new QVBoxLayout(this);
		layout->addWidget(scene_);
		layout->addWidget(time_);
		layout->addStretch();

		// Not setFont(): the OBS theme is a style sheet, and style sheets win
		time_->setStyleSheet(QStringLiteral("font-size: 24pt;"));

		connect(&tick_, &QTimer::timeout, this, [this] { showTime(); });
		tick_.start(250);

		elapsed_.start();
		showTime();
		obs_frontend_add_event_callback(onEvent, this);
	}

	~SceneTimer() override { obs_frontend_remove_event_callback(onEvent, this); }

private:
	static void onEvent(obs_frontend_event event, void *data)
	{
		auto *self = static_cast<SceneTimer *>(data);
		switch (event) {
		case OBS_FRONTEND_EVENT_SCENE_CHANGED:
		case OBS_FRONTEND_EVENT_FINISHED_LOADING:
			self->sceneChanged();
			break;
		default:
			break;
		}
	}

	void sceneChanged()
	{
		// The frontend hands out a new reference; OBSSourceAutoRelease gives it back
		OBSSourceAutoRelease scene = obs_frontend_get_current_scene();
		scene_->setText(scene ? QString::fromUtf8(obs_source_get_name(scene)) : QString());
		elapsed_.restart();
		showTime();
	}

	void showTime()
	{
		const qint64 s = elapsed_.elapsed() / 1000;
		time_->setText(QStringLiteral("%1:%2:%3")
				       .arg(s / 3600)
				       .arg(s / 60 % 60, 2, 10, QLatin1Char('0'))
				       .arg(s % 60, 2, 10, QLatin1Char('0')));
	}

	QLabel *scene_ = new QLabel(this);
	QLabel *time_ = new QLabel(this);
	QTimer tick_;
	QElapsedTimer elapsed_;
};

} // namespace

const char *obs_module_description(void)
{
	return obs_module_text("Description");
}

bool obs_module_load(void)
{
	auto *window = static_cast<QMainWindow *>(obs_frontend_get_main_window());
	if (!window)
		return false; // libobs is running without the OBS window

	auto *timer = new SceneTimer(window);
	if (!obs_frontend_add_dock_by_id(kDockId, obs_module_text("SceneTimer"), timer)) {
		delete timer;
		blog(LOG_ERROR, "[scene-timer-dock] could not add the dock");
		return false;
	}

	blog(LOG_INFO, "[scene-timer-dock] loaded");
	return true;
}
