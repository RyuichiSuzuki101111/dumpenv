#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <iostream>
#include <string>
#include <vector>

// UTF-16 (wstring) → UTF-8 (std::string)
std::string wstring_to_utf8(const std::wstring& ws) {
  if (ws.empty()) return std::string();
  int len =
      WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), static_cast<int>(ws.size()),
                          nullptr, 0, nullptr, nullptr);
  std::string result(len, '\0');
  WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), static_cast<int>(ws.size()),
                      result.data(), len, nullptr, nullptr);
  return result;
}

// JSON 文字列用エスケープ
std::string json_escape(const std::string& s) {
  std::string out;
  out.reserve(s.size() + 8);
  for (unsigned char c : s) {
    switch (c) {
      case '\"':
        out += "\\\"";
        break;
      case '\\':
        out += "\\\\";
        break;
      case '\b':
        out += "\\b";
        break;
      case '\f':
        out += "\\f";
        break;
      case '\n':
        out += "\\n";
        break;
      case '\r':
        out += "\\r";
        break;
      case '\t':
        out += "\\t";
        break;
      default:
        if (c < 0x20) {
          // 制御文字は \u00XX に逃がす
          char buf[7];
          std::snprintf(buf, sizeof(buf), "\\u%04X", c);
          out += buf;
        } else {
          out += static_cast<char>(c);
        }
        break;
    }
  }
  return out;
}

int main() {
  LPWCH env_block = GetEnvironmentStringsW();
  if (!env_block) {
    std::cerr << "Failed to get environment strings.\n";
    return 1;
  }

  std::vector<std::pair<std::wstring, std::wstring>> vars;
  // 環境ブロック: "KEY=VALUE\0KEY2=VALUE2\0...\0\0"
  for (LPWCH p = env_block; *p != L'\0';) {
    std::wstring entry = p;
    // 次の文字列へ
    p += entry.size() + 1;

    if (entry.empty()) continue;

    // '=' で分割（先頭に '=' が付いている特殊なものはスキップ）
    size_t pos = entry.find(L'=');
    if (pos == std::wstring::npos || pos == 0) {
      continue;
    }
    std::wstring key = entry.substr(0, pos);
    std::wstring value = entry.substr(pos + 1);

    vars.emplace_back(std::move(key), std::move(value));
  }

  FreeEnvironmentStringsW(env_block);

  // JSON として出力
  std::cout << "{\n";

  for (size_t i = 0; i < vars.size(); ++i) {
    const auto& kv = vars[i];
    std::string k = json_escape(wstring_to_utf8(kv.first));
    std::string v = json_escape(wstring_to_utf8(kv.second));

    std::cout << "  \"" << k << "\": \"" << v << "\"";
    if (i + 1 < vars.size()) std::cout << ",";
    std::cout << "\n";
  }

  std::cout << "}\n";
  return 0;
}