#pragma once

#include <QDir>
#include <QFileInfo>
#include <QString>

// Where the dock's page is, from the path OBS gives. A portable OBS gives one relative to the folder it
// runs in, which a file:// address can't hold.
inline QString absolutePageFile(const QString &path)
{
	return QDir::cleanPath(QFileInfo(path).absoluteFilePath());
}
