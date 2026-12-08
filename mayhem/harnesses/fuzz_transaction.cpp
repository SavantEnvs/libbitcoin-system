// chain::transaction wire deserializer + check/sigops/hashes/round trip.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) return -1;
    const bool witness = (data[0] & 1) != 0;
    const data_chunk body(data + 1, data + size);
    const chain::transaction tx(body, witness);
    if (!tx.is_valid()) return 0;
    (void)tx.check();
    (void)tx.check_guard();
    (void)tx.hash(false);
    (void)tx.hash(true);
    (void)tx.is_coinbase();
    (void)tx.signature_operations(true, true);
    (void)tx.signature_operations(false, false);
    (void)tx.serialized_size(witness);
    const auto out = tx.to_data(witness);
    const chain::transaction again(out, witness);
    if (again.is_valid()) (void)again.check();
    return 0;
}
