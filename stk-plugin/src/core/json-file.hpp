#pragma once

#include <QJsonObject>
#include <QString>

// The plugin's settings files: JSON in OBS's per-module config folder (plugin_config/stk/).
namespace JsonFile {

// Where `name` lives.
QString path(const char *name);

// The file's object, or an empty one when it is missing, unreadable, not JSON or too big to be ours.
QJsonObject read(const char *name);

// Writes atomically (a half-written file never replaces a good one), readable by the current user only.
// Logs `what` when it fails.
void write(const char *name, const QJsonObject &root, const char *what);

} // namespace JsonFile
