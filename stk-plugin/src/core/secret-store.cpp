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

DATA_BLOB entropyBlob(const Purpose &purpose)
{
	return DATA_BLOB{static_cast<DWORD>(qstrlen(purpose.entropy)),
			 reinterpret_cast<BYTE *>(const_cast<char *>(purpose.entropy))};
}

} // namespace

QString protect(const QString &plain, const Purpose &purpose)
{
	if (plain.isEmpty())
		return QString();

	QByteArray bytes = plain.toUtf8();
	DATA_BLOB input{static_cast<DWORD>(bytes.size()), reinterpret_cast<BYTE *>(bytes.data())};
	DATA_BLOB entropy = entropyBlob(purpose);
	DATA_BLOB output{};

	const BOOL ok = CryptProtectData(&input, purpose.description, &entropy, nullptr, nullptr,
					 CRYPTPROTECT_UI_FORBIDDEN, &output);
	SecureZeroMemory(bytes.data(), static_cast<SIZE_T>(bytes.size()));
	if (!ok)
		return QString();

	const QByteArray blob(reinterpret_cast<const char *>(output.pbData), static_cast<qsizetype>(output.cbData));
	LocalFree(output.pbData);
	return PREFIX + QString::fromLatin1(blob.toBase64());
}

bool unprotect(const QString &stored, QString &plain, const Purpose &purpose)
{
	plain.clear();
	if (stored.isEmpty())
		return true;
	if (!stored.startsWith(PREFIX))
		return false;

	QByteArray blob = QByteArray::fromBase64(stored.mid(PREFIX.size()).toLatin1());
	if (blob.isEmpty())
		return false;

	DATA_BLOB input{static_cast<DWORD>(blob.size()), reinterpret_cast<BYTE *>(blob.data())};
	DATA_BLOB entropy = entropyBlob(purpose);
	DATA_BLOB output{};

	if (!CryptUnprotectData(&input, nullptr, &entropy, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &output))
		return false;

	plain = QString::fromUtf8(reinterpret_cast<const char *>(output.pbData), static_cast<qsizetype>(output.cbData));
	SecureZeroMemory(output.pbData, output.cbData);
	LocalFree(output.pbData);
	return true;
}

#else

// No OS keystore is wired up on this platform yet. The settings files are owner-only (JsonFile), which
// matches how OBS itself stores stream keys.
QString protect(const QString &plain, const Purpose &)
{
	return plain;
}

bool unprotect(const QString &stored, QString &plain, const Purpose &)
{
	plain = stored;
	return true;
}

#endif

} // namespace SecretStore
