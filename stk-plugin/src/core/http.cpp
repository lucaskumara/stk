#include "http.hpp"

#include <curl/curl.h>

namespace {

constexpr long TIMEOUT_SECONDS = 20;
constexpr long MAX_REDIRECTS = 5;

struct Transfer {
	std::string body;
	size_t maxBody;
	const std::atomic<bool> *cancel;
};

size_t onData(char *data, size_t size, size_t count, void *userData)
{
	auto *transfer = static_cast<Transfer *>(userData);
	const size_t bytes = size * count;
	if (transfer->body.size() + bytes > transfer->maxBody)
		return 0; // makes curl stop with an error
	transfer->body.append(data, bytes);
	return bytes;
}

int onProgress(void *userData, curl_off_t, curl_off_t, curl_off_t, curl_off_t)
{
	// Non-zero aborts the transfer, so closing OBS never waits out the timeout.
	return static_cast<Transfer *>(userData)->cancel->load() ? 1 : 0;
}

} // namespace

namespace Http {

Response send(const char *method, const std::string &url, const std::vector<std::string> &headers,
	      const std::string &body, const std::atomic<bool> &cancel, const Options &options)
{
	Response response;
	CURL *curl = curl_easy_init();
	if (!curl)
		return response;

	Transfer transfer{{}, options.maxBody, &cancel};
	curl_slist *list = nullptr;
	for (const std::string &header : headers)
		list = curl_slist_append(list, header.c_str());

	curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
	curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method);
	if (!body.empty()) {
		curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
		curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, long(body.size()));
	}
	curl_easy_setopt(curl, CURLOPT_HTTPHEADER, list);
	curl_easy_setopt(curl, CURLOPT_PROTOCOLS_STR, "https");
	curl_easy_setopt(curl, CURLOPT_TIMEOUT, TIMEOUT_SECONDS);
	curl_easy_setopt(curl, CURLOPT_USERAGENT, options.userAgent);
	if (options.followRedirects) {
		curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
		curl_easy_setopt(curl, CURLOPT_MAXREDIRS, MAX_REDIRECTS);
		curl_easy_setopt(curl, CURLOPT_REDIR_PROTOCOLS_STR, "https");
	}
	if (options.cookie)
		curl_easy_setopt(curl, CURLOPT_COOKIE, options.cookie);
	// Whatever compression curl can undo; a web page is much smaller compressed.
	curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, "");
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, onData);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, &transfer);
	curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, onProgress);
	curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &transfer);
	curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);

	response.ok = curl_easy_perform(curl) == CURLE_OK;
	curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response.status);
	curl_slist_free_all(list);
	curl_easy_cleanup(curl);
	response.body = std::move(transfer.body);
	return response;
}

} // namespace Http
