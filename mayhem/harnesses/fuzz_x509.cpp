// x509 DER / PEM certificate parsers, chain verification, signature check.
#include <bitcoin/system.hpp>
using namespace bc::system;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) return -1;
    x509::certificates chain{};
    if ((data[0] & 1) == 0)
    {
        x509::certificate cert{};
        if (!x509::parse(cert, const_byte_span{ data + 1, size - 1 }))
            return 0;
        chain.push_back(cert);
    }
    else
    {
        const std::string text(reinterpret_cast<const char*>(data + 1),
            size - 1);
        if (!x509::parse(chain, text) || chain.empty())
            return 0;
    }

    for (const auto& cert: chain)
        (void)x509::is_signed_by(cert, cert);
    if (chain.size() > 1)
        (void)x509::is_signed_by(chain.front(), chain.back());
    (void)x509::verify(chain, chain, 1700000000u, x509::purpose::server);
    (void)x509::verify(chain, chain, 1700000000u, x509::purpose::client);
    return 0;
}
