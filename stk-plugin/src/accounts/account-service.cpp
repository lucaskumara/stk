#include "account-service.hpp"

#include "core/http.hpp"

AccountService::AccountService(const QString &platform, QObject *parent)
	: Worker(parent),
	  noConnection_(QStringLiteral("Couldn't reach %1. Check your connection and try again.").arg(platform)),
	  signedOut_(QStringLiteral("Your %1 sign-in has expired. Connect %1 again.").arg(platform))
{
}

bool AccountService::refreshOrFail(const std::string &url, const std::string &form, const QString &refreshToken,
				   bool requireRefresh, OAuth::Tokens &tokens)
{
	const Http::Response refresh = Http::send("POST", url, Http::formHeaders(), form, cancel_);
	if (Http::signedOut(refresh.status)) {
		post([this] { emit syncFailed(signedOut_, QString(), true); });
		return false;
	}
	if (!refresh.ok || refresh.status != 200 ||
	    !OAuth::parseTokens(Http::bytes(refresh.body), tokens, requireRefresh)) {
		post([this, refreshToken] { emit syncFailed(noConnection_, refreshToken, false); });
		return false;
	}
	if (tokens.refresh.isEmpty())
		tokens.refresh = refreshToken;
	return true;
}
