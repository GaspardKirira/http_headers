/**
 * @file http_headers.hpp
 * @brief Robust HTTP header parser/serializer with case-insensitive lookup.
 *
 * This header provides a small, deterministic utility to:
 * - parse HTTP header blocks (CRLF or LF)
 * - store headers in insertion order
 * - perform case-insensitive lookup (RFC-style)
 * - support repeated headers (e.g. Set-Cookie)
 * - serialize back to a header block
 *
 * Notes:
 * - Parsing stops at the first empty line.
 * - Obsolete line folding is supported: lines starting with SP/HTAB
 *   are appended to the previous header value (with a single space).
 *
 * Requirements: C++17+
 */

#ifndef HTTP_HEADERS_HTTP_HEADERS_HPP
#define HTTP_HEADERS_HTTP_HEADERS_HPP

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace http_headers
{
  /**
   * @brief Case-insensitive ASCII lower helper.
   */
  namespace detail
  {
    inline char ascii_lower(char c) noexcept
    {
      if (c >= 'A' && c <= 'Z')
        return static_cast<char>(c - 'A' + 'a');
      return c;
    }

    inline std::string lower_ascii(std::string_view s)
    {
      std::string out;
      out.reserve(s.size());
      for (char c : s)
        out.push_back(ascii_lower(c));
      return out;
    }

    inline bool is_space_or_tab(char c) noexcept
    {
      return c == ' ' || c == '\t';
    }

    inline void ltrim_inplace(std::string &s)
    {
      std::size_t i = 0;
      while (i < s.size() && is_space_or_tab(s[i]))
        ++i;
      if (i > 0)
        s.erase(0, i);
    }

    inline void rtrim_inplace(std::string &s)
    {
      while (!s.empty() && is_space_or_tab(s.back()))
        s.pop_back();
    }

    inline std::string trim_copy(std::string s)
    {
      ltrim_inplace(s);
      rtrim_inplace(s);
      return s;
    }

    inline std::vector<std::string_view> split_lines(std::string_view input)
    {
      // Accept either "\r\n" or "\n".
      std::vector<std::string_view> lines;
      std::size_t i = 0;

      while (i < input.size())
      {
        std::size_t j = i;
        while (j < input.size() && input[j] != '\n')
          ++j;

        // line is [i, j) without trailing '\r'
        std::size_t end = j;
        if (end > i && input[end - 1] == '\r')
          --end;

        lines.emplace_back(input.data() + i, end - i);

        if (j == input.size())
          break;

        i = j + 1;
      }

      return lines;
    }

    struct ci_hash
    {
      std::size_t operator()(const std::string &s) const noexcept
      {
        // Simple FNV-1a over lowercased ASCII.
        std::size_t h = static_cast<std::size_t>(1469598103934665603ull);
        for (char c : s)
        {
          const unsigned char lc = static_cast<unsigned char>(ascii_lower(c));
          h ^= static_cast<std::size_t>(lc);
          h *= static_cast<std::size_t>(1099511628211ull);
        }
        return h;
      }
    };

    struct ci_eq
    {
      bool operator()(const std::string &a, const std::string &b) const noexcept
      {
        if (a.size() != b.size())
          return false;
        for (std::size_t i = 0; i < a.size(); ++i)
        {
          if (ascii_lower(a[i]) != ascii_lower(b[i]))
            return false;
        }
        return true;
      }
    };
  } // namespace detail

  /**
   * @brief Header entry as stored (preserves original name casing).
   */
  struct header
  {
    std::string name;
    std::string value;
  };

  /**
   * @brief HTTP headers container with insertion order + case-insensitive lookup.
   */
  class headers
  {
  public:
    headers() = default;

    /**
     * @brief Remove all headers.
     */
    void clear()
    {
      items_.clear();
      index_.clear();
    }

    /**
     * @brief Number of stored header entries (includes duplicates).
     */
    std::size_t size() const noexcept { return items_.size(); }

    /**
     * @brief True if no headers.
     */
    bool empty() const noexcept { return items_.empty(); }

    /**
     * @brief Add a header (does not replace existing).
     */
    void add(std::string name, std::string value)
    {
      const std::string key = detail::lower_ascii(name);

      const std::size_t pos = items_.size();
      items_.push_back(header{std::move(name), detail::trim_copy(std::move(value))});
      index_[key].push_back(pos);
    }

    /**
     * @brief Set a header (replaces all existing entries with the same name).
     */
    void set(std::string name, std::string value)
    {
      remove(name);
      add(std::move(name), std::move(value));
    }

    /**
     * @brief Remove all entries for a header name (case-insensitive).
     */
    void remove(std::string_view name)
    {
      if (items_.empty())
        return;

      const std::string key = detail::lower_ascii(name);
      const auto it = index_.find(key);
      if (it == index_.end())
        return;

      // Mark-to-remove using a boolean vector.
      std::vector<bool> rm(items_.size(), false);
      for (std::size_t pos : it->second)
      {
        if (pos < rm.size())
          rm[pos] = true;
      }

      // Rebuild items_ and index_.
      std::vector<header> new_items;
      new_items.reserve(items_.size());

      for (std::size_t i = 0; i < items_.size(); ++i)
      {
        if (!rm[i])
          new_items.push_back(std::move(items_[i]));
      }

      items_ = std::move(new_items);
      rebuild_index();
    }

    /**
     * @brief Case-insensitive existence check.
     */
    bool has(std::string_view name) const
    {
      const std::string key = detail::lower_ascii(name);
      const auto it = index_.find(key);
      return it != index_.end() && !it->second.empty();
    }

    /**
     * @brief Get the first value for a header name, or empty string if missing.
     */
    std::string get(std::string_view name) const
    {
      const std::string key = detail::lower_ascii(name);
      const auto it = index_.find(key);
      if (it == index_.end() || it->second.empty())
        return "";

      const std::size_t pos = it->second.front();
      if (pos >= items_.size())
        return "";

      return items_[pos].value;
    }

    /**
     * @brief Get all values for a header name (preserves insertion order for that name).
     */
    std::vector<std::string> get_all(std::string_view name) const
    {
      std::vector<std::string> out;
      const std::string key = detail::lower_ascii(name);
      const auto it = index_.find(key);
      if (it == index_.end())
        return out;

      out.reserve(it->second.size());
      for (std::size_t pos : it->second)
      {
        if (pos < items_.size())
          out.push_back(items_[pos].value);
      }
      return out;
    }

    /**
     * @brief Access all stored header entries in insertion order.
     */
    const std::vector<header> &items() const noexcept { return items_; }

    /**
     * @brief Serialize headers to a CRLF-terminated header block (without the initial status/request line).
     *
     * The returned string ends with "\r\n" (blank line terminator).
     */
    std::string serialize() const
    {
      std::string out;
      // Rough reserve: "Name: Value\r\n" per header + final "\r\n"
      out.reserve(items_.size() * 24 + 2);

      for (const auto &h : items_)
      {
        out.append(h.name);
        out.append(": ");
        out.append(h.value);
        out.append("\r\n");
      }
      out.append("\r\n");
      return out;
    }

    /**
     * @brief Parse a header block into a headers container.
     *
     * @param header_block Raw header lines (CRLF or LF). Parsing stops at the first empty line.
     * @throws std::runtime_error on invalid header line format.
     */
    static headers parse(std::string_view header_block)
    {
      headers hs;

      const auto lines = detail::split_lines(header_block);

      bool have_prev = false;
      std::size_t prev_index = 0;

      for (std::string_view line_sv : lines)
      {
        // Stop on empty line (end of headers).
        if (line_sv.empty())
          break;

        // Obsolete line folding: starts with SP/HTAB.
        if (!line_sv.empty() && detail::is_space_or_tab(line_sv.front()))
        {
          if (!have_prev)
            throw std::runtime_error("http_headers: folded line without previous header");

          std::string cont(line_sv);
          detail::ltrim_inplace(cont);
          if (!cont.empty())
          {
            if (!hs.items_[prev_index].value.empty())
              hs.items_[prev_index].value.push_back(' ');
            hs.items_[prev_index].value.append(cont);
          }
          continue;
        }

        const std::size_t colon = line_sv.find(':');
        if (colon == std::string_view::npos)
          throw std::runtime_error("http_headers: invalid header line (missing ':')");

        std::string name(line_sv.substr(0, colon));
        std::string value(line_sv.substr(colon + 1));

        name = detail::trim_copy(std::move(name));
        value = detail::trim_copy(std::move(value));

        if (name.empty())
          throw std::runtime_error("http_headers: invalid header line (empty name)");

        hs.add(std::move(name), std::move(value));

        have_prev = true;
        prev_index = hs.items_.size() - 1;
      }

      return hs;
    }

  private:
    void rebuild_index()
    {
      index_.clear();
      for (std::size_t i = 0; i < items_.size(); ++i)
      {
        index_[detail::lower_ascii(items_[i].name)].push_back(i);
      }
    }

  private:
    std::vector<header> items_{};
    std::unordered_map<std::string, std::vector<std::size_t>, detail::ci_hash, detail::ci_eq> index_{};
  };

} // namespace http_headers

#endif // HTTP_HEADERS_HTTP_HEADERS_HPP
