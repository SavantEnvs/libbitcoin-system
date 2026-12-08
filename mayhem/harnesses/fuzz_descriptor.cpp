// wallet::descriptor output-script descriptor expression parser.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string text(reinterpret_cast<const char*>(data), size);
    (void)wallet::descriptor::to_checksum(text);
    const wallet::descriptor descriptor(text);
    if (descriptor)
    {
        const auto encoded = descriptor.encoded();
        const wallet::descriptor again(encoded);
        (void)static_cast<bool>(again);
    }
    return 0;
}
