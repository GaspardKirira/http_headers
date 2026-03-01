# http_headers

Robust HTTP header parser/serializer with case-insensitive lookup.

`http_headers` provides a deterministic, minimal abstraction for working with
HTTP header blocks:

- Parse raw header text (CRLF or LF)
- Case-insensitive lookup
- Preserve insertion order
- Support repeated headers (e.g. `Set-Cookie`)
- Serialize back to a valid HTTP header block

Header-only. Zero external dependencies.

## Download

https://vixcpp.com/registry/pkg/gaspardkirira/http_headers

## Why http_headers?

Working with HTTP headers manually often leads to:

- Incorrect case-sensitive comparisons
- Duplicate header handling bugs
- Loss of insertion order
- Incorrect CRLF formatting
- Broken folded header parsing
- Subtle whitespace issues

This library provides:

- Case-insensitive ASCII lookup
- Multiple-value support per header
- Deterministic insertion order storage
- Safe parsing with validation
- Correct CRLF serialization
- Optional obsolete line folding support

No HTTP framework.
No networking layer.
No hidden global state.

Just explicit header primitives.

## Installation

### Using Vix Registry

```bash
vix add gaspardkirira/http_headers
vix deps
```

### Manual

```bash
git clone https://github.com/GaspardKirira/http_headers.git
```

Add the `include/` directory to your project.

## Dependency

Requires C++17 or newer.

No external dependencies.

## Quick Examples

### Basic Usage

```cpp
#include <http_headers/http_headers.hpp>
#include <iostream>

int main()
{
    http_headers::headers h;

    h.add("Content-Type", "application/json");
    h.add("X-Request-Id", "abc-123");

    std::cout << h.get("content-type") << "\n"; // application/json
}
```

### Repeated Headers

```cpp
#include <http_headers/http_headers.hpp>
#include <iostream>

int main()
{
    http_headers::headers h;

    h.add("Set-Cookie", "a=1");
    h.add("Set-Cookie", "b=2");

    auto cookies = h.get_all("set-cookie");

    for (const auto& c : cookies)
        std::cout << c << "\n";
}
```

### Parse From Raw Block

```cpp
#include <http_headers/http_headers.hpp>
#include <iostream>

int main()
{
    const std::string raw =
        "Host: example.com\r\n"
        "Content-Type: text/plain\r\n"
        "\r\n";

    auto h = http_headers::headers::parse(raw);

    std::cout << h.get("host") << "\n"; // example.com
}
```

### Serialize

```cpp
#include <http_headers/http_headers.hpp>
#include <iostream>

int main()
{
    http_headers::headers h;

    h.set("Content-Type", "text/html");
    h.set("Connection", "close");

    std::cout << h.serialize();
}
```

## API Overview

```cpp
// Construction
http_headers::headers h;

// Modification
h.add(name, value);
h.set(name, value);
h.remove(name);
h.clear();

// Lookup
h.has(name);
h.get(name);
h.get_all(name);

// Parsing / Serialization
http_headers::headers::parse(raw_block);
h.serialize();
```

## Semantics

- Header names are case-insensitive (ASCII).
- Original casing is preserved for serialization.
- Multiple entries per name are supported.
- Parsing stops at the first empty line.
- Folded lines (starting with SP/HTAB) are appended to the previous header.
- Invalid lines throw `std::runtime_error`.

## Complexity

Let:

- N = number of header entries

| Operation | Time Complexity |
|----------|------------------|
| Add      | O(1)             |
| Lookup   | O(1) average     |
| Remove   | O(N)             |
| Parse    | O(N)             |
| Serialize| O(N)             |

## Design Principles

- Deterministic behavior
- Explicit semantics
- Minimal abstraction
- Standards-aware (RFC-style casing rules)
- Header-only simplicity
- No hidden allocations beyond internal containers

This library focuses strictly on header manipulation.

If you need:

- Full HTTP request/response parsing
- Streaming parsers
- HTTP/2 or HTTP/3 support
- Networking or server logic

Build them on top of this layer.

## Tests

```bash
vix build
vix test
```

Tests verify:

- Case-insensitive lookup
- Duplicate header handling
- Parsing correctness
- Serialization correctness
- Removal semantics

## License

MIT License\
Copyright (c) Gaspard Kirira

