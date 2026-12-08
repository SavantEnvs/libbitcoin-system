// x509 private key decoders: PEM text, SEC1, PKCS#8, encrypted PKCS#8 (PBES2).
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) return -1;
    const const_byte_span der{ data + 1, size - 1 };
    const std::string text(reinterpret_cast<const char*>(data + 1), size - 1);
    static const std::string password{ "password" };
    ec_secret key{};
    x509::secret384 key384{};
    switch (data[0] % 4)
    {
        case 0:
            if (x509::decode_private_key(key, text, password))
                (void)x509::encode_private_key(key);
            if (x509::decode_private_key(key384, text, password))
                (void)x509::encode_private_key(key384);
            break;
        case 1:
            if (x509::decode_sec1(key, der))
                (void)x509::encode_sec1(key);
            (void)x509::decode_sec1(key384, der);
            break;
        case 2:
            if (x509::decode_pkcs8(key, der))
                (void)x509::encode_pkcs8(key);
            (void)x509::decode_pkcs8(key384, der);
            break;
        default:
            (void)x509::decode_encrypted_pkcs8(key, der, password);
            (void)x509::decode_encrypted_pkcs8(key384, der, password);
            break;
    }
    return 0;
}
