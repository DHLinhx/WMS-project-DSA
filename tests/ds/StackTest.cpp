
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>

#include "../../core/ds/Stack.hpp"
#include "../../core/model/orderaction.hpp"

int main() {
    
    Stack<int> st;
    assert(st.isEmpty());
    assert(st.empty());
    assert(st.size() == 0);

   
    bool popThrew = false;
    try {
        st.pop();
    } catch (const std::underflow_error&) {
        popThrew = true;
    }
    assert(popThrew);

    bool peekThrew = false;
    try {
        st.peek();
    } catch (const std::underflow_error&) {
        peekThrew = true;
    }
    assert(peekThrew);

    
    st.push(10);
    st.push(20);
    st.push(30);
    assert(!st.isEmpty());
    assert(st.size() == 3);
    assert(st.peek() == 30);
    assert(st.size() == 3); // 

    assert(st.pop() == 30);
    assert(st.pop() == 20);
    assert(st.pop() == 10);
    assert(st.isEmpty());
    assert(st.size() == 0);


    st.push(99);
    st.push(100);
    assert(st.peek() == 100);
    st.clear();
    assert(st.isEmpty());
    assert(st.size() == 0);

    Stack<OrderAction> undoStack;
    Batch b1{3001, 1001, "A1-01", 20270101, 50, 50};
    Batch b2{3002, 1002, "A2-01", 20270201, 80, 80};

    undoStack.push(OrderAction{OrderActionType::add, b1});
    undoStack.push(OrderAction{OrderActionType::add, b2});
    undoStack.push(OrderAction{OrderActionType::remove, b2});
    assert(undoStack.size() == 3);

    OrderAction last = undoStack.pop();
    assert(last.type == OrderActionType::remove);
    assert(last.batch.batchid == 3002);

    OrderAction secondLast = undoStack.pop();
    assert(secondLast.type == OrderActionType::add);
    assert(secondLast.batch.batchid == 3002);
    assert(undoStack.size() == 1);

    std::cout << "[PASS] All Stack tests passed!" << std::endl;
    return 0;
}