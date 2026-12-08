// Address and key string decoders: base58check, bech32/bech32m, BIP32, WIF,
// BIP38 encrypted keys, minikeys, hd paths.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string text(reinterpret_cast<const char*>(data), size);

    const wallet::payment_address payment(text);
    if (payment) { (void)payment.encoded(); (void)payment.output_script(); }

    const wallet::witness_address witness(text);
    if (witness) { (void)witness.encoded(); (void)witness.script(); }
    const wallet::witness_address strict(text, true);
    if (strict) (void)strict.encoded();

    const wallet::hd_private hd_private(text);
    if (hd_private) { (void)hd_private.encoded(); (void)hd_private.to_public(); }
    const wallet::hd_public hd_public(text);
    if (hd_public) (void)hd_public.encoded();

    const wallet::ec_private ec_private(text);
    if (ec_private) { (void)ec_private.encoded(); (void)ec_private.to_public(); }

    const wallet::ek_private ek_private(text);
    if (ek_private) (void)ek_private.encoded();
    const wallet::ek_public ek_public(text);
    if (ek_public) (void)ek_public.encoded();
    const wallet::ek_token ek_token(text);
    if (ek_token) (void)ek_token.encoded();

    ec_secret secret{};
    (void)wallet::minikey_to_secret(secret, text);

    wallet::hd_path path{};
    (void)wallet::decode_path(path, text);
    return 0;
}
