#ifndef ENGINE_MAKE_INTERNAL_H
#define ENGINE_MAKE_INTERNAL_H

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "script_host.h"

namespace engine::make::detail {

using engine::script::Value;

inline std::string ToBytes(const std::vector<uint8_t>& b) { return std::string(reinterpret_cast<const char*>(b.data()), b.size()); }
inline std::vector<uint8_t> FromBytes(const std::string& s) { return std::vector<uint8_t>(s.begin(), s.end()); }

inline bool Text(const std::vector<Value>& a, size_t i, const char* fn, const char* what, std::string& error, const std::string*& out) {
  if (i >= a.size() || a[i].kind != Value::Kind::String) {
    error = std::string(fn) + ": " + what + " must be text";
    return false;
  }
  out = &a[i].text;
  return true;
}
inline bool Number(const std::vector<Value>& a, size_t i, const char* fn, const char* what, std::string& error, int64_t& out) {
  if (i >= a.size() || a[i].kind != Value::Kind::Int) {
    error = std::string(fn) + ": " + what + " must be a number";
    return false;
  }
  out = a[i].integer;
  return true;
}
inline const Value* Field(const Value& table, const char* name) {
  if (table.kind != Value::Kind::Table) return nullptr;
  for (size_t i = 0; i < table.fieldNames.size(); i++) {
    if (table.fieldNames[i] == name) return &table.fieldValues[i];
  }
  return nullptr;
}

struct ToolHost {
  std::function<bool(uint64_t units, std::string& error)> charge;
  std::function<bool(const Value& request, Value& result, std::string& error)> render;
};

void RegisterModelTools(engine::script::Host& host, ToolHost& tools);

}

#endif
