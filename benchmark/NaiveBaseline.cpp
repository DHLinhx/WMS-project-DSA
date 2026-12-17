#include "NaiveBaseline.hpp"
using namespace std;

int NaiveBaseline::findItemLinear(const DynamicArray<Item> &items, int targetId) {
  for (int i = 0; i < items.size(); i++) {
    if (items[i].itemid == targetId) {
      return i;
    }
  }
  return -1;
}

DynamicArray<Batch> NaiveBaseline::filterByExpiryLinear(const DynamicArray<Batch> &batches,
                                                        int fromDate, int toDate) {
  DynamicArray<Batch> result;
  for (int i = 0; i < batches.size(); i++) {
    if (batches[i].expirydate >= fromDate && batches[i].expirydate <= toDate) {
      result.push_back(batches[i]);
    }
  }
  return result;
}

int NaiveBaseline::findEarliestBatchLinear(const DynamicArray<Batch> &batches,
                                           int targetItemId) {
  int best = -1;
  for (int i = 0; i < batches.size(); i++) {
    if (batches[i].itemid != targetItemId || batches[i].allowcount <= 0) {
      continue;
    }
    if (best == -1 || batches[i].expirydate < batches[best].expirydate ||
        (batches[i].expirydate == batches[best].expirydate &&
         batches[i].batchid < batches[best].batchid)) {
      best = i;
    }
  }
  return best;
}