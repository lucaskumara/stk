#pragma once

#include <QString>

// Protects secrets (stream keys, sign-in tokens) before they are written to disk: Windows DPAPI, tied to
// the current user and to what the secret is for. Elsewhere it passes values through, and the settings
// files are owner-only (see JsonFile), as OBS keeps its own stream keys.
namespace SecretStore {

// What a secret is for. The entropy ties the encrypted blob to it, so another program running as the
// same user can't just call CryptUnprotectData on our files. Never change these: they are what the
// saved files were encrypted with, by the separate plugins STK came from.
struct Purpose {
	const char *entropy;
	const wchar_t *description;
};
inline constexpr Purpose STREAM_KEY{"stk-multistream/stream-key/v1", L"STK Multistream stream key"};
inline constexpr Purpose SIGN_IN{"stk-stream-manager/sign-in/v1", L"STK Stream Manager sign-in"};

// Returns the text to write to disk, or an empty string if a non-empty secret could not be protected.
// Failing closed means a broken keystore loses the secret instead of leaking it.
QString protect(const QString &plain, const Purpose &purpose);

// False when the stored value can't be read here: encrypted for another user or machine, corrupted, or
// not one of ours. `plain` is then empty. An empty stored value is fine and gives an empty `plain`.
bool unprotect(const QString &stored, QString &plain, const Purpose &purpose);

} // namespace SecretStore
