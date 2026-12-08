// wallet::psbt::transaction binary and base64 parsers with re-encode.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const data_chunk bytes(data, data + size);
    const wallet::psbt::transaction binary(bytes);
    if (binary)
    {
        const auto encoded = binary.encoded();
        const wallet::psbt::transaction again(encoded);
        (void)static_cast<bool>(again);
    }

    const std::string text(reinterpret_cast<const char*>(data), size);
    const wallet::psbt::transaction textual(text);
    if (textual)
        (void)textual.encoded();
    return 0;
}
