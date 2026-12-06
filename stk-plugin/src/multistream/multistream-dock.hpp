#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <vector>

#include <obs-frontend-api.h>

#include "core/bridge-dock.hpp"
#include "destination-config.hpp"
#include "extra-streams.hpp"
#include "main-service.hpp"

class QTimer;

// The Multistream dock: its page (multistream.html) plus the coordinator that runs the extra streams.
// Saved stream keys and server URLs are never sent to the page.
class MultistreamDock : public BridgeDock {
	Q_OBJECT

public:
	explicit MultistreamDock(QWidget *parent = nullptr);
	~MultistreamDock() override;

private:
	struct Row {
		DestinationConfig config;
		// True when OBS's own Settings > Stream is set to this platform.
		bool isMain = false;
		ExtraStreams::State state = ExtraStreams::State::Idle;
		QString message;
	};

	void showEvent(QShowEvent *event) override;

	static void frontendCallback(enum obs_frontend_event event, void *data);

	void pushState() override;
	QString handleCommand(const QJsonObject &command) override;
	QString setOrder(const QJsonArray &order);
	QString saveDestination(Row &row, const QJsonObject &command);
	Row *findRow(const QString &id);
	void saveSettings();

	void refreshMainService();
	void onFrontendEvent(int event);
	void onExtraState(const QString &id, ExtraStreams::State state, const QString &message);
	void startExtras();
	void setMainState(ExtraStreams::State state);

	std::vector<Row> rows_;
	QTimer *pollTimer_;
	ExtraStreams streams_;
	MainService main_;
	bool streamingActive_ = false;
};
