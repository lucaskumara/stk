#pragma once

#include <QJsonObject>
#include <QString>
#include <QWidget>

struct QCef;
class QCefWidget;

// A dock that shows one of the bundled pages (data/docks/<dock>.html, built from dock-ui/) in an OBS
// browser panel and talks to it over a small bridge:
//   page -> C++: the page sets document.title to "stk:" + a JSON command; we read titleChanged. Each
//     command carries a seq, and the page sends the next one only once we ack it.
//   C++ -> page: we run window.stkReceive(<json>) with the dock's state, or an ack for one command.
// The page is a browser: C++ re-checks every command and never sends it secrets. It only ever shows the
// bundled file, never anything from the web.
class BridgeDock : public QWidget {
	Q_OBJECT

public:
	// `page` is the file under the plugin's data folder; `name` is the dock's title, for the notice shown
	// when this copy of OBS has no browser support.
	BridgeDock(const char *page, const char *name, QWidget *parent = nullptr);

protected:
	// One command from the page, other than "ready". Returns a user-facing problem, or an empty string when
	// it was carried out.
	virtual QString handleCommand(const QJsonObject &command) = 0;
	// Builds the whole state and sends it with sendState(). Called after every command, and whenever the
	// dock's state changes.
	virtual void pushState() = 0;
	// After a command is acked, before the state goes out.
	virtual void afterCommand() {}
	// Once the page panel exists (browser start-up finishes in the background).
	virtual void pageCreated() {}

	void sendState(const QJsonObject &state);
	// The browser widgets' factory, once the page exists; null before, or without browser support.
	QCef *cef() const { return page_ ? cef_ : nullptr; }
	QCefWidget *page() const { return page_; }

private slots:
	void onPageTitle(const QString &title);
	void onPageUrl(const QString &url);

private:
	bool createPage(const char *page);
	void sendToPage(const QJsonObject &message);

	QCef *cef_ = nullptr;
	QCefWidget *page_ = nullptr;
	QString pageFile_;
	// The page has said it is ready for state; before that, scripts may run before stkReceive exists.
	bool pageReady_ = false;
};
