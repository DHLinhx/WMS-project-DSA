#include <cassert>
#include <iostream>

#include "../../core/ds/ExpiryIndex.hpp"

int main() {
    ExpiryIndex index;
    assert(index.empty());
    assert(index.size() == 0);
    assert(index.queryRange(20260101, 20261231).empty());

    Batch b1{2001, 1001, "A1-01", 20261220, 100, 40};
    Batch b2{2002, 1001, "A1-02", 20270315, 150, 120};
    Batch b3{2003, 1001, "A1-03", 20261220, 50, 30};
    Batch b4{2004, 1002, "A2-01", 20261215, 100, 25};
    Batch b5{2007, 1003, "A3-02", 20261130, 50, 0};

    assert(index.insertUnique(b1));
    assert(!index.insertUnique(b1));
    index.insert(b2);
    index.insert(b3);
    index.insert(b4);
    index.insert(b5);
    assert(index.size() == 5);

    auto r1 = index.queryRange(20261215, 20261220);
    assert(r1.size() == 3);
    assert(r1[0].batchid == 2004);
    assert(r1[1].batchid == 2001);
    assert(r1[2].batchid == 2003);

    auto rAll = index.queryRange(20261101, 20261231, false);
    auto rAvail = index.queryRange(20261101, 20261231, true);
    assert(rAll.size() == 4);
    assert(rAvail.size() == 3);

    assert(index.queryRange(20270101, 20260101).empty());
    assert(index.queryRange(20250101, 20251231).empty());

    assert(!index.updateAllowCount(20261220, 2001, -10));
    const Batch* unchanged = index.find(20261220, 2001);
    assert(unchanged != nullptr && unchanged->allowcount == 40);

    assert(index.updateAllowCount(20261220, 2001, 0));
    const Batch* found = index.find(20261220, 2001);
    assert(found != nullptr && found->allowcount == 0);
    assert(index.queryRange(20261215, 20261220, true).size() == 2);

    assert(index.remove(20261220, 2003));
    assert(!index.remove(20261220, 9999));
    assert(index.size() == 4);

    std::cout << "[PASS] All ExpiryIndex tests passed!" << std::endl;
    return 0;
}
