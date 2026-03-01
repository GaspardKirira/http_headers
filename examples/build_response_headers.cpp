#include <http_headers/http_headers.hpp>

#include <iostream>

int main()
{
  using http_headers::headers;

  headers h;

  h.set("Content-Type", "text/html");
  h.set("Connection", "close");
  h.add("Set-Cookie", "session=xyz; HttpOnly");

  std::string response =
      "HTTP/1.1 200 OK\r\n" +
      h.serialize();

  std::cout << response;

  return 0;
}
