#pragma once
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <string_view>

namespace powerwatch {
// Adds formatted text to a fixed buffer and remembers when it is full.
class TextWriter {
public:
    TextWriter(char* data, std::size_t capacity) : data_(data), capacity_(capacity) {}

    __attribute__((format(printf, 2, 3))) void add(const char* format, ...) {
        std::va_list args;
        va_start(args, format);
        const int n = std::vsnprintf(data_ + size_, capacity_ - size_, format, args);
        va_end(args);
        full_ = full_ || n < 0 || static_cast<std::size_t>(n) >= capacity_ - size_;
        if (!full_) size_ += static_cast<std::size_t>(n);
    }

    // A cut text could hide an outage, so a full buffer gives no text.
    std::string_view view() const { return full_ ? std::string_view{} : std::string_view{data_, size_}; }

private:
    char* data_;
    std::size_t capacity_;
    std::size_t size_ = 0;
    bool full_ = false;
};
}  // namespace powerwatch
