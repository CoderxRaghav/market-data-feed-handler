import struct, random, sys
import heapq

# Same layout as messages.hpp (little-endian, packed)
ADD     = struct.Struct("<BBQQqI")   # type, side, ts, order_id, price, qty
CANCEL  = struct.Struct("<BQQI")     # type, ts, order_id, qty
EXECUTE = struct.Struct("<BQQI")
REPLACE = struct.Struct("<BQQQqI")   # type, ts, old_id, new_id, price, qty
TRADE   = struct.Struct("<BQqI")     # type, ts, price, qty

def generate(path, n, seed=42):
    random.seed(seed)
    ids, pos = [], {}
    qty_of, side_of, price_of = {}, {}, {}
    bids, asks = [], []                 # heaps, lazy deletion
    next_id, ts, mid = 1, 1_000_000_000, 10000
    B = ord("B")

    def add_live(oid, side, price, q):
        pos[oid] = len(ids); ids.append(oid)
        qty_of[oid], side_of[oid], price_of[oid] = q, side, price
        if side == B: heapq.heappush(bids, (-price, oid))
        else:         heapq.heappush(asks, (price, oid))

    def remove_live(oid):
        i = pos.pop(oid); last = ids.pop()
        if last != oid:
            ids[i] = last; pos[last] = i
        del qty_of[oid], side_of[oid], price_of[oid]

    def best_bid():
        while bids and bids[0][1] not in qty_of: heapq.heappop(bids)
        return -bids[0][0] if bids else None

    def best_ask():
        while asks and asks[0][1] not in qty_of: heapq.heappop(asks)
        return asks[0][0] if asks else None

    def safe_price(side, price):        # kabhi cross nahi karega
        if side == B:
            a = best_ask()
            if a is not None and price >= a: price = a - 1
        else:
            b = best_bid()
            if b is not None and price <= b: price = b + 1
        return price

    out = []
    for _ in range(n):
        ts += random.randint(100, 5000)
        mid += random.choice([-1, 0, 0, 1])
        r = random.random()
        if r < 0.55 or not ids:                         # Add
            side = random.choice(b"BS")
            off = random.randint(1, 20)
            price = safe_price(side, mid - off if side == B else mid + off)
            q = random.randint(1, 500)
            out.append(ADD.pack(ord("A"), side, ts, next_id, price, q))
            add_live(next_id, side, price, q); next_id += 1
        elif r < 0.80:                                  # Cancel
            oid = random.choice(ids)
            out.append(CANCEL.pack(ord("X"), ts, oid, qty_of[oid]))
            remove_live(oid)
        elif r < 0.92:                                  # Execute
            oid = random.choice(ids)
            q = random.randint(1, qty_of[oid])
            out.append(EXECUTE.pack(ord("E"), ts, oid, q))
            out.append(TRADE.pack(ord("T"), ts, price_of[oid], q))
            qty_of[oid] -= q
            if qty_of[oid] == 0:
                remove_live(oid)
        else:                                           # Replace
            old = random.choice(ids)
            side = side_of[old]
            remove_live(old)
            price = safe_price(side, mid + random.randint(-20, 20))
            q = random.randint(1, 500)
            out.append(REPLACE.pack(ord("R"), ts, old, next_id, price, q))
            add_live(next_id, side, price, q); next_id += 1
    with open(path, "wb") as f:
        f.write(b"".join(out))

if __name__ == "__main__":
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 1_000_000
    generate("feed.bin", n)
    print("wrote feed.bin with", n, "events")