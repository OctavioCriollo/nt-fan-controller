#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// ESP32 flash is memory-mapped: the source may point directly at PROGMEM.
// Token names include both '%' delimiters. Values are already HTML-escaped
// where appropriate. All source/token storage must outlive this cursor.
struct PortalToken {
    const char* name;
    const char* value;
    size_t valueLength;
};

class PortalChunkStream {
    const char* source_;
    size_t length_;
    const PortalToken* tokens_;
    size_t count_;
    size_t sourcePos_ = 0, outputPos_ = 0;
    const char* segment_ = nullptr;
    size_t remaining_ = 0;

    // Select a literal run or one exact, known replacement. Unknown '%' is
    // emitted verbatim; replacement text is never parsed recursively.
    bool next() {
        while (!remaining_ && sourcePos_ < length_) {
            const char* p = source_ + sourcePos_;
            const size_t left = length_ - sourcePos_;
            if (*p != '%') {
                const char* end = static_cast<const char*>(memchr(p, '%', left));
                segment_ = p;
                remaining_ = end ? static_cast<size_t>(end - p) : left;
                sourcePos_ += remaining_;
                return true;
            }
            bool matched = false;
            for (size_t i = 0; i < count_; ++i) {
                const PortalToken& t = tokens_[i];
                if (!t.name) continue;
                const size_t n = strlen(t.name);
                if (n && n <= left && memcmp(p, t.name, n) == 0) {
                    sourcePos_ += n;
                    segment_ = t.value;
                    remaining_ = t.valueLength;
                    matched = true;
                    break;
                }
            }
            if (!matched) {
                segment_ = p;
                remaining_ = 1;
                ++sourcePos_;
            }
        }
        return remaining_ != 0;
    }

    size_t consume(uint8_t* buffer, size_t maxLen) {
        size_t written = 0;
        while (written < maxLen && next()) {
            const size_t available = maxLen - written;
            const size_t n = remaining_ < available ? remaining_ : available;
            if (buffer) memcpy(buffer + written, segment_, n);
            segment_ += n;
            remaining_ -= n;
            written += n;
            outputPos_ += n;
        }
        return written;
    }

public:
    PortalChunkStream(const char* source, size_t length,
                      const PortalToken* tokens, size_t count)
        : source_(source), length_(length), tokens_(tokens), count_(count) {}

    // index is the offset in the *rendered* stream, not the template.
    // Usually sequential; also support a repeated/rewound callback by
    // rebuilding the cursor without allocating or copying the skipped bytes.
    size_t read(uint8_t* buffer, size_t maxLen, size_t index) {
        if (index < outputPos_) {
            sourcePos_ = outputPos_ = remaining_ = 0;
            segment_ = nullptr;
        }
        if (index > outputPos_) {
            const size_t skip = index - outputPos_;
            if (consume(nullptr, skip) != skip) return 0;
        }
        return consume(buffer, maxLen);
    }
};
