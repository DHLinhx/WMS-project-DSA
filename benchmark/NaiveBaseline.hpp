#ifndef NAIVE_BASELINE_HPP
#define NAIVE_BASELINE_HPP

#include <vector>

#include "../core/model/batch.hpp"
#include "../core/model/item.hpp"

class NaiveBaseline {
public:
  int findItemLinear(const std::vector<Item> &items, int targetId);
  std::vector<Batch> filterByExpiryLinear(const std::vector<Batch> &batches,
                                          int fromDate, int toDate);
  int findEarliestBatchLinear(const std::vector<Batch> &batches,
                              int targetItemId);
};

#endif
