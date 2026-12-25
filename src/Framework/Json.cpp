#include "Framework/Json.hpp"
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <limits>
#include <stdexcept>

namespace {
class Parser {
public:
    explicit Parser(std::string_view text) : m_text(text) {}
    Json Parse() {
        auto value = ParseValue();
        Space();
        if (m_pos != m_text.size()) Fail();
        return value;
    }
private:
    std::string_view m_text;
    std::size_t m_pos = 0;
    [[noreturn]] void Fail() const { throw std::runtime_error("JSON 格式错误，字节 " + std::to_string(m_pos)); }
    void Space() {
        m_pos = m_text.find_first_not_of(" \t\n\r", m_pos);
        if (m_pos == std::string_view::npos) m_pos = m_text.size();
    }
    bool Take(char token) {
        Space();
        if (m_pos == m_text.size() || m_text[m_pos] != token) return false;
        ++m_pos;
        return true;
    }
    void Need(char token) { if (!Take(token)) Fail(); }
    Json ParseValue() {
        Space();
        if (m_pos == m_text.size()) Fail();
        switch (m_text[m_pos]) {
        case '{': {
            ++m_pos;
            Json::Object object;
            if (!Take('}')) {
                do {
                    auto key = ParseString();
                    Need(':');
                    if (!object.emplace(std::move(key), ParseValue()).second) Fail();
                } while (Take(','));
                Need('}');
            }
            return Json(std::move(object));
        }
        case '[': {
            ++m_pos;
            Json::Array array;
            if (!Take(']')) {
                do { array.push_back(ParseValue()); } while (Take(','));
                Need(']');
            }
            return Json(std::move(array));
        }
        case '"': return Json(ParseString());
        case 't': return Literal("true", Json(true));
        case 'f': return Literal("false", Json(false));
        case 'n': return Literal("null", Json(nullptr));
        default: {
            char *end = nullptr;
            const auto *start = m_text.data() + m_pos;
            const double number = std::strtod(start, &end);
            if (end == start || !std::isfinite(number)) Fail();
            m_pos += static_cast<std::size_t>(end - start);
            return Json(number);
        }
        }
    }
    Json Literal(std::string_view token, Json value) {
        if (m_text.substr(m_pos, token.size()) != token) Fail();
        m_pos += token.size();
        return value;
    }
    unsigned Hex4() {
        const auto chunk = m_text.substr(m_pos, 4);
        unsigned ch = 0;
        const auto result = std::from_chars(chunk.data(), chunk.data() + chunk.size(), ch, 16);
        if (chunk.size() != 4 || result.ec != std::errc{} || result.ptr != chunk.data() + 4) Fail();
        m_pos += 4;
        return ch;
    }
    void AppendUnicode(std::string &text) {
        unsigned ch = Hex4();
        if (ch >= 0xd800 && ch <= 0xdbff) {
            if (m_text.substr(m_pos, 2) != "\\u") Fail();
            m_pos += 2;
            const unsigned low = Hex4();
            if (low < 0xdc00 || low > 0xdfff) Fail();
            ch = 0x10000 + ((ch - 0xd800) << 10) + low - 0xdc00;
        } else if (ch >= 0xdc00 && ch <= 0xdfff) {
            Fail();
        }
        if (ch >= 0x10000) text += static_cast<char>(0xf0 | (ch >> 18));
        else if (ch >= 0x800) text += static_cast<char>(0xe0 | (ch >> 12));
        else if (ch >= 0x80) text += static_cast<char>(0xc0 | (ch >> 6));
        else { text += static_cast<char>(ch); return; }
        if (ch >= 0x10000) text += static_cast<char>(0x80 | ((ch >> 12) & 0x3f));
        if (ch >= 0x800) text += static_cast<char>(0x80 | ((ch >> 6) & 0x3f));
        text += static_cast<char>(0x80 | (ch & 0x3f));
    }
    std::string ParseString() {
        Need('"');
        std::string output;
        while (m_pos != m_text.size()) {
            const unsigned char ch = m_text[m_pos++];
            if (ch == '"') return output;
            if (ch < 32) Fail();
            if (ch != '\\') { output += static_cast<char>(ch); continue; }
            if (m_pos == m_text.size()) Fail();
            switch (m_text[m_pos++]) {
            case '"': output += '"'; break;
            case '\\': output += '\\'; break;
            case '/': output += '/'; break;
            case 'b': output += '\b'; break;
            case 'f': output += '\f'; break;
            case 'n': output += '\n'; break;
            case 'r': output += '\r'; break;
            case 't': output += '\t'; break;
            case 'u': AppendUnicode(output); break;
            default: Fail();
            }
        }
        Fail();
    }
};
} // namespace

Json Json::Load(const std::string &path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("无法读取 " + path);
    try {
        const std::string contents{std::istreambuf_iterator<char>(input), {}};
        return Parser(contents).Parse();
    } catch (const std::runtime_error &error) {
        throw std::runtime_error(path + "：" + error.what());
    }
}

const Json *Json::Find(std::string_view key) const {
    const auto &object = AsObject();
    const auto it = object.find(key);
    return it == object.end() ? nullptr : &it->second;
}
const Json &Json::At(std::string_view key) const {
    if (const auto *value = Find(key)) return *value;
    throw std::runtime_error("缺少 JSON 字段 " + std::string(key));
}
int Json::AsInt() const {
    const double value = AsNumber();
    if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max() ||
        std::trunc(value) != value) throw std::runtime_error("JSON 字段必须是整数");
    return static_cast<int>(value);
}
int Json::Int(std::string_view key, int fallback) const {
    const auto *value = Find(key);
    return value ? value->AsInt() : fallback;
}
bool Json::Bool(std::string_view key, bool fallback) const {
    const auto *value = Find(key);
    return value ? value->AsBool() : fallback;
}
std::string_view Json::String(std::string_view key, std::string_view fallback) const {
    const auto *value = Find(key);
    return value ? std::string_view(value->AsString()) : fallback;
}
