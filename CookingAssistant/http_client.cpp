#include "http_client.h"

#include <chrono>
#include <thread>

#define NOMINMAX
#include <windows.h>
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")

namespace Http {
namespace {

struct Handle {
  HINTERNET h;
  explicit Handle(HINTERNET handle) : h(handle) {}
  ~Handle() {
    if (h) WinHttpCloseHandle(h);
  }
  Handle(const Handle&) = delete;
  Handle& operator=(const Handle&) = delete;
};

// Адрес состоит только из ASCII, поэтому расширение символов безопасно.
std::wstring to_wide(const std::string& ascii) {
  return std::wstring(ascii.begin(), ascii.end());
}

Response get_once(const std::string& host, const std::string& path) {
  Handle session(WinHttpOpen(L"CookingAssistant/1.0",
                             WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                             WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS,
                             0));
  if (!session.h) return {};
  WinHttpSetTimeouts(session.h, 5000, 5000, 10000, 10000);

  Handle connection(WinHttpConnect(session.h, to_wide(host).c_str(),
                                   INTERNET_DEFAULT_HTTPS_PORT, 0));
  if (!connection.h) return {};

  Handle request(WinHttpOpenRequest(
      connection.h, L"GET", to_wide(path).c_str(), nullptr,
      WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE));
  if (!request.h) return {};

  if (!WinHttpSendRequest(request.h, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                          WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
      !WinHttpReceiveResponse(request.h, nullptr)) {
    return {};
  }

  DWORD status = 0;
  DWORD status_size = sizeof(status);
  if (!WinHttpQueryHeaders(
          request.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
          WINHTTP_HEADER_NAME_BY_INDEX, &status, &status_size,
          WINHTTP_NO_HEADER_INDEX)) {
    return {};
  }

  Response response;
  response.status = static_cast<int>(status);
  while (true) {
    DWORD available = 0;
    // Обрыв во время чтения: неполное тело не возвращаем.
    if (!WinHttpQueryDataAvailable(request.h, &available)) return {};
    if (available == 0) break;
    std::string chunk(available, '\0');
    DWORD received = 0;
    if (!WinHttpReadData(request.h, chunk.data(), available, &received)) {
      return {};
    }
    response.body.append(chunk.data(), received);
  }
  return response;
}

}  // namespace

NetStatus classify(int http_status) {
  if (http_status == 200) return NetStatus::Ok;
  if (http_status == 0) return NetStatus::NoConnection;
  if (http_status == 429) return NetStatus::RateLimited;
  return NetStatus::ServerError;
}

Response with_retries(const Transport& transport, int attempts,
                      int first_delay_ms) {
  Response response;
  int delay = first_delay_ms;
  for (int attempt = 1; attempt <= attempts; ++attempt) {
    response = transport();
    const bool temporary = response.status == 0 || response.status == 429 ||
                           response.status >= 500;
    if (!temporary || attempt == attempts) break;
    std::this_thread::sleep_for(std::chrono::milliseconds(delay));
    delay *= 2;
  }
  return response;
}

Response get(const std::string& host, const std::string& path) {
  return with_retries([&] { return get_once(host, path); });
}

const char* describe(NetStatus status) {
  switch (status) {
    case NetStatus::Ok:
      return "OK";
    case NetStatus::NoConnection:
      return "No internet connection. Check your network and try again.";
    case NetStatus::RateLimited:
      return "The recipe server is receiving too many requests. Try later.";
    case NetStatus::ServerError:
      return "The recipe server returned an error. Try later.";
    case NetStatus::BadResponse:
      return "The recipe server sent an unreadable response. Try later.";
  }
  return "Unknown network error.";
}

}  // namespace Http
