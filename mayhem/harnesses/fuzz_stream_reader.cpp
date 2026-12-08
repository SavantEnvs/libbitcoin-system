// Byte and bit stream readers driven by an op script over the fuzz input.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    // Layout: [n u8][n op bytes][stream body]. Each op byte selects a public
    // reader call; its argument is the next body-independent op byte.
    if (size < 1) return -1;
    const size_t ops = data[0] < size - 1 ? data[0] : size - 1;
    const uint8_t* op = data + 1;
    const data_chunk body(data + 1 + ops, data + size);

    read::bytes::copy reader(body);
    for (size_t i = 0; i < ops; ++i)
    {
        const size_t arg = (i + 1 < ops) ? op[i + 1] : 0;
        // read_string()/read_size() default to an unbounded limit (max_size_t), and
        // read_string_buffer reserves the decoded length before reading, so an
        // unbounded limit is a trivial allocation-size failure; bound it instead.
        const size_t big = (op[i] & 0x80) ? (arg << 12) : arg;
        switch (op[i] & 0x0f)
        {
            case 0: (void)reader.read_string(big); break;
            case 1: (void)reader.read_size(big); break;
            case 2: (void)reader.read_line(); break;
            case 3: (void)reader.read_bytes(arg); break;
            case 4: reader.skip_bytes(arg); break;
            case 5: reader.rewind_bytes(arg); break;
            case 6: reader.set_limit(arg); break;
            case 7: reader.set_limit(); break;
            case 8: (void)reader.read_variable(); break;
            case 9: (void)reader.read_hash(); break;
            case 10: (void)reader.read_string_buffer(arg); break;
            case 11: (void)reader.read_byte(); break;
            case 12: (void)reader.read_4_bytes_big_endian(); break;
            case 13: (void)reader.read_8_bytes_little_endian(); break;
            case 14: (void)reader.peek_byte(); break;
            default: (void)reader.is_exhausted(); break;
        }
    }

    read::bits::copy bits(body);
    for (size_t i = 0; i < ops; ++i)
    {
        if (op[i] & 1) (void)bits.read_bit();
        else (void)bits.read_bits((op[i] >> 1) % 65); // read_bits takes at most 64
    }
    return 0;
}
