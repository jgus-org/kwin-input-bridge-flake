#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <string>
#include <vector>

#include "kwin-input-bridge.hpp"

namespace {

bool parse_code(const char* text, std::uint32_t& code) {
  char* end = nullptr;
  unsigned long value = std::strtoul(text, &end, 10);
  if (end == text || *end || value == 0 || value > KEY_MAX)
    return false;
  code = static_cast<std::uint32_t>(value);
  return true;
}

bool parse_unit(const char* text, double& value) {
  char* end = nullptr;
  double parsed = std::strtod(text, &end);
  if (end == text || *end || parsed < 0.0 || parsed > 1.0)
    return false;
  value = parsed;
  return true;
}

}  // namespace

int main(int argc, char** argv) {
  setvbuf(stderr, nullptr, _IOLBF, 0);
  try {
    if (argc == 3 && std::strcmp(argv[1], "--click") == 0) {
      std::uint32_t button = 0;
      if (!parse_code(argv[2], button)) {
        std::fprintf(stderr, "usage: kwin-input-bridge --click CODE\n");
        return 2;
      }
      return kib::click(button);
    }
    if (argc == 4 && std::strcmp(argv[1], "--move") == 0) {
      double x = 0, y = 0;
      if (!parse_unit(argv[2], x) || !parse_unit(argv[3], y)) {
        std::fprintf(stderr, "usage: kwin-input-bridge --move X Y (0..1)\n");
        return 2;
      }
      return kib::move(x, y);
    }
    if (argc == 3 && std::strcmp(argv[1], "--type") == 0)
      return kib::type(argv[2]);
    if (argc == 3 && std::strcmp(argv[1], "--tap") == 0) {
      // Chord spec: evdev key codes or key names joined with '+', e.g. "29+46" or "ctrl+c". A code or name must follow every '+', so the empty spec and trailing '+' are rejected.
      std::vector<std::uint32_t> codes;
      for (const char* p = argv[2];;) {
        const char* end = p;
        while (*end && *end != '+') ++end;
        std::string segment(p, end);
        if (segment.empty()) {
          std::fprintf(stderr, "kwin-input-bridge: bad chord spec: %s\n", argv[2]);
          return 2;
        }
        char* num_end = nullptr;
        unsigned long code = std::strtoul(segment.c_str(), &num_end, 10);
        if (num_end == segment.c_str() || *num_end || code == 0 || code > KEY_MAX) {
          std::optional<std::uint32_t> named = kib::key_name(segment);
          if (!named) {
            std::fprintf(stderr, "kwin-input-bridge: bad chord spec: %s\n", argv[2]);
            return 2;
          }
          codes.push_back(*named);
        } else {
          codes.push_back(static_cast<std::uint32_t>(code));
        }
        if (!*end)
          break;
        p = end + 1;
      }
      return kib::tap(codes);
    }
    std::vector<std::uint32_t> swallow_keys;
    for (int i = 1; i < argc; i += 2) {
      bool ok = std::strcmp(argv[i], "--swallow-key") == 0 && i + 1 < argc;
      char* end = nullptr;
      unsigned long code = ok ? std::strtoul(argv[i + 1], &end, 10) : 0;
      if (!ok || end == argv[i + 1] || *end || code == 0 || code > KEY_MAX) {
        std::fprintf(
            stderr,
            "usage: kwin-input-bridge [--tap CODE[+CODE...]] [--click CODE] [--move X Y] [--type TEXT] [--swallow-key "
            "CODE]...\n");
        return 2;
      }
      swallow_keys.push_back(static_cast<std::uint32_t>(code));
    }
    kib::run(swallow_keys);
  } catch (const std::exception& e) {
    std::fprintf(stderr, "kwin-input-bridge: %s\n", e.what());
    return 1;
  }
  return 0;
}
