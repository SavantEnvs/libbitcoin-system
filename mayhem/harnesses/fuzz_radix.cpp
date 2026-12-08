// Radix codecs: base10 (BIP21 amounts), base16/32/32b/58/64/85, base2048.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 2) return -1;
    const uint8_t decimal_places = data[0];
    const bool strict = (data[1] & 1) != 0;
    const std::string text(reinterpret_cast<const char*>(data + 2), size - 2);

    uint64_t amount{};
    if (decode_base10(amount, text, decimal_places, strict))
        (void)encode_base10(amount, decimal_places);
    if (size >= 10)
    {
        uint64_t raw{};
        for (size_t i = 0; i < 8; ++i) raw |= uint64_t(data[2 + i]) << (8 * i);
        const auto encoded = encode_base10(raw, decimal_places);
        uint64_t back{};
        if (!decode_base10(back, encoded, decimal_places, true) || back != raw)
            __builtin_trap();
    }

    data_chunk out{};
    if (decode_base16(out, text)) (void)encode_base16(out);
    if (decode_base32(out, text)) (void)encode_base32(out);
    if (decode_base32b(out, text)) (void)encode_base32b(out);
    if (decode_base58(out, text)) (void)encode_base58(out);
    if (decode_base64(out, text)) (void)encode_base64(out);
    if (decode_base85(out, text)) { std::string s{}; (void)encode_base85(s, out); }
    data_chunk packed{};
    if (encode_base2048(packed, text)) (void)decode_base2048(packed);
    return 0;
}
