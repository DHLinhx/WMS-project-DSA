#ifndef BINARY_SEARCH_HPP
#define BINARY_SEARCH_HPP

#include <vector>

#include "../model/batch.hpp"
#include "../model/item.hpp"

class BinarySearch {
public:
  int findItemById(const std::vector<Item> &sortedItems, int targetId);
  int lowerBoundByExpiry(const std::vector<Batch> &sortedBatches, int fromDate);
};

#endif
