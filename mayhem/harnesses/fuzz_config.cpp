// options::parse_config_file (typed settings) and config/ip text parsers.
#include <sstream>
#include <bitcoin/system.hpp>
using namespace bc::system;
using namespace bc::system::options;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string text(reinterpret_cast<const char*>(data), size);
    const auto line = text.substr(0, text.find('\n'));

    // These parsers are declared THROWS (istream_exception and friends).
    try
    {
        options_description description{};
        description.add_options()
            ("node.name", value<std::string>(), "")
            ("node.port", value<uint16_t>(), "")
            ("node.limit", value<uint64_t>(), "")
            ("node.flag", value<bool>(), "")
            ("node.peer", value<std::vector<config::endpoint>>(), "")
            ("node.self", value<config::authority>(), "")
            ("node.url", value<config::url>(), "")
            ("node.data", value<config::base16>(), "")
            ("node.hash", value<config::hash256>(), "")
            ("node.list", value<string_list>(), "");
        std::istringstream stream{ text };
        variables_map variables{};
        store(parse_config_file(stream, description), variables);
        notify(variables);
    }
    catch (const std::exception&) {}

    try { (void)config::endpoint{ line }.to_string(); } catch (const std::exception&) {}
    try { (void)config::authority{ line }; } catch (const std::exception&) {}
    try { (void)config::url{ line }; } catch (const std::exception&) {}
    try { (void)config::point{ line }; } catch (const std::exception&) {}
    try { (void)config::input{ line }; } catch (const std::exception&) {}
    try { (void)config::output{ line }; } catch (const std::exception&) {}
    try { (void)config::script{ line }; } catch (const std::exception&) {}
    try { (void)config::header{ line }; } catch (const std::exception&) {}

    ip::address address{};
    (void)ip::address::from_string(address, line);
    return 0;
}
