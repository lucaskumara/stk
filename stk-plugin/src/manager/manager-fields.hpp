#pragma once

#include <QString>
#include <QStringList>
#include <cstring>

// The optional stream info a platform can take, on top of the title and category all of them take.
// Mirrored by dock-ui/src/lib/fields.ts. Needs only Qt, so the tests can use it.
struct Field {
	const char *id;
	const char *platform;
};

inline constexpr Field FIELDS[] = {
	{"description", "youtube"},
};

namespace Fields {

constexpr int MAX_TITLE = 140;
constexpr int MAX_CATEGORY = 100;
constexpr int MAX_DESCRIPTION = 5000;

inline const Field *find(const QString &id)
{
	for (const Field &field : FIELDS)
		if (id == QLatin1String(field.id))
			return &field;
	return nullptr;
}

// Keeps the known fields once each, in the order given, so a hand-edited file can't add junk.
inline QStringList sanitise(const QStringList &ids)
{
	QStringList result;
	for (const QString &id : ids)
		if (find(id) && !result.contains(id))
			result.append(id);
	return result;
}

// Every text from the page or the settings file is cut to its limit before it is kept.
inline QString clip(const QString &text, int max)
{
	return text.left(max);
}

} // namespace Fields
