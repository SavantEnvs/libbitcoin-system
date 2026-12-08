// chain::view::block zero-copy block view + prevout population.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    // Layout: [flags u8][u32 LE block length][block bytes][prevout outputs].
    if (size < 5) return -1;
    const bool witness = (data[0] & 1) != 0;
    uint32_t length = data[1] | (data[2] << 8) | (data[3] << 16) |
        (uint32_t(data[4]) << 24);
    const size_t rest = size - 5;
    if (length > rest) length = static_cast<uint32_t>(rest);
    data_chunk block_bytes(data + 5, data + 5 + length);
    const data_chunk tail(data + 5 + length, data + size);
    chain::view::block view(std::move(block_bytes), witness);
    if (!view.is_valid()) return 0;
    (void)view.check_guard();
    (void)view.hash();
    (void)view.to_data(witness);
    chain::context ctx{};
    ctx.flags = chain::flags::all_rules;
    ctx.height = 1000000;
    // populate() takes "wire-encoded prevouts of each spend in block order"
    // (chain/view/block.hpp) and parses them without bounds checks: callers
    // pass outputs from their own validated store. So parse the untrusted
    // tail with the checked chain::output deserializer, one per spend, until
    // the reader fails, and hand populate() their re-serialization.
    data_chunk prevouts{};
    read::bytes::copy reader(tail);
    for (size_t spend = 0; spend < view.spends(); ++spend)
    {
        const chain::output output(reader);
        if (!reader || !output.is_valid()) break;
        const auto bytes = output.to_data();
        prevouts.insert(prevouts.end(), bytes.begin(), bytes.end());
    }
    // check() requires a populated view (BC_ASSERT(is_populated())).
    (void)view.populate(ctx, std::move(prevouts));
    if (view.is_populated())
    {
        (void)view.check();
        (void)view.check(ctx);
    }
    return 0;
}
