#include "BinarySearch.hpp"
using namespace std;

int BinarySearch::findItemById(const vector<Item> &sortedItems, int targetId) {
  int low = 0;
  int high = (int)sortedItems.size() - 1;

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

int BinarySearch::lowerBoundByExpiry(const vector<Batch> &sortedBatches,
                                     int fromDate) {
  int low = 0;
  int high = (int)sortedBatches.size() - 1;
  int ans = (int)sortedBatches.size();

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