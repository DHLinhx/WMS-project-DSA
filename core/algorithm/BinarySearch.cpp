#include "BinarySearch.hpp"
using namespace std;

int BinarySearch::findItemById(const DynamicArray<Item> &sortedItems,
                               int targetId) const {
  int low = 0;
  int high = sortedItems.size() - 1;

  while (low <= high) {
    int mid = low + (high - low) / 2;
    if (sortedItems[mid].itemid == targetId) {
      return mid;
    } else if (sortedItems[mid].itemid < targetId) {
      low = mid + 1;
    } else {
      high = mid - 1;
    }
  }
  return -1;
}

int BinarySearch::lowerBoundByExpiry(const DynamicArray<Batch> &sortedBatches,
                                     int fromDate) const {
  int low = 0;
  int high = sortedBatches.size() - 1;
  int ans = sortedBatches.size();

  while (low <= high) {
    int mid = low + (high - low) / 2;
    if (sortedBatches[mid].expirydate >= fromDate) {
      ans = mid;
      high = mid - 1;
    } else {
      low = mid + 1;
    }
  }
  return ans;
}