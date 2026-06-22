#include <iostream>
#include <cassert>
#include <stdexcept>
#include <chrono>

#include "DList.h"
#include "FileLogger.h"
using namespace std;

struct Order {
    std::array<uint8_t, 16> order_id;
    char name[100];
    int64_t created_time;
    int64_t processed_time;
    bool operator==(const Order& other) const {
        return order_id == other.order_id;
    }
    friend std::ostream& operator<<(std::ostream& os, const Order& o) {
        return os << o.name << " (created " << o.created_time << ")";
    }
};

constexpr std::array<uint8_t, 16> guid(
    uint8_t a, uint8_t b, uint8_t c, uint8_t d,
    uint8_t e, uint8_t f, uint8_t g, uint8_t h,
    uint8_t i, uint8_t j, uint8_t k, uint8_t l,
    uint8_t m, uint8_t n, uint8_t o, uint8_t p) {
    return {a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p};
}

Order makeOrder(const std::array<uint8_t, 16>& id, const char* nm,
                int64_t created, int64_t processed) {
    Order o{};
    o.order_id = id;
    std::strncpy(o.name, nm, sizeof(o.name) - 1);
    o.created_time = created;
    o.processed_time = processed;
    return o;
}

static int _passed = 0, _failed = 0;

#define TEST(name, expr) \
    do { \
        if (expr) { cout << "[PASS] " name "\n"; ++_passed; } \
        else      { cout << "[FAIL] " name "\n"; ++_failed; } \
    } while(0)

#define TEST_THROWS(name, stmt) \
    do { \
        bool _threw = false; \
        try { stmt; } catch (const std::out_of_range&) { _threw = true; } \
        TEST(name, _threw); \
    } while(0)

static Order makeTestOrder(const char* nm) {
    static uint8_t _ctr = 0;
    Order o{};
    o.order_id[15] = ++_ctr;
    std::strncpy(o.name, nm, sizeof(o.name) - 1);
    o.created_time = 0; o.processed_time = 0;
    return o;
}

static Order makeStressOrder(int id) {
    Order o{};
    o.order_id[0] = (id >> 24) & 0xFF;
    o.order_id[1] = (id >> 16) & 0xFF;
    o.order_id[2] = (id >>  8) & 0xFF;
    o.order_id[3] = (id      ) & 0xFF;
    o.order_id[4] = 0xBB;
    std::snprintf(o.name, sizeof(o.name), "stress_%d", id);
    o.created_time = 0; o.processed_time = 0;
    return o;
}

void RunTests() {
    cout << "\n=== BiDirectionalList edge-case tests ===\n";

    {
        DList<Order> L;
        TEST("empty: Count==0",      L.Count() == 0);
        TEST("empty: Size==0",       L.Size()  == 0);
        TEST_THROWS("empty: PopFront throws",  L.PopFront());
        TEST_THROWS("empty: PopBack throws",   L.PopBack());
        TEST_THROWS("empty: Head throws",      L.Head());
        TEST_THROWS("empty: Tail throws",      L.Tail());
    }

    {
        DList<Order> L;
        Order a = makeTestOrder("Alpha");
        Order b = makeTestOrder("Beta");
        L.PushAfter(a, b);
        TEST("PushAfter on empty: Count==1", L.Count() == 1);
        TEST("PushAfter on empty: Head==a",  L.Head() == a);
    }
    {
        DList<Order> L;
        Order a = makeTestOrder("Alpha2");
        Order b = makeTestOrder("Beta2");
        L.PushBefore(a, b);
        TEST("PushBefore on empty: Count==1", L.Count() == 1);
        TEST("PushBefore on empty: Head==a",  L.Head() == a);
    }

    {
        DList<Order> L;
        Order a = makeTestOrder("Exists");
        Order x = makeTestOrder("Ghost");
        Order n = makeTestOrder("New");
        L.PushBack(a);
        TEST_THROWS("PushAfter bad dst throws",  L.PushAfter(n, x));
        TEST_THROWS("PushBefore bad dst throws", L.PushBefore(n, x));
    }

    {
        DList<Order> L;
        Order a = makeTestOrder("Solo");
        L.PushBack(a);
        TEST("single: Count==1",    L.Count() == 1);
        TEST("single: Head==Tail",  L.Head()  == L.Tail());
        Order popped = L.PopFront();
        TEST("single: pop value",   popped == a);
        TEST("single: Count==0",    L.Count() == 0);
        TEST("single: Size==0",     L.Size()  == 0);
        TEST_THROWS("single: Head after pop throws", L.Head());
        TEST_THROWS("single: Tail after pop throws", L.Tail());
    }

    {
        DList<Order> L;
        Order a = makeTestOrder("First");
        Order b = makeTestOrder("Second");
        L.PushFront(b);
        L.PushFront(a);
        TEST("PushFront: Head==a", L.Head() == a);
        TEST("PushFront: Tail==b", L.Tail() == b);
        TEST("PushFront: Count==2", L.Count() == 2);
    }

    {
        DList<Order> L;
        Order a = makeTestOrder("One");
        Order b = makeTestOrder("Two");
        L.PushBack(a);
        L.PushBack(b);
        TEST("PushBack: Head==a", L.Head() == a);
        TEST("PushBack: Tail==b", L.Tail() == b);
    }

    {
        DList<Order> L;
        Order a = makeTestOrder("A");
        Order b = makeTestOrder("B");
        Order mid = makeTestOrder("Mid");
        L.PushBack(a);
        L.PushBack(b);
        L.PushAfter(mid, a);
        TEST("PushAfter: Count==3",    L.Count() == 3);
        TEST("PushAfter: Head still a", L.Head() == a);
        TEST("PushAfter: Tail still b", L.Tail() == b);
        L.PopFront();
        TEST("PushAfter: next after a is mid", L.Head() == mid);
    }

    {
        DList<Order> L;
        Order a = makeTestOrder("PA");
        Order b = makeTestOrder("PB");
        Order mid = makeTestOrder("PMid");
        L.PushBack(a);
        L.PushBack(b);
        L.PushBefore(mid, b);
        TEST("PushBefore: Count==3",     L.Count() == 3);
        TEST("PushBefore: Head still a", L.Head() == a);
        TEST("PushBefore: Tail still b", L.Tail() == b);
        L.PopBack();
        TEST("PushBefore: prev before b is mid", L.Tail() == mid);
    }

    {
        DList<Order> L;
        Order a = makeTestOrder("X");
        Order b = makeTestOrder("Y");
        L.PushBack(a);
        L.PushBack(b);
        Order popped = L.PopBack();
        TEST("PopBack: returns tail value", popped == b);
        TEST("PopBack: new Tail==a",        L.Tail() == a);
        TEST("PopBack: Count==1",           L.Count() == 1);
    }

    {
        DList<Order> L;
        Order a = makeTestOrder("Real");
        Order ghost = makeTestOrder("Ghost2");
        L.PushBack(a);
        TEST_THROWS("PopSelect missing throws", L.PopSelect(ghost));
    }

    {
        DList<Order> L;
        Order a = makeTestOrder("Sz");
        size_t before = L.Size();
        L.PushBack(a);
        TEST("Size grows on push",   L.Size() == before + sizeof(Element<Order>));
        L.PopBack();
        TEST("Size shrinks on pop",  L.Size() == before);
    }

    cout << "\nResults: " << _passed << " passed, " << _failed << " failed.\n";
    cout << "=========================================\n\n";
}

void RunStressTests() {
    using clock = std::chrono::high_resolution_clock;
    auto ms = [](clock::time_point a, clock::time_point b) {
        return std::chrono::duration<double, std::milli>(b - a).count();
    };

    constexpr int N_STACK = 1'000'000;
    constexpr int N_SPEED = 100'000;

    cout << "\n=== BiDirectionalList stress / stack-safety tests ===\n";
    cout << "  stack-safety N = " << N_STACK << "   speed N = " << N_SPEED << "\n\n";

    {
        bool survived = true;
        auto t0 = clock::now();
        try {
            DList<Order> L;
            for (int i = 0; i < N_STACK; ++i)
                L.PushBack(makeStressOrder(i));
        } catch (...) { survived = false; }
        cout << "[" << (survived ? "PASS" : "FAIL") << "] "
             << "destructor: no stack overflow at " << N_STACK << " nodes"
             << "  (" << ms(t0, clock::now()) << " ms total)\n";
        if (survived) ++_passed; else ++_failed;
    }

    {
        DList<Order> L;
        auto t0 = clock::now();
        for (int i = 0; i < N_SPEED; ++i)
            L.PushBack(makeStressOrder(i));
        double elapsed = ms(t0, clock::now());
        TEST("PushBack: Count matches N after bulk insert", L.Count() == N_SPEED);
        cout << "  PushBack " << N_SPEED << " ops: "
             << elapsed << " ms  ("
             << (elapsed / N_SPEED * 1000.0) << " µs/op)\n";
    }

    {
        DList<Order> L;
        auto t0 = clock::now();
        for (int i = 0; i < N_SPEED; ++i)
            L.PushFront(makeStressOrder(i));
        double elapsed = ms(t0, clock::now());
        TEST("PushFront: Count matches N after bulk insert", L.Count() == N_SPEED);
        cout << "  PushFront " << N_SPEED << " ops: "
             << elapsed << " ms  ("
             << (elapsed / N_SPEED * 1000.0) << " µs/op)\n";
    }

    {
        DList<Order> L;
        for (int i = 0; i < N_SPEED; ++i)
            L.PushBack(makeStressOrder(i));

        bool ok = true;
        auto t0 = clock::now();
        for (int i = 0; i < N_SPEED; ++i) {
            try { L.PopFront(); } catch (...) { ok = false; break; }
        }
        double elapsed = ms(t0, clock::now());
        ok = ok && (L.Count() == 0);
        TEST("PopFront: list empty after draining N elements", ok);
        cout << "  PopFront " << N_SPEED << " ops: "
             << elapsed << " ms  ("
             << (elapsed / N_SPEED * 1000.0) << " µs/op)\n";
    }

    {
        DList<Order> L;
        for (int i = 0; i < N_SPEED; ++i)
            L.PushBack(makeStressOrder(i));

        bool ok = true;
        auto t0 = clock::now();
        for (int i = 0; i < N_SPEED; ++i) {
            try { L.PopBack(); } catch (...) { ok = false; break; }
        }
        double elapsed = ms(t0, clock::now());
        ok = ok && (L.Count() == 0);
        TEST("PopBack: list empty after draining N elements", ok);
        cout << "  PopBack " << N_SPEED << " ops: "
             << elapsed << " ms  ("
             << (elapsed / N_SPEED * 1000.0) << " µs/op)\n";
    }

    {
        DList<Order> L;
        for (int i = 0; i < N_SPEED; ++i)
            L.PushBack(makeStressOrder(i));

        Order first = makeStressOrder(0);
        Order last  = makeStressOrder(N_SPEED - 1);

        auto t0 = clock::now();
        Element<Order>* p = L.Find(first);
        double head_ms = ms(t0, clock::now());
        TEST("Find: locates head element", p != nullptr);
        cout << "  Find head (O(1)): " << head_ms << " ms\n";

        t0 = clock::now();
        p = L.Find(last);
        double tail_ms = ms(t0, clock::now());
        TEST("Find: locates tail element", p != nullptr);
        cout << "  Find tail (O(1)): " << tail_ms << " ms\n";
    }

    {
        DList<Order> L;
        for (int i = 0; i < N_SPEED; ++i)
            L.PushBack(makeStressOrder(i));

        Order mid = makeStressOrder(N_SPEED / 2);
        auto t0 = clock::now();
        Element<Order>* p = L.Find(mid);
        double mid_ms = ms(t0, clock::now());
        TEST("Find: locates middle element", p != nullptr);
        cout << "  Find middle (O(N/2)): " << mid_ms << " ms\n";
    }

    cout << "\nStress results: " << _passed << " passed, " << _failed << " failed.\n";
    cout << "=====================================================\n\n";
}

int main() {
    RunTests();
    RunStressTests();

    Order orders[5] = {
        makeOrder(guid(0x55,0x0e,0x84,0x00,0xe2,0x9b,0x41,0xd4,
                       0xa7,0x16,0x44,0x66,0x55,0x44,0x00,0x01),
                  "Widget Assembly Kit",     1718000000, 1718003600),
        makeOrder(guid(0x6b,0xa7,0xb8,0x10,0x9d,0xad,0x11,0xd1,
                       0x80,0xb4,0x00,0xc0,0x4f,0xd4,0x30,0xc8),
                  "Bulk Steel Bolts",        1718100000, 1718104500),
        makeOrder(guid(0x12,0x34,0x56,0x78,0x9a,0xbc,0xde,0xf0,
                       0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88),
                  "Office Chair (Ergonomic)",1718200000, 0),
        makeOrder(guid(0xff,0xee,0xdd,0xcc,0xbb,0xaa,0x99,0x88,
                       0x77,0x66,0x55,0x44,0x33,0x22,0x11,0x00),
                  "Coffee Beans 5kg",        1718300000, 1718302000),
        makeOrder(guid(0xab,0xcd,0xef,0x01,0x23,0x45,0x67,0x89,
                       0xab,0xcd,0xef,0x01,0x23,0x45,0x67,0x89),
                  "Replacement Laptop Screen",1718400000, 1718410800),
    };
    Order order =
        makeOrder(guid(0x15,0x0e,0x84,0x00,0xe2,0x9b,0x41,0xd4,
                       0xa7,0x16,0x44,0x66,0x55,0x44,0x00,0x01),
                       "Extra Widget Assembly Kit", 1718000000, 1718003600);

    DList<Order> list(true);
    if (list.Debug())
        list.SetLogger(FileLogger("../log/DList/"));

    for (auto o : orders)
        list.PushBack(o);

    list.PushAfter(order, orders[0]);
    list.PopSelect(orders[1]);
    list.Print();

    return 0;
}
