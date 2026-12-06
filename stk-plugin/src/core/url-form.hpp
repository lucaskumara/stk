#pragma once

#include <QByteArray>
#include <QString>
#include <QUrl>
#include <initializer_list>
#include <utility>

// Percent-encoding for query strings and application/x-www-form-urlencoded bodies.
namespace UrlForm {

inline QByteArray form(std::initializer_list<std::pair<const char *, QString>> fields)
{
	QByteArray body;
	for (const auto &[key, value] : fields) {
		if (!body.isEmpty())
			body += '&';
		body += QByteArray(key) + '=' + QUrl::toPercentEncoding(value);
	}
	return body;
}

inline QString percent(const QString &value)
{
	return QString::fromLatin1(QUrl::toPercentEncoding(value));
}

} // namespace UrlForm
