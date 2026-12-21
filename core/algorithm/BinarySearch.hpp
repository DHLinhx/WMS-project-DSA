#ifndef BINARY_SEARCH_HPP
#define BINARY_SEARCH_HPP

#include "../ds/DynamicArray.hpp"
#include "../model/batch.hpp"
#include "../model/item.hpp"

class BinarySearch {
public:
  int findItemById(const DynamicArray<Item> &sortedItems, int targetId) const;
  int lowerBoundByExpiry(const DynamicArray<Batch> &sortedBatches,
                         int fromDate) const;
};

#endif
