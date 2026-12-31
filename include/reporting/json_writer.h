#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace wb {

// Small JSON builder that handles commas and escaping.
class JsonWriter {
public:
    void beginObject();
    void endObject();
    void beginArray();
    void endArray();
    void key(std::string_view name);
    void value(std::string_view text);
    void value(const char* text) { value(std::string_view(text)); }
    void value(double number);
    void value(std::int64_t number);
    void value(bool flag);
    const std::string& str() const { return out_; }

private:
    void separate();  // adds a comma when needed
    void writeString(std::string_view text);

    std::string out_;
    std::vector<bool> hasItems_;  // one per open object or array
    bool afterKey_ = false;
};

}  // namespace wb
