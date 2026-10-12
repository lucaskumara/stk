#pragma once

#include <QIcon>
#include <QWidget>
#include <vector>

#include <obs-frontend-api.h>

#include "destination-config.hpp"
#include "extra-streams.hpp"
#include "main-service.hpp"

class QCheckBox;
class QFrame;
class QLabel;
class QPushButton;
class QTimer;

class MultistreamDock : public QWidget {
	Q_OBJECT

public:
	explicit MultistreamDock(QWidget *parent = nullptr);
	~MultistreamDock() override;

private:
	struct Row {
		DestinationConfig config;
		QFrame *statusDot = nullptr;
		QLabel *statusLabel = nullptr;
		QCheckBox *toggle = nullptr;
		QPushButton *settingsButton = nullptr;
		// True when OBS's own Settings > Stream is set to this platform.
		bool isMain = false;
		ExtraStreams::State state = ExtraStreams::State::Idle;
		QString message;
	};

	void showEvent(QShowEvent *event) override;
	void changeEvent(QEvent *event) override;

	static void frontendCallback(enum obs_frontend_event event, void *data);

	void addRow(const DestinationConfig &config);
	void applyRow(Row &row);
	void applyAllRows();
	void updateHint();
	void openSettings(size_t index);
	void saveSettings();

	void refreshMainService();
	void onFrontendEvent(int event);
	void onExtraState(const QString &id, ExtraStreams::State state, const QString &message);
	void startExtras();
	void setMainState(ExtraStreams::State state);

	std::vector<Row> rows_;
	QWidget *rowsContainer_;
	QLabel *hintLabel_;
	QTimer *pollTimer_;
	QIcon gearIcon_;
	ExtraStreams streams_;
	MainService main_;
	bool streamingActive_ = false;
};
