// chain::script / chain::witness mnemonic (text) parsers with round trip.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string text(reinterpret_cast<const char*>(data), size);
    const chain::script script{ std::string_view{ text } };
    if (script.is_valid())
    {
        const auto mnemonic = script.to_string(chain::flags::all_rules);
        (void)script.to_data(false);
        const chain::script again{ std::string_view{ mnemonic } };
        (void)again.to_data(false);
    }

    const chain::witness witness{ std::string_view{ text } };
    if (witness.is_valid())
    {
        const auto mnemonic = witness.to_string();
        const chain::witness again{ std::string_view{ mnemonic } };
        (void)again.to_data(true);
    }
    return 0;
}
