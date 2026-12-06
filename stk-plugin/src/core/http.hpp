#pragma once

#include <atomic>
#include <string>
#include <vector>

#include <QByteArray>
#include <QString>

// One HTTPS request with libcurl. Blocking: call it from a Worker's thread, never the Qt thread.
namespace Http {

inline QByteArray bytes(const std::string &body)
{
	return QByteArray(body.data(), qsizetype(body.size()));
}

inline std::vector<std::string> formHeaders()
{
	return {"Content-Type: application/x-www-form-urlencoded"};
}

inline std::vector<std::string> jsonHeaders(const QString &access)
{
	return {"Authorization: Bearer " + access.toStdString(), "Content-Type: application/json"};
}

// Whether a refused token refresh means the sign-in is gone. Platforms answer 400 or 401 for a revoked
// or expired refresh token; anything else (5xx, 429) is the platform having trouble, so the token is kept.
inline bool signedOut(long refreshStatus)
{
	return refreshStatus == 400 || refreshStatus == 401;
}

struct Response {
	// False when no answer came back (no connection, timeout, cancelled).
	bool ok = false;
	long status = 0;
	std::string body;
};

// What most calls need is the default: a platform API answering in a few KB, no redirects.
struct Options {
	// Longer answers are cut off and count as no answer.
	size_t maxBody = 1024 * 1024;
	bool followRedirects = false;
	const char *userAgent = "stk";
	// A Cookie header, or nullptr.
	const char *cookie = nullptr;
};

// HTTPS only, with a 20 s timeout. Setting `cancel` makes it return early, so closing OBS never waits.
Response send(const char *method, const std::string &url, const std::vector<std::string> &headers,
	      const std::string &body, const std::atomic<bool> &cancel, const Options &options = {});

} // namespace Http
