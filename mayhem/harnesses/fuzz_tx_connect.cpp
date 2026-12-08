// chain::transaction::connect: script interpreter over fuzzed tx + prevouts.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    // Layout: [u32 LE flags][u32 LE tx length][tx bytes (witness)][outputs...]
    // where each prevout is a serialized chain::output, read in order.
    if (size < 8) return -1;
    const uint32_t flags = data[0] | (data[1] << 8) | (data[2] << 16) |
        (uint32_t(data[3]) << 24);
    uint32_t length = data[4] | (data[5] << 8) | (data[6] << 16) |
        (uint32_t(data[7]) << 24);
    const size_t rest = size - 8;
    if (length > rest) length = static_cast<uint32_t>(rest);
    const data_chunk tx_bytes(data + 8, data + 8 + length);
    const chain::transaction tx(tx_bytes, true);
    if (!tx.is_valid() || tx.is_coinbase()) return 0;

    const data_chunk outs(data + 8 + length, data + size);
    read::bytes::copy source(outs);
    for (const auto& input: *tx.inputs_ptr())
    {
        chain::output prevout(source);
        if (!source) return 0;
        input->prevout = to_shared(std::move(prevout));
    }

    chain::context ctx{};
    ctx.flags = flags;
    (void)tx.connect(ctx);
    return 0;
}
