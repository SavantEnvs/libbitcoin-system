// json::parse (in-tree RFC 8259 parser) + serialize round trip.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string_view text(reinterpret_cast<const char*>(data), size);
    // json::parse and json::serialize are declared THROWS (json::exception).
    try
    {
        code ec{};
        const auto value = json::parse(text, ec);
        if (ec) return 0;
        const auto out = json::serialize(value);
        code ec2{};
        (void)json::parse(out, ec2);
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
