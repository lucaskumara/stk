#pragma once

#include <QJsonDocument>
#include <QJsonObject>
#include <string>

// The dock's hold on its page. Everything sent to the page goes through here, because OBS tears its
// browser down while the dock still exists: a timer or a late result that reached the page then would
// crash OBS. Once closed, the page can't be reached again.
//
// `Panel` is QCefWidget; the tests use a stand-in, so this needs no OBS.
template<typename Panel> class PageLink {
public:
	void attach(Panel *panel)
	{
		if (!closed_)
			panel_ = panel;
	}

	// Null until the page is attached, and again once closed.
	Panel *panel() const { return panel_; }

	// The page has said it is ready for state; before that, scripts may run before stkReceive exists.
	void setReady(bool ready) { ready_ = ready && panel_; }
	bool isReady() const { return ready_; }

	void send(const QJsonObject &message)
	{
		if (!panel_)
			return;
		const QByteArray json = QJsonDocument(message).toJson(QJsonDocument::Compact);
		panel_->executeJavaScript("window.stkReceive && window.stkReceive(" + json.toStdString() + ");");
	}

	void close()
	{
		closed_ = true;
		ready_ = false;
		panel_ = nullptr;
	}
	bool isClosed() const { return closed_; }

private:
	Panel *panel_ = nullptr;
	bool ready_ = false;
	bool closed_ = false;
};
