#include <cassert>
#include <iostream>
#include <string>
#include "../../core/ds/DoublyLinkedList.hpp"

int main() {
    DoublyLinkedList<std::string> list;
    assert(list.empty());
    assert(list.size() == 0);

    // Test pushBack & removeNode giữa / đầu / cuối
    auto* n1 = list.pushBack("ORD-01");
    auto* n2 = list.pushBack("ORD-02");
    auto* n3 = list.pushBack("ORD-03");
    assert(list.size() == 3);

    // Xóa giữa (ORD-02)
    list.removeNode(n2);
    assert(list.size() == 2);
    assert(list.getHead()->data == "ORD-01");
    assert(list.getTail()->data == "ORD-03");

    // Xóa cuối (ORD-03)
    list.removeNode(n3);
    assert(list.size() == 1);
    assert(list.getHead() == n1 && list.getTail() == n1);

    // popFront phần tử duy nhất (ORD-01)
    assert(list.popFront() == "ORD-01");
    assert(list.empty());

    // Test ngoại lệ khi popFront trên list rỗng
    bool threw = false;
    try {
        list.popFront();
    } catch (const std::underflow_error&) {
        threw = true;
    }
    assert(threw);

    std::cout << "[PASS] All DoublyLinkedList tests passed!" << std::endl;
    return 0;
}