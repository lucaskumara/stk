#include "kick.hpp"

#include "core/http.hpp"
#include "kick-api.hpp"
#include "kick-secret.h"
#include "loopback.hpp"

namespace {

const std::string AUTH = "https://id.kick.com/oauth/token";
const std::string API = "https://api.kick.com/public";

using Http::bytes;
using Http::formHeaders;
using Http::jsonHeaders;

} // namespace

Kick::Kick(QObject *parent)
	: AccountService(QStringLiteral("Kick"), parent),
	  loopback_(new Loopback(QStringLiteral("Kick"), KickApi::PORT, this))
{
	connect(loopback_, &Loopback::codeReceived, this, &Kick::exchange);
	connect(loopback_, &Loopback::failed, this, &Kick::signInFailed);
}

Kick::~Kick()
{
	stop();
}

bool Kick::available()
{
	return KICK_CLIENT_SECRET[0] != '\0';
}

void Kick::signIn()
{
	loopback_->begin(KickApi::authorizeUrl);
}

void Kick::cancel()
{
	loopback_->cancel();
}

void Kick::exchange(const QString &code, const QString &verifier)
{
	start([this, code, verifier] {
		const Http::Response token = Http::send(
			"POST", AUTH, formHeaders(),
			KickApi::form({{"grant_type", "authorization_code"},
				       {"client_id", KickApi::CLIENT_ID},
				       {"client_secret", KICK_CLIENT_SECRET},
				       {"redirect_uri", KickApi::REDIRECT_URI},
				       {"code_verifier", verifier},
				       {"code", code}})
				.toStdString(),
			cancel_);
		OAuth::Tokens tokens;
		if (!token.ok || token.status != 200 || !OAuth::parseTokens(bytes(token.body), tokens, true)) {
			post([this] { emit signInFailed(noConnection_); });
			return;
		}
		const Http::Response user = Http::send("GET", API + "/v1/users", jsonHeaders(tokens.access), {}, cancel_);
		Account account;
		account.refreshToken = tokens.refresh;
		if (!user.ok || user.status != 200 || !KickApi::parseUser(bytes(user.body), account.userId, account.login)) {
			post([this] { emit signInFailed(noConnection_); });
			return;
		}
		post([this, account] { emit signedIn(account); });
	});
}

void Kick::sync(const Account &account, const QString &title, const QString &category)
{
	start([this, account, title, category] {
		OAuth::Tokens tokens;
		if (!refreshOrFail(AUTH,
				   KickApi::form({{"grant_type", "refresh_token"},
						  {"client_id", KickApi::CLIENT_ID},
						  {"client_secret", KICK_CLIENT_SECRET},
						  {"refresh_token", account.refreshToken}})
					   .toStdString(),
				   account.refreshToken, false, tokens))
			return;
		const QString next = tokens.refresh;
		const auto fail = [this, next](const QString &message) {
			post([this, message, next] { emit syncFailed(message, next, false); });
		};

		qint64 categoryId = 0;
		if (!category.isEmpty()) {
			const Http::Response search =
				Http::send("GET", API + "/v2/categories?name=" + KickApi::percent(category).toStdString(),
					   jsonHeaders(tokens.access), {}, cancel_);
			if (!search.ok)
				return fail(noConnection_);
			categoryId = KickApi::pickCategory(bytes(search.body), category);
			if (categoryId <= 0)
				return fail(QStringLiteral("Kick has no category called %1. Check the spelling.").arg(category));
		}

		const Http::Response patch = Http::send("PATCH", API + "/v1/channels", jsonHeaders(tokens.access),
							KickApi::channelPatch(title, categoryId).toStdString(), cancel_);
		if (!patch.ok)
			return fail(noConnection_);
		if (patch.status != 204 && patch.status != 200) {
			const QString reason = KickApi::message(bytes(patch.body));
			return fail(reason.isEmpty() ? QStringLiteral("Kick didn't accept the change. Try again.")
						     : QStringLiteral("Kick didn't accept the change: %1").arg(reason));
		}
		post([this, next] { emit synced(next); });
	});
}
