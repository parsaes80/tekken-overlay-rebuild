#include "update/Http.h"

#include <windows.h>

#include <winhttp.h>

#include <vector>

namespace overlay::update {

namespace {

struct InternetHandle {
    HINTERNET Handle = nullptr;
    ~InternetHandle()
    {
        if (Handle)
            WinHttpCloseHandle(Handle);
    }
};

std::string Failure(const char* what)
{
    return std::string(what) + " failed (error " + std::to_string(GetLastError()) + ")";
}

} // namespace

FetchResult HttpGet(const std::string& url, const Sink& sink, std::string& error, const std::atomic<bool>* cancel)
{
    const std::wstring wideUrl(url.begin(), url.end()); // URLs here are ASCII
    URL_COMPONENTS parts {};
    parts.dwStructSize = sizeof parts;
    wchar_t host[256] {}, path[2048] {};
    parts.lpszHostName = host;
    parts.dwHostNameLength = std::size(host);
    parts.lpszUrlPath = path;
    parts.dwUrlPathLength = std::size(path);
    if (!WinHttpCrackUrl(wideUrl.c_str(), 0, 0, &parts)) {
        error = "bad URL " + url;
        return FetchResult::Failed;
    }

    InternetHandle session { WinHttpOpen(L"TekkenOverlay-Updater", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                         WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0) };
    if (!session.Handle) // before Windows 8.1
        session.Handle = WinHttpOpen(L"TekkenOverlay-Updater", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                                     WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session.Handle) {
        error = Failure("WinHttpOpen");
        return FetchResult::Failed;
    }
    WinHttpSetTimeouts(session.Handle, 10000, 10000, 15000, 15000);
    InternetHandle connection { WinHttpConnect(session.Handle, host, parts.nPort, 0) };
    const bool secure = parts.nScheme == INTERNET_SCHEME_HTTPS;
    InternetHandle request { connection.Handle ? WinHttpOpenRequest(connection.Handle, L"GET", path, nullptr,
                                                                     WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                                                     secure ? WINHTTP_FLAG_SECURE : 0)
                                               : nullptr };
    if (!request.Handle) {
        error = Failure("WinHttpOpenRequest");
        return FetchResult::Failed;
    }
    if (!WinHttpSendRequest(request.Handle, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
        || !WinHttpReceiveResponse(request.Handle, nullptr)) {
        error = Failure("connecting");
        return FetchResult::Failed;
    }
    DWORD status = 0, size = sizeof status;
    WinHttpQueryHeaders(request.Handle, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                        &status, &size, WINHTTP_NO_HEADER_INDEX);
    if (status == 404)
        return FetchResult::NotFound;
    if (status != 200) {
        error = "the server answered HTTP " + std::to_string(status);
        return FetchResult::Failed;
    }

    std::vector<char> buffer(64 * 1024);
    for (;;) {
        if (cancel && cancel->load()) {
            error = "cancelled";
            return FetchResult::Failed;
        }
        DWORD read = 0;
        if (!WinHttpReadData(request.Handle, buffer.data(), static_cast<DWORD>(buffer.size()), &read)) {
            error = Failure("downloading");
            return FetchResult::Failed;
        }
        if (read == 0)
            return FetchResult::Ok;
        if (!sink(buffer.data(), read)) {
            if (error.empty())
                error = "the download was larger than expected";
            return FetchResult::Failed;
        }
    }
}

} // namespace overlay::update
