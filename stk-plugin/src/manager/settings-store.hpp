#pragma once

#include <QString>
#include <QStringList>

// stream-info.json: the title, category and optional fields the user has typed. Nothing here is secret;
// sign-ins are in AccountsStore.
namespace StreamInfoStore {

struct StreamInfo {
	QString title;
	QString category;
	QString description;
	// Optional fields on the form, in the order added (ids from manager-fields.hpp).
	QStringList added;
};

StreamInfo load();
void save(const StreamInfo &info);

} // namespace StreamInfoStore
