#include <http_headers/http_headers.hpp>

#include <iostream>

int main()
{
  using http_headers::headers;

  headers h;

  // Add headers
  h.add("Content-Type", "application/json");
  h.add("X-Request-Id", "abc-123");
  h.add("Set-Cookie", "a=1");
  h.add("Set-Cookie", "b=2");

  // Case-insensitive lookup
  std::cout << "Content-Type: " << h.get("content-type") << "\n";

  // Multiple values
  auto cookies = h.get_all("set-cookie");
  for (const auto &c : cookies)
  {
    std::cout << "Cookie: " << c << "\n";
  }

  // Serialize
  std::cout << "\nSerialized headers:\n";
  std::cout << h.serialize();

  return 0;
}
