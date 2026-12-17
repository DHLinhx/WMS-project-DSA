#include <cassert>
#include <iostream>
#include <random>
#include <string>

#include "../../core/ds/CancellableQueue.hpp"
#include "../../core/model/applyorder.hpp"

static ApplyOrder makeOrder(int id, const std::string& requester) {
    ApplyOrder order;
    order.applyid = id;
    order.requesterid = requester;
    order.status = ApplyOrderStatus::pending;
    order.createdat = "2026-12-13";
    return order;
}

static void testEmptyAndSingleElement() {
    CancellableQueue<int, ApplyOrder> q;
    assert(q.empty());
    assert(q.size() == 0);
    assert(q.isConsistent());

  
    assert(!q.cancelById(999));
    assert(q.isConsistent());

  
    bool threw = false;
    try {
        q.dequeue();
    } catch (const std::underflow_error&) {
        threw = true;
    }
    assert(threw);


    assert(q.enqueue(10, makeOrder(10, "NV01")));
    assert(q.size() == 1 && q.isConsistent());
    assert(q.cancelById(10));
    assert(q.empty() && q.isConsistent());
    assert(!q.contains(10));
}

static void testCancelHeadMiddleTailAndDuplicate() {
    CancellableQueue<int, ApplyOrder> q;
    assert(q.enqueue(1, makeOrder(1, "A")));
    assert(q.enqueue(2, makeOrder(2, "B")));
    assert(q.enqueue(3, makeOrder(3, "C")));
    assert(q.enqueue(4, makeOrder(4, "D")));
    assert(q.enqueue(5, makeOrder(5, "E")));
    assert(q.size() == 5 && q.isConsistent());

   
    assert(!q.enqueue(3, makeOrder(3, "DUP")));
    assert(q.size() == 5 && q.isConsistent());

    
    assert(!q.cancelById(404));
    assert(q.size() == 5 && q.isConsistent());

 
    assert(q.cancelById(3));
    assert(!q.contains(3) && q.size() == 4 && q.isConsistent());

   
    assert(q.cancelById(1));
    assert(!q.contains(1) && q.size() == 3 && q.isConsistent());
    assert(q.peek().applyid == 2);

  
    assert(q.cancelById(5));
    assert(!q.contains(5) && q.size() == 2 && q.isConsistent());


    assert(q.dequeue().applyid == 2 && q.isConsistent());
    assert(q.dequeue().applyid == 4 && q.isConsistent());
    assert(q.empty() && q.isConsistent());

    assert(q.enqueue(3, makeOrder(3, "RE-ADD")));
    assert(q.size() == 1 && q.isConsistent());
    assert(q.dequeue().requesterid == "RE-ADD");
    assert(q.empty() && q.isConsistent());
}

struct NaiveBaseline {
    int ids[100]{};
    int vals[100]{};
    std::size_t count = 0;

    int findIndex(int id) const {
        for (std::size_t i = 0; i < count; ++i) {
            if (ids[i] == id) return static_cast<int>(i);
        }
        return -1;
    }

    void pushBack(int id, int val) {
        ids[count] = id;
        vals[count] = val;
        ++count;
    }

    int popFront() {
        int val = vals[0];
        removeAt(0);
        return val;
    }

    void removeAt(std::size_t idx) {
        for (std::size_t i = idx; i + 1 < count; ++i) {
            ids[i] = ids[i + 1];
            vals[i] = vals[i + 1];
        }
        --count;
    }
};

static void testRandomStressWithRehash() {
    CancellableQueue<int, int> q(5);
    NaiveBaseline baseline;

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> opDist(0, 2);
    std::uniform_int_distribution<int> idDist(1, 80);

    for (int step = 0; step < 1000; ++step) {
        int op = opDist(rng);
        int id = idDist(rng);

        if (op == 0) {
            int idx = baseline.findIndex(id);
            bool expected = (idx == -1);
            bool actual = q.enqueue(id, id * 10);
            assert(actual == expected);
            if (expected) {
                baseline.pushBack(id, id * 10);
            }
        } else if (op == 1) {
            if (baseline.count > 0) {
                int expectedVal = baseline.popFront();
                int actualVal = q.dequeue();
                assert(actualVal == expectedVal);
            }
        } else {
            int idx = baseline.findIndex(id);
            bool expected = (idx != -1);
            bool actual = q.cancelById(id);
            assert(actual == expected);
            if (expected) {
                baseline.removeAt(static_cast<std::size_t>(idx));
            }
        }

        assert(q.isConsistent());
        assert(q.size() == baseline.count);
    }

    std::size_t idx = 0;
    q.forEach([&](const CancellableQueue<int, int>::Entry& entry) {
        assert(idx < baseline.count);
        assert(entry.id == baseline.ids[idx]);
        assert(entry.value == baseline.vals[idx]);
        ++idx;
    });
    assert(idx == baseline.count);
}

int main() {
    testEmptyAndSingleElement();
    testCancelHeadMiddleTailAndDuplicate();
    testRandomStressWithRehash();

    std::cout << "[PASS] All CancellableQueue unit & stress tests passed!" << std::endl;
    return 0;
}