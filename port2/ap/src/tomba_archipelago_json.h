#ifndef TOMBA_ARCHIPELAGO_JSON_H
#define TOMBA_ARCHIPELAGO_JSON_H

// Just enough JSON for what APCpp hands over as text: slot_data values
// (entrance_pairings is an object of objects of arrays) and the data of
// DeathLink bounces. Parsing only; anything malformed gives a null value.
// Objects keep their members in the order they came, as Python's dicts do.

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace tombaap::json {

struct Value {
    enum class Type { Null, Bool, Number, String, Array, Object };
    Type type = Type::Null;
    bool boolean = false;
    double number = 0.0;
    std::string string;
    std::vector<Value> items;                               // Array
    std::vector<std::pair<std::string, Value>> members;     // Object, in order

    /* Value of an object's member, or null. */
    const Value* find(const std::string& key) const {
        for (const auto& m : members)
            if (m.first == key) return &m.second;
        return nullptr;
    }
    // Python truthiness, for options: false, 0, "", [], {} and null are false.
    bool truthy() const {
        switch (type) {
            case Type::Bool:   return boolean;
            case Type::Number: return number != 0.0;
            case Type::String: return !string.empty();
            case Type::Array:  return !items.empty();
            case Type::Object: return !members.empty();
            default:           return false;
        }
    }
    /* Value as a whole number, or a default. */
    int64_t as_int(int64_t fallback = 0) const {
        if (type == Type::Number)   // (a server's number may be anything: out of range or NaN is no number of ours)
            return number > -9.0e15 && number < 9.0e15 ? (int64_t)number : fallback;
        if (type == Type::Bool) return boolean ? 1 : 0;
        return fallback;
    }
};

namespace detail {
struct Parser {
    const char* p;
    const char* end;
    int depth = 0;

    /* Skips blanks. */
    void skip() {
        while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) ++p;
    }
    /* Reads a fixed word such as "true". */
    bool literal(const char* word) {
        const char* q = p;
        for (; *word; ++word, ++q)
            if (q >= end || *q != *word) return false;
        p = q;
        return true;
    }
    /* Adds a character to a string as UTF-8. */
    static void put_utf8(std::string& out, uint32_t c) {
        if (c < 0x80) out += (char)c;
        else if (c < 0x800) { out += (char)(0xC0 | (c >> 6)); out += (char)(0x80 | (c & 0x3F)); }
        else if (c < 0x10000) {
            out += (char)(0xE0 | (c >> 12)); out += (char)(0x80 | ((c >> 6) & 0x3F));
            out += (char)(0x80 | (c & 0x3F));
        } else {
            out += (char)(0xF0 | (c >> 18)); out += (char)(0x80 | ((c >> 12) & 0x3F));
            out += (char)(0x80 | ((c >> 6) & 0x3F)); out += (char)(0x80 | (c & 0x3F));
        }
    }
    /* Reads four hexadecimal digits. */
    bool hex4(uint32_t& out) {
        if (end - p < 4) return false;
        out = 0;
        for (int i = 0; i < 4; ++i, ++p) {
            char c = *p;
            out <<= 4;
            if (c >= '0' && c <= '9') out |= (uint32_t)(c - '0');
            else if (c >= 'a' && c <= 'f') out |= (uint32_t)(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') out |= (uint32_t)(c - 'A' + 10);
            else return false;
        }
        return true;
    }
    /* Reads a string. */
    bool string(std::string& out) {
        if (p >= end || *p != '"') return false;
        ++p;
        while (p < end && *p != '"') {
            char c = *p++;
            if (c != '\\') { out += c; continue; }
            if (p >= end) return false;
            char e = *p++;
            switch (e) {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u': {
                    uint32_t c1;
                    if (!hex4(c1)) return false;
                    if (c1 >= 0xD800 && c1 < 0xDC00 && end - p >= 6 && p[0] == '\\' && p[1] == 'u') {
                        p += 2;
                        uint32_t c2;
                        if (!hex4(c2)) return false;
                        c1 = 0x10000 + ((c1 - 0xD800) << 10) + (c2 - 0xDC00);
                    }
                    put_utf8(out, c1);
                    break;
                }
                default: return false;
            }
        }
        if (p >= end) return false;
        ++p;
        return true;
    }
    /* Reads any JSON value. */
    bool value(Value& v) {
        if (++depth > 64) return false;
        skip();
        if (p >= end) return false;
        bool ok = true;
        if (*p == '{') {
            v.type = Value::Type::Object;
            ++p; skip();
            if (p < end && *p == '}') { ++p; }
            else for (;;) {
                skip();
                std::string key;
                if (!string(key)) { ok = false; break; }
                skip();
                if (p >= end || *p != ':') { ok = false; break; }
                ++p;
                Value member;
                if (!value(member)) { ok = false; break; }
                v.members.emplace_back(std::move(key), std::move(member));
                skip();
                if (p < end && *p == ',') { ++p; continue; }
                if (p < end && *p == '}') { ++p; break; }
                ok = false; break;
            }
        } else if (*p == '[') {
            v.type = Value::Type::Array;
            ++p; skip();
            if (p < end && *p == ']') { ++p; }
            else for (;;) {
                Value item;
                if (!value(item)) { ok = false; break; }
                v.items.push_back(std::move(item));
                skip();
                if (p < end && *p == ',') { ++p; continue; }
                if (p < end && *p == ']') { ++p; break; }
                ok = false; break;
            }
        } else if (*p == '"') {
            v.type = Value::Type::String;
            ok = string(v.string);
        } else if (literal("true")) {
            v.type = Value::Type::Bool; v.boolean = true;
        } else if (literal("false")) {
            v.type = Value::Type::Bool; v.boolean = false;
        } else if (literal("null")) {
            v.type = Value::Type::Null;
        } else {
            std::string number;
            while (p < end && (std::strchr("+-.eE", *p) || (*p >= '0' && *p <= '9'))) number += *p++;
            if (number.empty()) ok = false;
            else { v.type = Value::Type::Number; v.number = std::strtod(number.c_str(), nullptr); }
        }
        --depth;
        return ok;
    }
};
}

/* Reads a JSON text. */
inline Value parse(const std::string& text) {
    detail::Parser parser{ text.data(), text.data() + text.size() };
    Value v;
    if (!parser.value(v)) return Value{};
    return v;
}

// A JSON string literal, quotes included.
inline std::string quote(const std::string& s) {
    std::string out = "\"";
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    static const char* hex = "0123456789abcdef";
                    out += "\\u00"; out += hex[c >> 4]; out += hex[c & 15];
                } else out += (char)c;
        }
    }
    return out + "\"";
}

}

#endif
