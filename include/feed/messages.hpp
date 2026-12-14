#pragma once
#include <cstdint>

namespace feed {

enum class MsgType : uint8_t { Add = 'A', Cancel = 'X', Execute = 'E', Replace = 'R', Trade = 'T' };
enum class Side : uint8_t { Buy = 'B', Sell = 'S' };

#pragma pack(push, 1)
struct AddOrder     { MsgType type; Side side; uint64_t ts; uint64_t order_id; int64_t price; uint32_t qty; };
struct CancelOrder  { MsgType type; uint64_t ts; uint64_t order_id; uint32_t qty; };
struct ExecuteOrder { MsgType type; uint64_t ts; uint64_t order_id; uint32_t qty; };
struct ReplaceOrder { MsgType type; uint64_t ts; uint64_t old_id; uint64_t new_id; int64_t price; uint32_t qty; };
struct Trade        { MsgType type; uint64_t ts; int64_t price; uint32_t qty; };
#pragma pack(pop)

static_assert(sizeof(AddOrder) == 30);
static_assert(sizeof(CancelOrder) == 21);
static_assert(sizeof(ExecuteOrder) == 21);
static_assert(sizeof(ReplaceOrder) == 37);
static_assert(sizeof(Trade) == 21);

}  // namespace feed