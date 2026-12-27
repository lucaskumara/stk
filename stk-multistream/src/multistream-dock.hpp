#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QWidget>
#include <vector>

#include <obs-frontend-api.h>

#include "destination-config.hpp"
#include "extra-streams.hpp"
#include "main-service.hpp"

class QCefWidget;
class QTimer;

// The dock: an HTML page (data/dock/index.html, built from dock-ui/) in an OBS browser panel, plus the
// coordinator that runs the extra streams. The page and C++ talk over a small bridge:
//   page -> C++: the page sets document.title to "stk:" + JSON command; we read titleChanged.
//   C++ -> page: we run window.stkReceive(<json>) with the state or an ack for a command.
// Saved stream keys and server URLs are never sent to the page.
class MultistreamDock : public QWidget {
	Q_OBJECT

public:
	explicit MultistreamDock(QWidget *parent = nullptr);
	~MultistreamDock() override;

private slots:
	void onPageTitle(const QString &title);
	void onPageUrl(const QString &url);

private:
	struct Row {
		DestinationConfig config;
		// True when OBS's own Settings > Stream is set to this platform.
		bool isMain = false;
		ExtraStreams::State state = ExtraStreams::State::Idle;
		QString message;
		StreamStats stats;
	};

	void showEvent(QShowEvent *event) override;

	static void frontendCallback(enum obs_frontend_event event, void *data);

	bool createPage();
	void sendToPage(const QJsonObject &message);
	void pushState();
	// Returns a user-facing problem, or an empty string when the command was carried out.
	QString handleCommand(const QJsonObject &command);
	QString setOrder(const QJsonArray &order);
	QString saveDestination(Row &row, const QJsonObject &command);
	Row *findRow(const QString &id);
	void saveSettings();

	void refreshMainService();
	void onFrontendEvent(int event);
	void onExtraState(const QString &id, ExtraStreams::State state, const QString &message);
	void startTimers();
	void startExtras();
	void applyToStream(Row &row);
	void setMainState(ExtraStreams::State state);

	std::vector<Row> rows_;
	QCefWidget *page_ = nullptr;
	QString pageFile_;
	// The page has said it is ready for state; before that, scripts may run before stkReceive exists.
	bool pageReady_ = false;
	ExtraStreams streams_;
	MainService main_;
	bool streamingActive_ = false;
	// Narrower than streamingActive_: only now are there encoders for extra outputs to share.
	bool mainStreamUp_ = false;
};
