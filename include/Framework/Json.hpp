#pragma once

#include <map>
#include <string>
#include <string_view>
#include <variant>
#include <vector>
#include <type_traits>
#include <utility>

// 素材清单和关卡共用的 JSON 读取器。写入由素材生成工具负责。
class Json {
public:
    using Array = std::vector<Json>;
    using Object = std::map<std::string, Json, std::less<>>;
    using Value = std::variant<std::nullptr_t, bool, double, std::string, Array, Object>;
    template<class T, std::enable_if_t<!std::is_same_v<std::decay_t<T>, Json>, int> = 0>
    explicit Json(T &&value) : m_value(std::in_place_type<std::decay_t<T>>, std::forward<T>(value)) {}
    static Json Load(const std::string &path);
    const Json &At(std::string_view key) const;
    const Json *Find(std::string_view key) const;
    const Array &AsArray() const { return std::get<Array>(m_value); }
    const Object &AsObject() const { return std::get<Object>(m_value); }
    const std::string &AsString() const { return std::get<std::string>(m_value); }
    double AsNumber() const { return std::get<double>(m_value); }
    int AsInt() const;
    bool AsBool() const { return std::get<bool>(m_value); }
    int Int(std::string_view key, int fallback) const;
    bool Bool(std::string_view key, bool fallback) const;
    std::string_view String(std::string_view key, std::string_view fallback) const;
private:
    Value m_value;
};
