// Mnemonic sentence decoders: BIP39, Electrum, Electrum v1, SLIP-39.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string text(reinterpret_cast<const char*>(data), size);

    const wallet::mnemonic bip39(text);
    if (bip39) { (void)bip39.entropy(); (void)bip39.sentence(); }

    const wallet::electrum electrum(text);
    if (electrum) { (void)electrum.entropy(); (void)electrum.sentence(); }

    const wallet::electrum_v1 v1(text);
    if (v1) { (void)v1.entropy(); (void)v1.sentence(); (void)v1.to_seed(); }

    // One share per line for SLIP-39 recovery.
    wallet::slip39::list shares{};
    size_t start = 0;
    while (start <= text.size() && shares.size() < 16)
    {
        auto end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        const wallet::slip39 share(text.substr(start, end - start));
        if (share) { (void)share.sentence(); shares.push_back(share); }
        start = end + 1;
    }
    if (!shares.empty())
        (void)wallet::slip39::to_secret(shares);
    return 0;
}
