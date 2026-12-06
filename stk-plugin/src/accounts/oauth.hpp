#pragma once

#include <QByteArray>
#include <QCryptographicHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QUrl>
#include <QUrlQuery>

// The parts of OAuth that Twitch, Kick and YouTube share, kept apart from the network code so they can
// be tested without OBS. See loopback.cpp for the PKCE listener and account-service.* for the refresh.
namespace OAuth {

struct Tokens {
	QString access;
	QString refresh;
};

// A token answer. A sign-in must bring a refresh token, and so must every Twitch refresh (its tokens work
// once). Kick and Google may leave it out on refresh; then the old one stays.
inline bool parseTokens(const QByteArray &json, Tokens &tokens, bool requireRefresh)
{
	const QJsonObject root = QJsonDocument::fromJson(json).object();
	tokens.access = root.value("access_token").toString();
	tokens.refresh = root.value("refresh_token").toString();
	return !tokens.access.isEmpty() && (!requireRefresh || !tokens.refresh.isEmpty());
}

// PKCE S256: base64url(sha256(verifier)), no padding.
inline QString challenge(const QString &verifier)
{
	return QString::fromLatin1(QCryptographicHash::hash(verifier.toLatin1(), QCryptographicHash::Sha256)
					   .toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
}

// What the browser sent to the local redirect: "GET /callback?code=...&state=... HTTP/1.1".
struct Callback {
	bool isCallback = false;
	QString code;
	QString state;
	QString error;
};

inline Callback parseRequestLine(const QByteArray &line)
{
	Callback callback;
	const QList<QByteArray> parts = line.trimmed().split(' ');
	if (parts.size() != 3 || parts[0] != "GET")
		return callback;
	const QUrl url(QString::fromLatin1(parts[1]));
	if (url.path() != QLatin1String("/callback"))
		return callback;
	const QUrlQuery query(url);
	callback.isCallback = true;
	callback.code = query.queryItemValue("code", QUrl::FullyDecoded);
	callback.state = query.queryItemValue("state", QUrl::FullyDecoded);
	callback.error = query.queryItemValue("error", QUrl::FullyDecoded);
	return callback;
}

} // namespace OAuth
