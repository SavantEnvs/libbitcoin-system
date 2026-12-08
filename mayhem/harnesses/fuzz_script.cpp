// chain::script / chain::witness wire deserializers + text, patterns, sigops.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) return -1;
    const bool prefix = (data[0] & 1) != 0;
    const data_chunk body(data + 1, data + size);

    const chain::script script(body, prefix);
    if (script.is_valid())
    {
        (void)script.to_string(chain::flags::all_rules);
        (void)script.to_data(prefix);
        (void)script.serialized_size(prefix);
        (void)script.output_pattern();
        (void)script.input_pattern();
        (void)script.signature_operations(true);
        (void)script.is_unspendable();
        (void)script.is_oversized();
        (void)script.is_prefail();
        (void)script.hash();
    }

    const chain::witness witness(body, prefix);
    if (witness.is_valid())
    {
        (void)witness.to_string();
        (void)witness.to_data(prefix);
        (void)witness.serialized_size(prefix);
    }
    return 0;
}
