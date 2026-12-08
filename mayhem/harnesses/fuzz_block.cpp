// chain::block wire deserializer + check/malleation/merkle/round trip.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) return -1;
    const bool witness = (data[0] & 1) != 0;
    const data_chunk body(data + 1, data + size);
    const chain::block block(body, witness);
    if (!block.is_valid()) return 0;
    (void)block.check();
    (void)block.check_guard();
    (void)block.is_malleated32();
    (void)block.is_malleated64();
    (void)block.is_malleated();
    (void)block.hash();
    (void)block.serialized_size(witness);
    const auto out = block.to_data(witness);
    const chain::block again(out, witness);
    if (again.is_valid()) (void)again.hash();
    return 0;
}
