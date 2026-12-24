#include "json_stream.hpp"
#include <algorithm>

namespace powerwatch::schedule {
namespace {
bool is_space(char c) { return c == ' ' || c == '\n' || c == '\r' || c == '\t'; }
bool is_digit(char c) { return c >= '0' && c <= '9'; }

// Moves past one or more digits. False when there is none.
bool skip_digits(std::string_view text, std::size_t& at) {
    const auto begin = at;
    while (at < text.size() && is_digit(text[at])) ++at;
    return at > begin;
}

// JSON number: no leading zeros or plus sign, digits around the point.
bool is_number(std::string_view text) {
    std::size_t at = !text.empty() && text[0] == '-' ? 1 : 0;
    const auto whole = at;
    if (!skip_digits(text, at) || (text[whole] == '0' && at > whole + 1)) return false;
    if (at < text.size() && text[at] == '.' && !skip_digits(text, ++at)) return false;
    if (at < text.size() && (text[at] == 'e' || text[at] == 'E')) {
        ++at;
        if (at < text.size() && (text[at] == '+' || text[at] == '-')) ++at;
        if (!skip_digits(text, at)) return false;
    }
    return at == text.size();
}
}  // namespace

bool JsonStream::feed(const char* data, std::size_t size) {
    for (std::size_t i = 0; i < size && !failed_; ++i) failed_ = !step(data[i]);
    return !failed_;
}

bool JsonStream::step(char c) {
    switch (reading_) {
    case Token::text: return step_text(c);
    case Token::escape: return step_escape(c);
    case Token::unicode: return step_unicode(c);
    case Token::word:
        if (c != ',' && c != '}' && c != ']' && !is_space(c)) {
            append(c);
            return length_ < token_.size();  // no real number is that long
        }
        // The character after a word also has its own meaning.
        return end_word() && step_between(c);
    case Token::none: break;
    }
    return step_between(c);
}

bool JsonStream::step_text(char c) {
    if (c == '"') return end_text();
    if (static_cast<unsigned char>(c) < 0x20) return false;  // must be escaped
    if (c == '\\') reading_ = Token::escape;
    else append(c);
    return true;
}

bool JsonStream::step_escape(char c) {
    constexpr std::string_view written = "\"\\/bfnrt", meant = "\"\\/\b\f\n\r\t";
    reading_ = Token::text;
    if (c == 'u') {
        reading_ = Token::unicode;
        code_ = digits_ = 0;
        return true;
    }
    const auto at = written.find(c);
    if (at == written.npos) return false;
    append(meant[at]);
    return true;
}

bool JsonStream::step_unicode(char c) {
    const char lower = static_cast<char>(c | 0x20);
    if (is_digit(c)) code_ = code_ * 16 + static_cast<unsigned>(c - '0');
    else if (lower >= 'a' && lower <= 'f') code_ = code_ * 16 + static_cast<unsigned>(lower - 'a' + 10);
    else return false;
    if (++digits_ < 4) return true;
    reading_ = Token::text;
    append_code(code_);
    return code_ != 0;  // a zero would end the text too early
}

bool JsonStream::step_between(char c) {
    if (is_space(c)) return true;
    switch (c) {
    case '{': return open(true);
    case '[': return open(false);
    case '}': return close(true);
    case ']': return close(false);
    case ',': return comma();
    case ':':
        if (next_ != Next::colon) return false;
        next_ = Next::value;
        return true;
    default: break;
    }
    if (!wants_value() && !(c == '"' && wants_name())) return false;
    length_ = 0;
    reading_ = c == '"' ? Token::text : Token::word;
    if (reading_ == Token::word) append(c);
    return true;
}

bool JsonStream::open(bool object) {
    if (!wants_value() || depth_ == max_depth) return false;
    object_[depth_] = object;
    names_[depth_].fill(0);
    ++depth_;
    next_ = object ? Next::first_name : Next::first_item;
    return true;
}

// Closes after a value or right after the opening, but not after a comma.
bool JsonStream::close(bool object) {
    const auto empty = object ? Next::first_name : Next::first_item;
    if (next_ != empty && next_ != Next::comma) return false;
    if (object_[depth_ - 1] != object) return false;
    --depth_;
    after_value();
    return true;
}

bool JsonStream::comma() {
    if (next_ != Next::comma) return false;
    next_ = object_[depth_ - 1] ? Next::name : Next::value;
    return true;
}

bool JsonStream::end_text() {
    reading_ = Token::none;
    const std::string_view text(token_.data(), length_);
    if (wants_value()) {
        after_value();
        return on_value(JsonKind::text, text);
    }
    auto& name = names_[depth_ - 1];
    name.fill(0);
    if (text.size() < name.size()) std::copy(text.begin(), text.end(), name.begin());
    next_ = Next::colon;
    return true;
}

bool JsonStream::end_word() {
    reading_ = Token::none;
    after_value();
    const std::string_view word(token_.data(), length_);
    if (word == "true" || word == "false") return on_value(JsonKind::boolean, word);
    if (word == "null") return on_value(JsonKind::null, word);
    return is_number(word) && on_value(JsonKind::number, word);
}

// A longer text is cut: the values needed here are short, and the notice
// names the reason in its first sentence.
void JsonStream::append(char c) {
    if (length_ < token_.size()) token_[length_++] = c;
}

// Writes the character as UTF-8. Half of a pair (used for emoji) becomes "?".
void JsonStream::append_code(std::uint32_t code) {
    if (code < 0x80) return append(static_cast<char>(code));
    if (code >= 0xD800 && code < 0xE000) return append('?');
    if (code < 0x800) {
        append(static_cast<char>(0xC0 | code >> 6));
    } else {
        append(static_cast<char>(0xE0 | code >> 12));
        append(static_cast<char>(0x80 | (code >> 6 & 0x3F)));
    }
    append(static_cast<char>(0x80 | (code & 0x3F)));
}
}  // namespace powerwatch::schedule
