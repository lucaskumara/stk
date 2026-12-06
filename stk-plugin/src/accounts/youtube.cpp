#include "youtube.hpp"

#include "core/http.hpp"
#include "loopback.hpp"
#include "youtube-api.hpp"
#include "youtube-secret.h"

namespace {

const QString NO_CONNECTION = QStringLiteral("Couldn't reach YouTube. Check your connection and try again.");
const QString SIGNED_OUT = QStringLiteral("Your YouTube sign-in has expired. Connect YouTube again.");

const std::string TOKEN = "https://oauth2.googleapis.com/token";
const std::string API = "https://www.googleapis.com/youtube/v3";

using Http::bytes;
using Http::formHeaders;
using Http::jsonHeaders;

QString refused(const Http::Response &response)
{
	const QString reason = YouTubeApi::message(bytes(response.body));
	return reason.isEmpty() ? QStringLiteral("YouTube didn't accept the change. Try again.")
				: QStringLiteral("YouTube didn't accept the change: %1").arg(reason);
}

} // namespace

YouTube::YouTube(QObject *parent)
	: Worker(parent),
	  loopback_(new Loopback(QStringLiteral("YouTube"), YouTubeApi::PORT, this))
{
	connect(loopback_, &Loopback::codeReceived, this, &YouTube::exchange);
	connect(loopback_, &Loopback::failed, this, &YouTube::signInFailed);
}

YouTube::~YouTube()
{
	stop();
}

bool YouTube::available()
{
	return YOUTUBE_CLIENT_SECRET[0] != '\0';
}

void YouTube::signIn()
{
	loopback_->begin(YouTubeApi::authorizeUrl);
}

void YouTube::cancel()
{
	loopback_->cancel();
}

void YouTube::exchange(const QString &code, const QString &verifier)
{
	start([this, code, verifier] {
		const Http::Response token = Http::send("POST", TOKEN, formHeaders(),
							YouTubeApi::form({{"grant_type", "authorization_code"},
									  {"client_id", YouTubeApi::CLIENT_ID},
									  {"client_secret", YOUTUBE_CLIENT_SECRET},
									  {"redirect_uri", YouTubeApi::REDIRECT_URI},
									  {"code_verifier", verifier},
									  {"code", code}})
								.toStdString(),
							cancel_);
		YouTubeApi::Tokens tokens;
		if (!token.ok || token.status != 200 || !YouTubeApi::parseTokens(bytes(token.body), tokens) ||
		    tokens.refresh.isEmpty()) {
			post([this] { emit signInFailed(NO_CONNECTION); });
			return;
		}
		const Http::Response channel = Http::send("GET", API + "/channels?part=snippet&mine=true",
							  jsonHeaders(tokens.access), {}, cancel_);
		Account account;
		account.refreshToken = tokens.refresh;
		if (!channel.ok || channel.status != 200) {
			post([this] { emit signInFailed(NO_CONNECTION); });
			return;
		}
		if (!YouTubeApi::parseChannel(bytes(channel.body), account.userId, account.login)) {
			post([this] {
				emit signInFailed(QStringLiteral(
					"That Google account has no YouTube channel. Connect with the account that has one."));
			});
			return;
		}
		post([this, account] { emit signedIn(account); });
	});
}

void YouTube::sync(const Account &account, const QString &title, const std::optional<QString> &description)
{
	start([this, account, title, description] {
		const auto fail = [this](const QString &message, const QString &refreshToken) {
			post([this, message, refreshToken] { emit syncFailed(message, refreshToken, false); });
		};
		if (title.size() > YouTubeApi::MAX_TITLE)
			return fail(QStringLiteral("YouTube titles can be at most %1 characters.").arg(YouTubeApi::MAX_TITLE),
				    account.refreshToken);

		const Http::Response refresh = Http::send("POST", TOKEN, formHeaders(),
							  YouTubeApi::form({{"grant_type", "refresh_token"},
									    {"client_id", YouTubeApi::CLIENT_ID},
									    {"client_secret", YOUTUBE_CLIENT_SECRET},
									    {"refresh_token", account.refreshToken}})
								  .toStdString(),
							  cancel_);
		YouTubeApi::Tokens tokens;
		if (Http::signedOut(refresh.status)) {
			post([this] { emit syncFailed(SIGNED_OUT, QString(), true); });
			return;
		}
		if (!refresh.ok || refresh.status != 200 || !YouTubeApi::parseTokens(bytes(refresh.body), tokens))
			return fail(NO_CONNECTION, account.refreshToken);
		const QString next = tokens.refresh.isEmpty() ? account.refreshToken : tokens.refresh;

		// The live broadcast if there is one, else the next scheduled one.
		std::optional<YouTubeApi::Broadcast> broadcast;
		for (const char *status : {"active", "upcoming"}) {
			const Http::Response list = Http::send(
				"GET",
				API + "/liveBroadcasts?part=snippet&broadcastType=all&maxResults=1&broadcastStatus=" + status,
				jsonHeaders(tokens.access), {}, cancel_);
			if (!list.ok)
				return fail(NO_CONNECTION, next);
			if (list.status != 200)
				return fail(refused(list), next);
			broadcast = YouTubeApi::firstBroadcast(bytes(list.body));
			if (broadcast)
				break;
		}
		if (!broadcast)
			return fail(QStringLiteral("YouTube has no live or scheduled stream to update. Schedule one in "
						   "YouTube Studio, then sync again."),
				    next);

		const Http::Response put =
			Http::send("PUT", API + "/liveBroadcasts?part=snippet", jsonHeaders(tokens.access),
				   YouTubeApi::broadcastUpdate(*broadcast, title, description).toStdString(), cancel_);
		if (!put.ok)
			return fail(NO_CONNECTION, next);
		if (put.status != 200)
			return fail(refused(put), next);
		post([this, next] { emit synced(next); });
	});
}
