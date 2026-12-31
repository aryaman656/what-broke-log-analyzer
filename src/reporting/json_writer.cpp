#include "reporting/json_writer.h"

#include <charconv>
#include <cmath>
#include <cstdio>

namespace wb {

void JsonWriter::separate() {
    if (afterKey_) {
        afterKey_ = false;
        return;
    }
    if (hasItems_.empty()) return;
    if (hasItems_.back()) out_ += ',';
    hasItems_.back() = true;
}

void JsonWriter::writeString(std::string_view text) {
    out_ += '"';
    for (const char c : text) {
        if (c == '"' || c == '\\') {
            out_ += '\\';
            out_ += c;
        } else if (static_cast<unsigned char>(c) < 0x20) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\u%04x", static_cast<unsigned>(c));
            out_ += buf;
        } else {
            out_ += c;
        }
    }
    out_ += '"';
}

void JsonWriter::beginObject() { separate(); out_ += '{'; hasItems_.push_back(false); }
void JsonWriter::endObject() { out_ += '}'; hasItems_.pop_back(); }
void JsonWriter::beginArray() { separate(); out_ += '['; hasItems_.push_back(false); }
void JsonWriter::endArray() { out_ += ']'; hasItems_.pop_back(); }

void JsonWriter::key(std::string_view name) {
    separate();
    writeString(name);
    out_ += ':';
    afterKey_ = true;
}

void JsonWriter::value(std::string_view text) { separate(); writeString(text); }
void JsonWriter::value(std::int64_t number) { separate(); out_ += std::to_string(number); }
void JsonWriter::value(bool flag) { separate(); out_ += flag ? "true" : "false"; }

void JsonWriter::value(double number) {
    separate();
    if (!std::isfinite(number)) number = 0.0;
    char buf[32];
    const auto result = std::to_chars(buf, buf + sizeof buf, number);
    out_.append(buf, result.ptr);
}

}  // namespace wb
