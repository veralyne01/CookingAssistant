#pragma once

#include <functional>
#include <string>

namespace Http {

enum class NetStatus {
  Ok,
  NoConnection,
  RateLimited,
  ServerError,
  BadResponse
};

struct Response {
  int status = 0;
  std::string body;
};

using Transport = std::function<Response()>;

NetStatus classify(int http_status);

Response with_retries(const Transport& transport, int attempts = 3,
                      int first_delay_ms = 300);

Response get(const std::string& host, const std::string& path);

const char* describe(NetStatus status);

}
