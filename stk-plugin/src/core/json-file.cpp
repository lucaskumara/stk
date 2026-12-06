#include "json-file.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>

#include <obs-module.h>
#include <plugin-support.h>

namespace {

// The real files are a few KB at most; anything much bigger is not ours.
constexpr qint64 MAX_FILE_BYTES = 64 * 1024;

} // namespace

namespace JsonFile {

QString path(const char *name)
{
	char *path = obs_module_config_path(name);
	const QString result = QString::fromUtf8(path);
	bfree(path);
	return result;
}

QJsonObject read(const char *name)
{
	QFile file(path(name));
	if (!file.exists() || file.size() > MAX_FILE_BYTES || !file.open(QIODevice::ReadOnly))
		return {};
	return QJsonDocument::fromJson(file.readAll()).object();
}

void write(const char *name, const QJsonObject &root, const char *what)
{
	const QString target = path(name);
	QDir().mkpath(QFileInfo(target).absolutePath());
	QSaveFile file(target);
	if (!file.open(QIODevice::WriteOnly)) {
		obs_log(LOG_WARNING, "Could not save %s", what);
		return;
	}
	// Owner-only before any content is written: off Windows, secrets are stored unencrypted. Only after
	// open() is there a file to restrict; called earlier it does nothing.
	file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
	file.write(QJsonDocument(root).toJson());
	if (!file.commit())
		obs_log(LOG_WARNING, "Could not save %s", what);
}

} // namespace JsonFile
