#pragma once

#include <optional>

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QUrl>

#include "core/url-form.hpp"

// What goes to and comes from Google's sign-in (OAuth with PKCE, a "Desktop app" client) and the
// YouTube Data API, kept apart from the network code so it can be tested without OBS. See youtube.cpp
// for the calls themselves, and oauth.hpp for the PKCE and redirect parts shared with Kick.
namespace YouTubeApi {

inline constexpr const char *CLIENT_ID = "759998455173-uidj12i3auq4n4gs25rrfvlehdu6241v.apps.googleusercontent.com";
// Desktop app clients accept any loopback port; Google asks for the IP, not "localhost".
inline constexpr quint16 PORT = 43118;
inline constexpr const char *REDIRECT_URI = "http://127.0.0.1:43118/callback";
inline constexpr const char *SCOPES = "https://www.googleapis.com/auth/youtube";
// YouTube's own limit; Twitch allows more, so a longer title fails here with a clear message.
inline constexpr int MAX_TITLE = 100;

using UrlForm::form;

inline QUrl authorizeUrl(const QString &codeChallenge, const QString &state)
{
	QUrl url(QStringLiteral("https://accounts.google.com/o/oauth2/v2/auth"));
	url.setQuery(QString::fromLatin1(form({{"response_type", "code"},
					       {"client_id", CLIENT_ID},
					       {"redirect_uri", REDIRECT_URI},
					       {"scope", SCOPES},
					       {"code_challenge", codeChallenge},
					       {"code_challenge_method", "S256"},
					       {"state", state},
					       // offline and consent: without them Google may not send a refresh token.
					       // select_account: always show the chooser, which is where a Google account
					       // with several channels (brand accounts) picks one; the token is that channel's.
					       {"access_type", "offline"},
					       {"prompt", "select_account consent"}})),
		     QUrl::StrictMode);
	return url;
}

struct Tokens {
	QString access;
	// Google sends one at sign-in, and usually not on refresh; then the old one stays.
	QString refresh;
};

inline bool parseTokens(const QByteArray &json, Tokens &tokens)
{
	const QJsonObject root = QJsonDocument::fromJson(json).object();
	tokens.access = root.value("access_token").toString();
	tokens.refresh = root.value("refresh_token").toString();
	return !tokens.access.isEmpty();
}

// The signed-in channel, from GET /channels?part=snippet&mine=true: items[0].id and snippet.title.
inline bool parseChannel(const QByteArray &json, QString &channelId, QString &name)
{
	const QJsonArray items = QJsonDocument::fromJson(json).object().value("items").toArray();
	if (items.isEmpty())
		return false;
	const QJsonObject channel = items.first().toObject();
	channelId = channel.value("id").toString();
	name = channel.value("snippet").toObject().value("title").toString();
	return !channelId.isEmpty();
}

struct Broadcast {
	QString id;
	QJsonObject snippet;
};

// The first broadcast from GET /liveBroadcasts, or none.
inline std::optional<Broadcast> firstBroadcast(const QByteArray &json)
{
	const QJsonArray items = QJsonDocument::fromJson(json).object().value("items").toArray();
	if (items.isEmpty())
		return std::nullopt;
	const QJsonObject item = items.first().toObject();
	const QString id = item.value("id").toString();
	if (id.isEmpty())
		return std::nullopt;
	return Broadcast{id, item.value("snippet").toObject()};
}

// The body of PUT /liveBroadcasts?part=snippet. YouTube clears any mutable snippet value left out and
// requires scheduledStartTime, so the broadcast's own values are sent back for what isn't changing. An
// empty title is kept as it is; a description is set only when the user added that field.
inline QByteArray broadcastUpdate(const Broadcast &broadcast, const QString &title,
				  const std::optional<QString> &description)
{
	QJsonObject snippet;
	for (const char *key : {"title", "description", "scheduledStartTime", "scheduledEndTime"})
		if (broadcast.snippet.contains(key))
			snippet.insert(key, broadcast.snippet.value(key));
	if (!title.isEmpty())
		snippet.insert("title", title);
	if (description)
		snippet.insert("description", *description);
	return QJsonDocument(QJsonObject{{"id", broadcast.id}, {"snippet", snippet}}).toJson(QJsonDocument::Compact);
}

// Google's reason, from an API error ({"error":{"message":...}}) or a sign-in error
// ({"error":"invalid_grant","error_description":...}).
inline QString message(const QByteArray &json)
{
	const QJsonObject root = QJsonDocument::fromJson(json).object();
	const QJsonValue error = root.value("error");
	if (error.isObject())
		return error.toObject().value("message").toString();
	return root.value("error_description").toString(error.toString());
}

} // namespace YouTubeApi
