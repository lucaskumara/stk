#include "twitch.hpp"

#include <chrono>

#include "core/http.hpp"
#include "twitch-api.hpp"

namespace {

const QString NO_CONNECTION = QStringLiteral("Couldn't reach Twitch. Check your connection and try again.");
const QString SIGNED_OUT = QStringLiteral("Your Twitch sign-in has expired. Connect Twitch again.");

const std::string AUTH = "https://id.twitch.tv/oauth2";
const std::string HELIX = "https://api.twitch.tv/helix";

using Http::bytes;
using Http::formHeaders;

std::string str(const QString &text)
{
	return text.toStdString();
}

std::vector<std::string> helixHeaders(const QString &access)
{
	std::vector<std::string> headers = Http::jsonHeaders(access);
	headers.push_back(std::string("Client-Id: ") + TwitchApi::CLIENT_ID);
	return headers;
}

} // namespace

Twitch::Twitch(QObject *parent) : Worker(parent) {}

Twitch::~Twitch()
{
	stop();
}

void Twitch::cancel()
{
	cancel_ = true;
}

void Twitch::signIn()
{
	start([this] {
		const Http::Response deviceResponse = Http::send(
			"POST", AUTH + "/device", formHeaders(),
			TwitchApi::form({{"client_id", TwitchApi::CLIENT_ID}, {"scopes", TwitchApi::SCOPES}}).toStdString(),
			cancel_);
		TwitchApi::DeviceCode device;
		if (!deviceResponse.ok || !TwitchApi::parseDevice(bytes(deviceResponse.body), device)) {
			post([this] { emit signInFailed(NO_CONNECTION); });
			return;
		}
		post([this, device] { emit codeReady(device.userCode, device.uri); });

		const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(device.expiresIn);
		int interval = device.interval;
		TwitchApi::Tokens tokens;
		while (true) {
			// Waits in small steps so cancelling (or closing OBS) is quick.
			for (int i = 0; i < interval * 10 && !cancel_; ++i)
				std::this_thread::sleep_for(std::chrono::milliseconds(100));
			if (cancel_)
				return;
			if (std::chrono::steady_clock::now() > deadline) {
				post([this] { emit signInFailed(QStringLiteral("The Twitch code expired. Connect again.")); });
				return;
			}
			const Http::Response poll = Http::send(
				"POST", AUTH + "/token", formHeaders(),
				TwitchApi::form({{"client_id", TwitchApi::CLIENT_ID},
						 {"scopes", TwitchApi::SCOPES},
						 {"device_code", device.deviceCode},
						 {"grant_type", "urn:ietf:params:oauth:grant-type:device_code"}})
					.toStdString(),
				cancel_);
			if (!poll.ok)
				continue; // a dropped request: try again on the next beat
			if (poll.status == 200 && TwitchApi::parseTokens(bytes(poll.body), tokens))
				break;
			const QString reason = TwitchApi::message(bytes(poll.body));
			if (reason == QLatin1String("authorization_pending"))
				continue;
			if (reason == QLatin1String("slow_down")) {
				interval += 5;
				continue;
			}
			post([this] {
				emit signInFailed(QStringLiteral("Twitch sign-in was declined or expired. Connect again."));
			});
			return;
		}

		const Http::Response user = Http::send("GET", HELIX + "/users", helixHeaders(tokens.access), {}, cancel_);
		Account account;
		account.userId = TwitchApi::first(bytes(user.body), "id");
		account.login = TwitchApi::first(bytes(user.body), "login");
		account.refreshToken = tokens.refresh;
		if (!user.ok || user.status != 200 || account.userId.isEmpty()) {
			post([this] { emit signInFailed(NO_CONNECTION); });
			return;
		}
		post([this, account] { emit signedIn(account); });
	});
}

void Twitch::sync(const Account &account, const QString &title, const QString &category)
{
	start([this, account, title, category] {
		const Http::Response refresh = Http::send(
			"POST", AUTH + "/token", formHeaders(),
			TwitchApi::form({{"client_id", TwitchApi::CLIENT_ID},
					 {"grant_type", "refresh_token"},
					 {"refresh_token", account.refreshToken}})
				.toStdString(),
			cancel_);
		TwitchApi::Tokens tokens;
		if (Http::signedOut(refresh.status)) {
			post([this] { emit syncFailed(SIGNED_OUT, QString(), true); });
			return;
		}
		if (!refresh.ok || refresh.status != 200 || !TwitchApi::parseTokens(bytes(refresh.body), tokens)) {
			post([this, account] { emit syncFailed(NO_CONNECTION, account.refreshToken, false); });
			return;
		}
		const QString next = tokens.refresh;
		const auto fail = [this, next](const QString &message) {
			post([this, message, next] { emit syncFailed(message, next, false); });
		};

		QString gameId;
		if (!category.isEmpty()) {
			// An exact name first, then Twitch's own search for the closest category.
			const Http::Response game = Http::send(
				"GET", HELIX + "/games?name=" + str(TwitchApi::percent(category)),
				helixHeaders(tokens.access), {}, cancel_);
			gameId = TwitchApi::first(bytes(game.body), "id");
			if (gameId.isEmpty()) {
				const Http::Response search = Http::send(
					"GET",
					HELIX + "/search/categories?first=1&query=" + str(TwitchApi::percent(category)),
					helixHeaders(tokens.access), {}, cancel_);
				if (!search.ok)
					return fail(NO_CONNECTION);
				gameId = TwitchApi::first(bytes(search.body), "id");
			}
			if (gameId.isEmpty())
				return fail(QStringLiteral("Twitch has no category called %1. Check the spelling.")
						    .arg(category));
		}

		const Http::Response patch =
			Http::send("PATCH", HELIX + "/channels?broadcaster_id=" + str(TwitchApi::percent(account.userId)),
				   helixHeaders(tokens.access), TwitchApi::channelPatch(title, gameId).toStdString(),
				   cancel_);
		if (!patch.ok)
			return fail(NO_CONNECTION);
		if (patch.status != 204) {
			const QString reason = TwitchApi::message(bytes(patch.body));
			return fail(reason.isEmpty() ? QStringLiteral("Twitch didn't accept the change. Try again.")
						     : QStringLiteral("Twitch didn't accept the change: %1").arg(reason));
		}
		post([this, next] { emit synced(next); });
	});
}
