#include <http_headers/http_headers.hpp>

#include <cassert>
#include <string>
#include <vector>

using http_headers::headers;

static void test_case_insensitive_lookup()
{
  headers h;
  h.add("Content-Type", "text/plain");
  h.add("X-Request-Id", "abc");

  assert(h.has("content-type"));
  assert(h.has("CONTENT-TYPE"));
  assert(h.get("CONTENT-TYPE") == "text/plain");

  assert(h.get("x-request-id") == "abc");
  assert(h.get("X-REQUEST-ID") == "abc");
}

static void test_duplicates_and_set()
{
  headers h;
  h.add("Set-Cookie", "a=1");
  h.add("Set-Cookie", "b=2");

  auto all = h.get_all("set-cookie");
  assert(all.size() == 2);
  assert(all[0] == "a=1");
  assert(all[1] == "b=2");

  h.set("Set-Cookie", "c=3");
  all = h.get_all("SET-COOKIE");
  assert(all.size() == 1);
  assert(all[0] == "c=3");
}

static void test_parse_and_serialize()
{
  const std::string raw =
      "Host: example.com\r\n"
      "Content-Type: text/plain\r\n"
      "Set-Cookie: a=1\r\n"
      "Set-Cookie: b=2\r\n"
      "\r\n"
      "body starts here";

  headers h = headers::parse(raw);

  assert(h.get("host") == "example.com");
  assert(h.get("CONTENT-TYPE") == "text/plain");

  auto cookies = h.get_all("set-cookie");
  assert(cookies.size() == 2);
  assert(cookies[0] == "a=1");
  assert(cookies[1] == "b=2");

  const std::string out = h.serialize();
  // Must end with blank line.
  assert(out.size() >= 2);
  assert(out.substr(out.size() - 2) == "\r\n");

  // Should include key lines.
  assert(out.find("Host: example.com\r\n") != std::string::npos);
  assert(out.find("Content-Type: text/plain\r\n") != std::string::npos);
}

static void test_obs_fold()
{
  const std::string raw =
      "X-Long: hello\r\n"
      "  world\r\n"
      "\r\n";

  headers h = headers::parse(raw);
  assert(h.get("x-long") == "hello world");
}

static void test_remove()
{
  headers h;
  h.add("A", "1");
  h.add("B", "2");
  h.add("A", "3");

  assert(h.get_all("a").size() == 2);
  h.remove("a");
  assert(!h.has("A"));
  assert(h.get("A").empty());
  assert(h.size() == 1);
  assert(h.get("b") == "2");
}

int main()
{
  test_case_insensitive_lookup();
  test_duplicates_and_set();
  test_parse_and_serialize();
  test_obs_fold();
  test_remove();
  return 0;
}
