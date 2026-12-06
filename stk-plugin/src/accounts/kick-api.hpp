#pragma once

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QUrl>

#include "core/url-form.hpp"

// What goes to and comes from Kick's sign-in (OAuth 2.1 with PKCE) and public API, kept apart from the
// network code so it can be tested without OBS. See kick.cpp for the calls themselves, and oauth.hpp for
// the PKCE and redirect parts shared with YouTube.
namespace KickApi {

inline constexpr const char *CLIENT_ID = "01M96JN90NKEVB0XGXZRA8WS4Q";
// Must match the redirect URL in the app's settings on Kick exactly.
inline constexpr quint16 PORT = 43117;
inline constexpr const char *REDIRECT_URI = "http://localhost:43117/callback";
inline constexpr const char *SCOPES = "user:read channel:write";

using UrlForm::form;
using UrlForm::percent;

inline QUrl authorizeUrl(const QString &codeChallenge, const QString &state)
{
	QUrl url(QStringLiteral("https://id.kick.com/oauth/authorize"));
	url.setQuery(QString::fromLatin1(form({{"response_type", "code"},
					       {"client_id", CLIENT_ID},
					       {"redirect_uri", REDIRECT_URI},
					       {"scope", SCOPES},
					       {"code_challenge", codeChallenge},
					       {"code_challenge_method", "S256"},
					       {"state", state}})),
		     QUrl::StrictMode);
	return url;
}

struct Tokens {
	QString access;
	// Kick may not send a new one on refresh; then the old one stays.
	QString refresh;
};

inline bool parseTokens(const QByteArray &json, Tokens &tokens)
{
	const QJsonObject root = QJsonDocument::fromJson(json).object();
	tokens.access = root.value("access_token").toString();
	tokens.refresh = root.value("refresh_token").toString();
	return !tokens.access.isEmpty();
}

// The signed-in user, from GET /public/v1/users: data[0].user_id (a number) and name.
inline bool parseUser(const QByteArray &json, QString &userId, QString &name)
{
	const QJsonArray data = QJsonDocument::fromJson(json).object().value("data").toArray();
	if (data.isEmpty())
		return false;
	const QJsonObject user = data.first().toObject();
	const qint64 id = user.value("user_id").toInteger();
	userId = id > 0 ? QString::number(id) : QString();
	name = user.value("name").toString();
	return !userId.isEmpty();
}

// From GET /public/v2/categories?name=...: the category whose name matches (ignoring case), else the
// first one Kick returned, else 0.
inline qint64 pickCategory(const QByteArray &json, const QString &name)
{
	const QJsonArray data = QJsonDocument::fromJson(json).object().value("data").toArray();
	for (const QJsonValue &value : data)
		if (value.toObject().value("name").toString().compare(name, Qt::CaseInsensitive) == 0)
			return value.toObject().value("id").toInteger();
	return data.isEmpty() ? 0 : data.first().toObject().value("id").toInteger();
}

// The body of PATCH /public/v1/channels. Empty values are left out, so they stay as they are on Kick.
inline QByteArray channelPatch(const QString &title, qint64 categoryId)
{
	QJsonObject body;
	if (!title.isEmpty())
		body.insert("stream_title", title);
	if (categoryId > 0)
		body.insert("category_id", categoryId);
	return QJsonDocument(body).toJson(QJsonDocument::Compact);
}

} // namespace KickApi
