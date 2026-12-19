#pragma once
// HTTP(S) GET through WinHTTP, following redirects; the Fetch used by update::Client.

#include <atomic>

#include "update/Client.h"

namespace overlay::update {

// cancel, if given, is checked between reads.
FetchResult HttpGet(const std::string& url, const Sink& sink, std::string& error, const std::atomic<bool>* cancel = nullptr);

} // namespace overlay::update
