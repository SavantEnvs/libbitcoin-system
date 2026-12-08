// wallet::bitcoin_uri (BIP21) parser: uri reader, percent decoding, amounts.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string text(reinterpret_cast<const char*>(data), size);
    const wallet::bitcoin_uri uri(text);
    if (!uri) return 0;
    (void)uri.amount();
    (void)uri.address();
    (void)uri.label();
    (void)uri.message();
    (void)uri.r();
    (void)uri.parameter("x");
    const auto encoded = uri.encoded();
    const wallet::bitcoin_uri again(encoded);
    (void)again.encoded();
    return 0;
}
