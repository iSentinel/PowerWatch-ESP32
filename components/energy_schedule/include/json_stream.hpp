#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace powerwatch::schedule {
enum class JsonKind { text, number, boolean, null };

// Reads a JSON file piece by piece, for files that do not fit in memory.
// It checks the whole grammar, so a damaged file is never taken as valid.
// A child class gets every single value and decides what it means.
class JsonStream {
public:
    virtual ~JsonStream() = default;

    // Takes the next piece of the file. False: not valid, stop reading.
    bool feed(const char* data, std::size_t size);

protected:
    // One text, number, true, false or null. False rejects the file.
    virtual bool on_value(JsonKind kind, std::string_view value) = 0;

    // How many objects and lists are open around the current value.
    std::size_t depth() const { return depth_; }
    // Name of the value at this level: 0 is the outer object. Empty for an
    // item of a list and for a name that is too long.
    std::string_view name(std::size_t level) const { return names_[level].data(); }
    // The file ended where it should.
    bool complete() const { return !failed_ && next_ == Next::nothing; }

private:
    static constexpr std::size_t max_depth = 8;
    using Name = std::array<char, 24>;
    // What may come next between two tokens.
    enum class Next { value, first_item, name, first_name, colon, comma, nothing };
    // Which token is being read.
    enum class Token { none, text, escape, unicode, word };

    bool step(char c);
    bool step_text(char c);
    bool step_escape(char c);
    bool step_unicode(char c);
    bool step_between(char c);
    bool open(bool object);
    bool close(bool object);
    bool comma();
    bool end_text();
    bool end_word();
    bool wants_value() const { return next_ == Next::value || next_ == Next::first_item; }
    bool wants_name() const { return next_ == Next::name || next_ == Next::first_name; }
    void after_value() { next_ = depth_ ? Next::comma : Next::nothing; }
    void append(char c);
    void append_code(std::uint32_t code);

    std::array<Name, max_depth> names_{};
    std::array<bool, max_depth> object_{};  // {...} or [...] at each level
    std::array<char, 512> token_{};         // text or word being read
    std::size_t length_ = 0;
    std::size_t depth_ = 0;
    std::uint32_t code_ = 0;  // character written as \uXXXX
    unsigned digits_ = 0;
    Token reading_ = Token::none;
    Next next_ = Next::value;
    bool failed_ = false;
};
}  // namespace powerwatch::schedule
