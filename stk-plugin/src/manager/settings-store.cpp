#include "settings-store.hpp"

#include <QJsonArray>
#include <QJsonObject>

#include "core/json-file.hpp"
#include "manager-fields.hpp"

namespace {

constexpr const char *FILE_NAME = "stream-info.json";

} // namespace

namespace StreamInfoStore {

StreamInfo load()
{
	const QJsonObject root = JsonFile::read(FILE_NAME);
	StreamInfo info;
	info.title = Fields::clip(root.value("title").toString(), Fields::MAX_TITLE);
	info.category = Fields::clip(root.value("category").toString(), Fields::MAX_CATEGORY);
	info.description = Fields::clip(root.value("description").toString(), Fields::MAX_DESCRIPTION);
	QStringList added;
	for (const QJsonValue &value : root.value("added").toArray())
		added.append(value.toString());
	info.added = Fields::sanitise(added);
	return info;
}

void save(const StreamInfo &info)
{
	JsonFile::write(FILE_NAME,
			QJsonObject{{"title", info.title},
				    {"category", info.category},
				    {"description", info.description},
				    {"added", QJsonArray::fromStringList(info.added)}},
			"stream info");
}

} // namespace StreamInfoStore
