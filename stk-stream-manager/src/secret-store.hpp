#pragma once

#include <QString>

// Protects platform sign-in tokens before they are written to disk. Copied from stk-multistream.
namespace SecretStore {

// True when values are encrypted at rest on this platform (currently Windows only).
bool isEncrypted();

// Returns the text to write to disk, or an empty string if a non-empty secret could not be protected.
// Failing closed means a broken keystore loses the key instead of leaking it.
QString protect(const QString &plain);

enum class Result {
	Ok,
	// An old plaintext value from before encryption existed; it should be re-saved protected.
	Legacy,
	// Encrypted for a different user or machine, or corrupted.
	Failed,
};

Result unprotect(const QString &stored, QString &plain);

} // namespace SecretStore
