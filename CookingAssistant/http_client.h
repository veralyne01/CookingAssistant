#pragma once

#include <functional>
#include <string>

namespace Http {

enum class NetStatus {
  Ok,
  NoConnection,  // нет сети, таймаут, обрыв
  RateLimited,   // HTTP 429
  ServerError,   // прочие коды, кроме 200
  BadResponse    // ответ получен, но разобрать его нельзя
};

struct Response {
  int status = 0;  // 0: запрос не удалось выполнить
  std::string body;
};

using Transport = std::function<Response()>;

NetStatus classify(int http_status);

// Повторяет запрос при временных ошибках (нет ответа, 429, 5xx).
Response with_retries(const Transport& transport, int attempts = 3,
                      int first_delay_ms = 300);

// HTTPS GET. host: имя сервера, path: путь с уже закодированными параметрами.
Response get(const std::string& host, const std::string& path);

// Сообщение для пользователя.
const char* describe(NetStatus status);

}  // namespace Http
