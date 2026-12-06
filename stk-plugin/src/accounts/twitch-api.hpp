#pragma once

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QUrl>

#include "core/url-form.hpp"

// What goes to and comes from Twitch's sign-in and Helix APIs, kept apart from the network code so it
// can be tested without OBS. See twitch.cpp for the calls themselves.
namespace TwitchApi {

// A Public client: it has no secret, so nothing in the plugin needs hiding. Registered at
// dev.twitch.tv/console.
inline constexpr const char *CLIENT_ID = "x8j6uaezva8knacp5kq4enmkg2k54a";
// Lets the plugin change the channel's title and category.
inline constexpr const char *SCOPES = "channel:manage:broadcast";

using UrlForm::form;
using UrlForm::percent;

struct DeviceCode {
	QString deviceCode;
	QString userCode;
	QString uri;
	int interval = 5;
	int expiresIn = 0;
};

inline bool parseDevice(const QByteArray &json, DeviceCode &device)
{
	const QJsonObject root = QJsonDocument::fromJson(json).object();
	device.deviceCode = root.value("device_code").toString();
	device.userCode = root.value("user_code").toString();
	device.uri = root.value("verification_uri").toString();
	device.interval = qBound(1, root.value("interval").toInt(5), 60);
	device.expiresIn = root.value("expires_in").toInt();
	// Only ever open Twitch's own page in the browser.
	const QUrl uri(device.uri);
	const QString host = uri.host();
	return !device.deviceCode.isEmpty() && !device.userCode.isEmpty() && uri.scheme() == QLatin1String("https") &&
	       (host == QLatin1String("twitch.tv") || host.endsWith(QLatin1String(".twitch.tv")));
}

struct Tokens {
	QString access;
	QString refresh;
};

inline bool parseTokens(const QByteArray &json, Tokens &tokens)
{
	const QJsonObject root = QJsonDocument::fromJson(json).object();
	tokens.access = root.value("access_token").toString();
	tokens.refresh = root.value("refresh_token").toString();
	return !tokens.access.isEmpty() && !tokens.refresh.isEmpty();
}

// Twitch's error bodies carry a "message", such as "authorization_pending".
inline QString message(const QByteArray &json)
{
	return QJsonDocument::fromJson(json).object().value("message").toString();
}

// A field of the first entry in a Helix "data" list, or empty.
inline QString first(const QByteArray &json, const char *field)
{
	const QJsonArray data = QJsonDocument::fromJson(json).object().value("data").toArray();
	return data.isEmpty() ? QString() : data.first().toObject().value(field).toString();
}

// The body of PATCH /helix/channels. Empty values are left out, so they stay as they are on Twitch.
inline QByteArray channelPatch(const QString &title, const QString &gameId)
{
	QJsonObject body;
	if (!title.isEmpty())
		body.insert("title", title);
	if (!gameId.isEmpty())
		body.insert("game_id", gameId);
	return QJsonDocument(body).toJson(QJsonDocument::Compact);
}

} // namespace TwitchApi
