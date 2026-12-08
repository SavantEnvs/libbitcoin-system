// capnp::message reader: segment table, pointers, struct/list/text/data readers.
#include <bitcoin/system.hpp>
using namespace bc::system;

static void walk_list(const capnp::list_reader& list, size_t depth);

static void walk_struct(const capnp::struct_reader& node, size_t depth)
{
    (void)node.data_size();
    for (size_t offset = 0; offset < 4; ++offset)
    {
        (void)node.get<uint64_t>(offset);
        (void)node.get<uint8_t>(offset);
        (void)node.get_bool(offset);
    }
    if (depth == 0) return;
    const auto pointers = node.pointers() < 4 ? node.pointers() : 4;
    for (size_t pointer = 0; pointer < pointers; ++pointer)
    {
        (void)node.has(pointer);
        (void)node.get_text(pointer);
        (void)node.get_data(pointer);
        walk_struct(node.get_struct(pointer), depth - 1);
        for (uint8_t kind = 0; kind <= 7; ++kind)
            walk_list(node.get_list(pointer, static_cast<capnp::element>(kind)),
                depth - 1);
    }
}

static void walk_list(const capnp::list_reader& list, size_t depth)
{
    const auto size = list.size() < 4 ? list.size() : 4;
    for (size_t index = 0; index < size; ++index)
    {
        switch (list.encoding())
        {
            case capnp::element::bit: (void)list.get_bool(index); break;
            case capnp::element::byte: (void)list.get<uint8_t>(index); break;
            case capnp::element::two: (void)list.get<uint16_t>(index); break;
            case capnp::element::four: (void)list.get<uint32_t>(index); break;
            case capnp::element::eight: (void)list.get<uint64_t>(index); break;
            case capnp::element::pointer:
                (void)list.get_text(index);
                (void)list.get_data(index);
                if (depth) walk_list(list.get_list(index,
                    capnp::element::byte), depth - 1);
                break;
            case capnp::element::composite:
                if (depth) walk_struct(list.get_struct(index), depth - 1);
                break;
            default: break;
        }
    }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const capnp::message message(
        const_byte_span{ data, size });
    if (!message) return 0;
    walk_struct(message.root(), 3);
    return 0;
}
