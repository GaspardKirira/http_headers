#include <http_headers/http_headers.hpp>

#include <iostream>

int main()
{
  using http_headers::headers;

  const std::string raw =
      "Host: example.com\r\n"
      "Content-Type: text/plain\r\n"
      "X-Trace: part1\r\n"
      "  part2\r\n"
      "\r\n";

  headers h = headers::parse(raw);

  std::cout << "Host: " << h.get("host") << "\n";
  std::cout << "Content-Type: " << h.get("CONTENT-TYPE") << "\n";
  std::cout << "X-Trace: " << h.get("x-trace") << "\n";

  return 0;
}
