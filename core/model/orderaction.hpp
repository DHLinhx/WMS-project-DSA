#ifndef ORDER_ACTION_HPP
#define ORDER_ACTION_HPP

#include "Batch.hpp"

enum class OrderActionType {
    add,    
    remove
};

struct OrderAction {
    OrderActionType type = OrderActionType::add;
    Batch batch;
};

#endif