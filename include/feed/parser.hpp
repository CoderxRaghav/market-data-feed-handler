#pragma once
#include <cstddef>
#include <cstdint>
#include "feed/messages.hpp"

namespace feed {

inline size_t msg_size(MsgType t) {
    switch (t) {
        case MsgType::Add:     return sizeof(AddOrder);
        case MsgType::Cancel:  return sizeof(CancelOrder);
        case MsgType::Execute: return sizeof(ExecuteOrder);
        case MsgType::Replace: return sizeof(ReplaceOrder);
        case MsgType::Trade:   return sizeof(Trade);
    }
    return 0;  // unknown type
}

struct ParseStats { size_t messages = 0; size_t bytes = 0; bool error = false; };

// Handler must have: on_add, on_cancel, on_execute, on_replace, on_trade
template <typename Handler>
ParseStats parse(const uint8_t* data, size_t len, Handler& h) {
    ParseStats st;
    size_t off = 0;
    while (off < len) {
        auto type = static_cast<MsgType>(data[off]);
        size_t sz = msg_size(type);
        if (sz == 0 || off + sz > len) { st.error = true; break; }  // bad type or truncated
        const uint8_t* p = data + off;
        switch (type) {
            case MsgType::Add:     h.on_add(*reinterpret_cast<const AddOrder*>(p)); break;
            case MsgType::Cancel:  h.on_cancel(*reinterpret_cast<const CancelOrder*>(p)); break;
            case MsgType::Execute: h.on_execute(*reinterpret_cast<const ExecuteOrder*>(p)); break;
            case MsgType::Replace: h.on_replace(*reinterpret_cast<const ReplaceOrder*>(p)); break;
            case MsgType::Trade:   h.on_trade(*reinterpret_cast<const Trade*>(p)); break;
        }
        off += sz;
        ++st.messages;
    }
    st.bytes = off;
    return st;
}

}  // namespace feed