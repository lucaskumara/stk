#include "secret-store.hpp"

#include <QByteArray>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincrypt.h>
#endif

namespace SecretStore {

#ifdef _WIN32

namespace {

const QString PREFIX = QStringLiteral("dpapi:");

// Ties the encrypted blob to this plugin, so another program running as the same user can't just
// call CryptUnprotectData on our file contents.
DATA_BLOB entropyBlob()
{
	static const char ENTROPY[] = "stk-stream-manager/sign-in/v1";
	return DATA_BLOB{static_cast<DWORD>(sizeof(ENTROPY) - 1),
			 reinterpret_cast<BYTE *>(const_cast<char *>(ENTROPY))};
}

} // namespace

bool isEncrypted()
{
	return true;
}

QString protect(const QString &plain)
{
	if (plain.isEmpty())
		return QString();

	QByteArray bytes = plain.toUtf8();
	DATA_BLOB input{static_cast<DWORD>(bytes.size()), reinterpret_cast<BYTE *>(bytes.data())};
	DATA_BLOB entropy = entropyBlob();
	DATA_BLOB output{};

	const BOOL ok = CryptProtectData(&input, L"STK Stream Manager sign-in", &entropy, nullptr, nullptr,
					 CRYPTPROTECT_UI_FORBIDDEN, &output);
	SecureZeroMemory(bytes.data(), static_cast<SIZE_T>(bytes.size()));
	if (!ok)
		return QString();

	const QByteArray blob(reinterpret_cast<const char *>(output.pbData), static_cast<qsizetype>(output.cbData));
	LocalFree(output.pbData);
	return PREFIX + QString::fromLatin1(blob.toBase64());
}

Result unprotect(const QString &stored, QString &plain)
{
	plain.clear();
	if (stored.isEmpty())
		return Result::Ok;

	if (!stored.startsWith(PREFIX)) {
		plain = stored;
		return Result::Legacy;
	}

	QByteArray blob = QByteArray::fromBase64(stored.mid(PREFIX.size()).toLatin1());
	if (blob.isEmpty())
		return Result::Failed;

	DATA_BLOB input{static_cast<DWORD>(blob.size()), reinterpret_cast<BYTE *>(blob.data())};
	DATA_BLOB entropy = entropyBlob();
	DATA_BLOB output{};

	if (!CryptUnprotectData(&input, nullptr, &entropy, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &output))
		return Result::Failed;

	plain = QString::fromUtf8(reinterpret_cast<const char *>(output.pbData), static_cast<qsizetype>(output.cbData));
	SecureZeroMemory(output.pbData, output.cbData);
	LocalFree(output.pbData);
	return Result::Ok;
}

#else

// No OS keystore is wired up on this platform yet. The settings file is restricted to the current
// user (see SettingsStore), which matches how OBS itself stores stream keys.
bool isEncrypted()
{
	return false;
}

QString protect(const QString &plain)
{
	return plain;
}

Result unprotect(const QString &stored, QString &plain)
{
	plain = stored;
	return Result::Ok;
}

#endif

} // namespace SecretStore
