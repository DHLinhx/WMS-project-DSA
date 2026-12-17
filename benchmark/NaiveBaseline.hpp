#ifndef NAIVE_BASELINE_HPP
#define NAIVE_BASELINE_HPP

#include "../core/ds/DynamicArray.hpp"
#include "../core/model/batch.hpp"
#include "../core/model/item.hpp"

class NaiveBaseline {
public:
  int findItemLinear(const DynamicArray<Item> &items, int targetId);
  DynamicArray<Batch> filterByExpiryLinear(const DynamicArray<Batch> &batches,
                                           int fromDate, int toDate);
  int findEarliestBatchLinear(const DynamicArray<Batch> &batches,
                              int targetItemId);
};

#endif
