#pragma once
/* Bounded JSON reader/writer for the debug socket wire protocol and host
   tests. The parser is strict (no trailing garbage, no raw control bytes in
   strings), uses a fixed node arena and never allocates. The writer never
   writes past capacity and reports overflow through ok(). */
#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace psu_debug
{
namespace json
{
enum class Type : unsigned char
{
    Null,
    Bool,
    Int,
    Float,
    String,
    Array,
    Object
};

struct Node
{
    Type type = Type::Null;
    bool boolean = false;
    int64_t integer = 0;
    double real = 0.0;
    int first = -1; /* first child node index, or -1 */
    int next = -1;  /* next sibling node index, or -1 */
    int count = 0;  /* number of direct children */
    uint16_t length = 0;
    uint16_t key_length = 0;
    char string[192] = {};
    char key[192] = {};
};

class Doc
{
  public:
    static constexpr int kMaxDepth = 8;     /* maximum nested containers */
    static constexpr int kMaxNodes = 128;   /* nodes incl. root and members */
    static constexpr size_t kMaxString = 190; /* decoded string bytes */

    bool parse(const char* text, size_t length)
    {
        node_count_ = 0;
        root_ = -1;
        if (!text || length == 0)
            return false;
        cursor_ = text;
        end_ = text + length;
        const int root = parse_value(0, nullptr, 0);
        if (root < 0)
            return false;
        skip_space();
        if (cursor_ != end_)
            return false;
        root_ = root;
        return true;
    }
    const Node* root() const
    {
        return root_ >= 0 && root_ < node_count_ ? &nodes_[root_] : nullptr;
    }
    const Node* node(int index) const
    {
        return index >= 0 && index < node_count_ ? &nodes_[index] : nullptr;
    }
    const Node* member(const Node* object, const char* key) const
    {
        if (!object || object->type != Type::Object || !key)
            return nullptr;
        const size_t length = std::strlen(key);
        for (int i = object->first; i >= 0; i = nodes_[i].next)
        {
            const Node& child = nodes_[i];
            if (child.key_length == length && std::memcmp(child.key, key, length) == 0)
                return &child;
        }
        return nullptr;
    }
    const Node* child(const Node* container, size_t index) const
    {
        if (!container || (container->type != Type::Array && container->type != Type::Object))
            return nullptr;
        int i = container->first;
        for (size_t n = 0; i >= 0 && n < index; ++n)
            i = nodes_[i].next;
        return i >= 0 ? &nodes_[i] : nullptr;
    }
    size_t count(const Node* container) const
    {
        return container ? static_cast<size_t>(container->count) : 0;
    }

  private:
    int node_count_ = 0;
    const char* cursor_ = nullptr;
    const char* end_ = nullptr;

    int alloc_node()
    {
        if (node_count_ >= kMaxNodes)
            return -1;
        const int index = node_count_++;
        nodes_[index] = Node();
        return index;
    }
    void skip_space()
    {
        while (cursor_ < end_ && (*cursor_ == ' ' || *cursor_ == '\t' || *cursor_ == '\n' || *cursor_ == '\r'))
            ++cursor_;
    }
    static int hex_digit(char c)
    {
        if (c >= '0' && c <= '9')
            return c - '0';
        if (c >= 'a' && c <= 'f')
            return c - 'a' + 10;
        if (c >= 'A' && c <= 'F')
            return c - 'A' + 10;
        return -1;
    }
    bool parse_hex4(unsigned& out)
    {
        unsigned value = 0;
        for (int i = 0; i < 4; ++i)
        {
            if (cursor_ >= end_)
                return false;
            const int digit = hex_digit(*cursor_++);
            if (digit < 0)
                return false;
            value = (value << 4) | static_cast<unsigned>(digit);
        }
        out = value;
        return true;
    }
    bool parse_string(char* out, uint16_t& out_length)
    {
        if (cursor_ >= end_ || *cursor_ != '"')
            return false;
        ++cursor_;
        size_t length = 0;
        auto put = [&](unsigned char c) -> bool
        {
            if (length >= kMaxString)
                return false;
            out[length++] = static_cast<char>(c);
            return true;
        };
        auto put_codepoint = [&](unsigned cp) -> bool
        {
            if (cp < 0x80)
                return put(static_cast<unsigned char>(cp));
            if (cp < 0x800)
                return put(static_cast<unsigned char>(0xC0 | (cp >> 6))) &&
                       put(static_cast<unsigned char>(0x80 | (cp & 0x3F)));
            if (cp < 0x10000)
                return put(static_cast<unsigned char>(0xE0 | (cp >> 12))) &&
                       put(static_cast<unsigned char>(0x80 | ((cp >> 6) & 0x3F))) &&
                       put(static_cast<unsigned char>(0x80 | (cp & 0x3F)));
            return put(static_cast<unsigned char>(0xF0 | (cp >> 18))) &&
                   put(static_cast<unsigned char>(0x80 | ((cp >> 12) & 0x3F))) &&
                   put(static_cast<unsigned char>(0x80 | ((cp >> 6) & 0x3F))) &&
                   put(static_cast<unsigned char>(0x80 | (cp & 0x3F)));
        };
        while (cursor_ < end_)
        {
            const unsigned char c = static_cast<unsigned char>(*cursor_++);
            if (c == '"')
            {
                out[length] = 0;
                out_length = static_cast<uint16_t>(length);
                return true;
            }
            if (c < 0x20)
                return false;
            if (c != '\\')
            {
                if (!put(c))
                    return false;
                continue;
            }
            if (cursor_ >= end_)
                return false;
            const char escape = *cursor_++;
            switch (escape)
            {
            case '"':
                if (!put('"'))
                    return false;
                break;
            case '\\':
                if (!put('\\'))
                    return false;
                break;
            case '/':
                if (!put('/'))
                    return false;
                break;
            case 'b':
                if (!put('\b'))
                    return false;
                break;
            case 'f':
                if (!put('\f'))
                    return false;
                break;
            case 'n':
                if (!put('\n'))
                    return false;
                break;
            case 'r':
                if (!put('\r'))
                    return false;
                break;
            case 't':
                if (!put('\t'))
                    return false;
                break;
            case 'u':
            {
                unsigned cp = 0;
                if (!parse_hex4(cp))
                    return false;
                if (cp >= 0xD800 && cp <= 0xDBFF)
                {
                    const char* save = cursor_;
                    if (cursor_ + 1 < end_ && cursor_[0] == '\\' && cursor_[1] == 'u')
                    {
                        cursor_ += 2;
                        unsigned low = 0;
                        if (!parse_hex4(low))
                            return false;
                        if (low >= 0xDC00 && low <= 0xDFFF)
                            cp = 0x10000u + ((cp - 0xD800u) << 10) + (low - 0xDC00u);
                        else
                            cursor_ = save;
                    }
                }
                if (!put_codepoint(cp))
                    return false;
                break;
            }
            default:
                return false;
            }
        }
        return false;
    }
    bool scan_number(Type& type, int64_t& integer, double& real)
    {
        const char* start = cursor_;
        if (cursor_ < end_ && *cursor_ == '-')
            ++cursor_;
        if (cursor_ >= end_)
            return false;
        if (*cursor_ == '0')
        {
            ++cursor_;
        }
        else if (*cursor_ >= '1' && *cursor_ <= '9')
        {
            ++cursor_;
            while (cursor_ < end_ && *cursor_ >= '0' && *cursor_ <= '9')
                ++cursor_;
        }
        else
        {
            return false;
        }
        bool is_float = false;
        if (cursor_ < end_ && *cursor_ == '.')
        {
            is_float = true;
            ++cursor_;
            if (cursor_ >= end_ || *cursor_ < '0' || *cursor_ > '9')
                return false;
            while (cursor_ < end_ && *cursor_ >= '0' && *cursor_ <= '9')
                ++cursor_;
        }
        if (cursor_ < end_ && (*cursor_ == 'e' || *cursor_ == 'E'))
        {
            is_float = true;
            ++cursor_;
            if (cursor_ < end_ && (*cursor_ == '+' || *cursor_ == '-'))
                ++cursor_;
            if (cursor_ >= end_ || *cursor_ < '0' || *cursor_ > '9')
                return false;
            while (cursor_ < end_ && *cursor_ >= '0' && *cursor_ <= '9')
                ++cursor_;
        }
        const size_t n = static_cast<size_t>(cursor_ - start);
        if (n >= 64)
            return false;
        char token[64];
        std::memcpy(token, start, n);
        token[n] = 0;
        if (!is_float)
        {
            errno = 0;
            char* parsed_end = nullptr;
            const long long value = std::strtoll(token, &parsed_end, 10);
            if (parsed_end == token + n && errno != ERANGE)
            {
                type = Type::Int;
                integer = static_cast<int64_t>(value);
                real = static_cast<double>(value);
                return true;
            }
            /* Integer overflow falls through to a double representation. */
        }
        errno = 0;
        char* parsed_end = nullptr;
        const double value = std::strtod(token, &parsed_end);
        if (parsed_end != token + n || !std::isfinite(value))
            return false;
        type = Type::Float;
        integer = 0;
        real = value;
        return true;
    }
    static bool literal(const char* cursor, const char* end, const char* text, size_t length, const char*& out)
    {
        if (static_cast<size_t>(end - cursor) < length || std::memcmp(cursor, text, length) != 0)
            return false;
        out = cursor + length;
        return true;
    }
    int parse_value(int depth, const char* key, size_t key_length)
    {
        skip_space();
        if (cursor_ >= end_ || key_length > kMaxString)
            return -1;
        const int index = alloc_node();
        if (index < 0)
            return -1;
        Node& node = nodes_[index];
        if (key)
        {
            std::memcpy(node.key, key, key_length);
            node.key[key_length] = 0;
            node.key_length = static_cast<uint16_t>(key_length);
        }
        const char c = *cursor_;
        if (c == '{')
        {
            if (depth >= kMaxDepth)
                return -1;
            ++cursor_;
            node.type = Type::Object;
            skip_space();
            if (cursor_ < end_ && *cursor_ == '}')
            {
                ++cursor_;
                return index;
            }
            for (;;)
            {
                skip_space();
                char key_buffer[192];
                uint16_t key_len = 0;
                if (!parse_string(key_buffer, key_len))
                    return -1;
                skip_space();
                if (cursor_ >= end_ || *cursor_ != ':')
                    return -1;
                ++cursor_;
                const int child = parse_value(depth + 1, key_buffer, key_len);
                if (child < 0)
                    return -1;
                if (node.first < 0)
                {
                    node.first = child;
                }
                else
                {
                    int tail = node.first;
                    while (nodes_[tail].next >= 0)
                        tail = nodes_[tail].next;
                    nodes_[tail].next = child;
                }
                node.count++;
                skip_space();
                if (cursor_ < end_ && *cursor_ == ',')
                {
                    ++cursor_;
                    continue;
                }
                if (cursor_ < end_ && *cursor_ == '}')
                {
                    ++cursor_;
                    return index;
                }
                return -1;
            }
        }
        if (c == '[')
        {
            if (depth >= kMaxDepth)
                return -1;
            ++cursor_;
            node.type = Type::Array;
            skip_space();
            if (cursor_ < end_ && *cursor_ == ']')
            {
                ++cursor_;
                return index;
            }
            for (;;)
            {
                const int child = parse_value(depth + 1, nullptr, 0);
                if (child < 0)
                    return -1;
                if (node.first < 0)
                {
                    node.first = child;
                }
                else
                {
                    int tail = node.first;
                    while (nodes_[tail].next >= 0)
                        tail = nodes_[tail].next;
                    nodes_[tail].next = child;
                }
                node.count++;
                skip_space();
                if (cursor_ < end_ && *cursor_ == ',')
                {
                    ++cursor_;
                    continue;
                }
                if (cursor_ < end_ && *cursor_ == ']')
                {
                    ++cursor_;
                    return index;
                }
                return -1;
            }
        }
        if (c == '"')
        {
            node.type = Type::String;
            if (!parse_string(node.string, node.length))
                return -1;
            return index;
        }
        if (c == 't')
        {
            if (!literal(cursor_ + 1, end_, "rue", 3, cursor_))
                return -1;
            node.type = Type::Bool;
            node.boolean = true;
            return index;
        }
        if (c == 'f')
        {
            if (!literal(cursor_ + 1, end_, "alse", 4, cursor_))
                return -1;
            node.type = Type::Bool;
            node.boolean = false;
            return index;
        }
        if (c == 'n')
        {
            if (!literal(cursor_ + 1, end_, "ull", 3, cursor_))
                return -1;
            node.type = Type::Null;
            return index;
        }
        if (c == '-' || (c >= '0' && c <= '9'))
        {
            Type type = Type::Null;
            int64_t integer = 0;
            double real = 0.0;
            if (!scan_number(type, integer, real))
                return -1;
            node.type = type;
            node.integer = integer;
            node.real = real;
            return index;
        }
        return -1;
    }

    Node nodes_[kMaxNodes];
    int root_ = -1;
};

class Writer
{
  public:
    Writer(char* buffer, size_t capacity) : out_(buffer), capacity_(capacity)
    {
        reset();
    }
    void reset()
    {
        length_ = 0;
        failed_ = false;
        depth_ = 0;
        after_key_ = false;
        if (out_ && capacity_)
            out_[0] = 0;
    }
    bool ok() const
    {
        return !failed_;
    }
    size_t length() const
    {
        return length_;
    }
    size_t finish()
    {
        if (out_ && capacity_)
            out_[length_ < capacity_ ? length_ : capacity_ - 1] = 0;
        return length_;
    }
    void raw(const char* data, size_t n)
    {
        if (failed_ || !n)
            return;
        if (!out_ || capacity_ == 0 || length_ >= capacity_ || n > capacity_ - 1 - length_)
        {
            failed_ = true;
            return;
        }
        std::memcpy(out_ + length_, data, n);
        length_ += n;
    }
    void begin_object()
    {
        begin_container(true);
    }
    void end_object()
    {
        end_container(true);
    }
    void begin_array()
    {
        begin_container(false);
    }
    void end_array()
    {
        end_container(false);
    }
    void key(const char* key)
    {
        if (failed_)
            return;
        if (depth_ <= 0 || !stack_[depth_ - 1].object || after_key_)
        {
            failed_ = true;
            return;
        }
        Frame& frame = stack_[depth_ - 1];
        if (frame.has_items)
            put_char(',');
        frame.has_items = true;
        escaped(key ? key : "", key ? std::strlen(key) : 0);
        put_char(':');
        after_key_ = true;
    }
    void string(const char* s, size_t n)
    {
        if (!before_value())
            return;
        escaped(s ? s : "", s ? n : 0);
    }
    void string(const char* s)
    {
        string(s, s ? std::strlen(s) : 0);
    }
    void integer(int64_t value)
    {
        char buffer[32];
        const int n = std::snprintf(buffer, sizeof(buffer), "%lld", static_cast<long long>(value));
        if (n > 0 && before_value())
            raw(buffer, static_cast<size_t>(n));
    }
    void uinteger(uint64_t value)
    {
        char buffer[32];
        const int n = std::snprintf(buffer, sizeof(buffer), "%llu", static_cast<unsigned long long>(value));
        if (n > 0 && before_value())
            raw(buffer, static_cast<size_t>(n));
    }
    void number(double value)
    {
        if (!std::isfinite(value))
        {
            null_value();
            return;
        }
        char buffer[40];
        const int n = std::snprintf(buffer, sizeof(buffer), "%.17g", value);
        if (n > 0 && before_value())
            raw(buffer, static_cast<size_t>(n));
    }
    void boolean(bool value)
    {
        if (!before_value())
            return;
        raw(value ? "true" : "false", value ? 4 : 5);
    }
    void null_value()
    {
        if (before_value())
            raw("null", 4);
    }

  private:
    struct Frame
    {
        bool object = false;
        bool has_items = false;
    };
    static constexpr int kMaxWriterDepth = 16;

    char* out_ = nullptr;
    size_t capacity_ = 0;
    size_t length_ = 0;
    bool failed_ = false;
    bool after_key_ = false;
    Frame stack_[kMaxWriterDepth] = {};
    int depth_ = 0;

    void put_char(char c)
    {
        if (failed_)
            return;
        if (!out_ || capacity_ == 0 || length_ >= capacity_ - 1)
        {
            failed_ = true;
            return;
        }
        out_[length_++] = c;
    }
    bool before_value()
    {
        if (failed_)
            return false;
        if (after_key_)
        {
            after_key_ = false;
            return true;
        }
        if (depth_ > 0)
        {
            Frame& frame = stack_[depth_ - 1];
            if (frame.has_items)
                put_char(',');
            frame.has_items = true;
        }
        return !failed_;
    }
    void begin_container(bool object)
    {
        if (!before_value())
            return;
        if (depth_ >= kMaxWriterDepth)
        {
            failed_ = true;
            return;
        }
        put_char(object ? '{' : '[');
        if (failed_)
            return;
        Frame& frame = stack_[depth_++];
        frame.object = object;
        frame.has_items = false;
    }
    void end_container(bool object)
    {
        if (failed_)
            return;
        if (depth_ <= 0 || stack_[depth_ - 1].object != object || after_key_)
        {
            failed_ = true;
            return;
        }
        --depth_;
        put_char(object ? '}' : ']');
    }
    void escaped(const char* s, size_t n)
    {
        put_char('"');
        for (size_t i = 0; i < n && !failed_; ++i)
        {
            const unsigned char c = static_cast<unsigned char>(s[i]);
            switch (c)
            {
            case '"':
                raw("\\\"", 2);
                break;
            case '\\':
                raw("\\\\", 2);
                break;
            case '\b':
                raw("\\b", 2);
                break;
            case '\f':
                raw("\\f", 2);
                break;
            case '\n':
                raw("\\n", 2);
                break;
            case '\r':
                raw("\\r", 2);
                break;
            case '\t':
                raw("\\t", 2);
                break;
            default:
                if (c < 0x20)
                {
                    char buffer[7];
                    std::snprintf(buffer, sizeof(buffer), "\\u%04x", static_cast<unsigned>(c));
                    raw(buffer, 6);
                }
                else
                {
                    put_char(static_cast<char>(c));
                }
                break;
            }
        }
        put_char('"');
    }
};
} // namespace json
} // namespace psu_debug
