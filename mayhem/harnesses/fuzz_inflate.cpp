// raw deflate / gzip / zlib decoders, re-deflate + inflate on success.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) return -1;
    const data_chunk in(data + 1, data + size);
    constexpr size_t limit = 1u << 20;
    data_chunk out{};
    data_chunk back{};
    switch (data[0] % 3)
    {
        case 0:
            if (inflate(out, in, limit) &&
                (!inflate(back, deflate(out), limit) || back != out))
                __builtin_trap();
            break;
        case 1:
            if (gzip_inflate(out, in, limit) &&
                (!gzip_inflate(back, gzip_deflate(out), limit) || back != out))
                __builtin_trap();
            break;
        default:
            if (zlib_inflate(out, in, limit) &&
                (!zlib_inflate(back, zlib_deflate(out), limit) || back != out))
                __builtin_trap();
            break;
    }
    return 0;
}
