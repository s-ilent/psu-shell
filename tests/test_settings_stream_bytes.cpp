#include "../settings/stream_bytes.h"
#include <cassert>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <cstdio>
#include <sstream>
#include <streambuf>

struct BrokenStream : std::streambuf
{
    std::streamsize xsgetn(char*, std::streamsize) override
    {
        throw std::runtime_error("Injected read failure");
    }
};
int main()
{
    using namespace psuset;
    auto reject = [](auto fn)
    {
        bool failed = false;
        try
        {
            fn();
        }
        catch (const std::runtime_error&)
        {
            failed = true;
        }
        HOST_CHECK(failed);
    };
    for (std::size_t n : {0u, 1u, 16383u, 16384u, 16385u, 32768u, 6051328u})
    {
        std::string expected(n, '\0');
        for (std::size_t i = 0; i < n; ++i)
            expected[i] = char(i % 256);
        std::istringstream all(expected);
        HOST_CHECK(read_stream_bytes(all) == expected);
        std::istringstream exact(expected);
        HOST_CHECK(read_exact_bytes(exact, n) == expected);
        std::istringstream short_read(expected);
        reject([&] { read_exact_bytes(short_read, n + 1); });
        std::istringstream long_read(expected + "x");
        reject([&] { read_exact_bytes(long_read, n); });
    }
    BrokenStream broken;
    std::istream a(&broken), b(&broken);
    reject([&] { read_stream_bytes(a); });
    reject([&] { read_exact_bytes(b, 8); });
    std::istringstream failed("x");
    failed.setstate(std::ios::failbit);
    reject([&] { read_stream_bytes(failed); });
    std::puts("Buffered file reads: binary data, 7 sizes, exact length, trailing byte and stream faults PASS");
}
