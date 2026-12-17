#include <cassert>
#include <filesystem>
#include <iostream>
#include <stdexcept>

#include "../../benchmark/DataGenerator.hpp"
#include "../../core/ds/DynamicArray.hpp"
#include "../../persistence/CsvStorage.hpp"
using namespace std;

int main() {
  // Test 0: DynamicArray tu cai dat (nhan doi suc chua, copy doc lap, out_of_range)
  DynamicArray<int> arr;
  assert(arr.empty() && arr.capacity() == 4);
  for (int i = 1; i <= 9; i++) arr.push_back(i * 10);
  assert(arr.size() == 9 && arr.capacity() == 16);
  DynamicArray<int> copyArr = arr;
  copyArr[0] = 999;
  assert(arr[0] == 10 && copyArr[0] == 999);
  arr.pop_back();
  assert(arr.size() == 8 && arr[7] == 80);
  bool caught = false;
  try {
    (void)arr[8];
  } catch (const out_of_range &) {
    caught = true;
  }
  assert(caught);
  cout << "[PASS] Test 0: DynamicArray (doubling 4->8->16, deep copy, bounds)\n";

  CsvStorage storage;
  DataGenerator gen;

  WarehouseData sample = storage.loadAll("persistence/data");
  assert(sample.items.size() == 10);
  assert(sample.batches.size() == 18);
  assert(sample.applyOrders.size() == 6);
  assert(sample.items[0].itemid == 1001 && sample.items[0].totalcount == 190);
  cout << "[PASS] Test 1: Doc du lieu mau CSV\n";

  filesystem::create_directories("build/test_csv");
  storage.saveAll("build/test_csv", sample);
  WarehouseData reloaded = storage.loadAll("build/test_csv");

  assert(reloaded.items.size() == sample.items.size());
  assert(reloaded.batches.size() == sample.batches.size());
  assert(reloaded.applyOrders.size() == sample.applyOrders.size());
  assert(reloaded.items[7].itemname == sample.items[7].itemname);
  assert(reloaded.applyOrders[0].items.size() == 2);
  cout << "[PASS] Test 2: Luu va doc lai CSV (Round-Trip)\n";

  WarehouseData d10 = gen.generate(10000, 42);
  WarehouseData d100 = gen.generate(100000, 42);
  assert(d10.items.size() == 10000);
  assert(d10.batches.size() == 20000);
  assert(d100.items.size() == 100000);
  assert(d100.batches.size() == 200000);
  cout << "[PASS] Test 3: Sinh du lieu 10k va 100k\n";

  cout << "ALL TESTS PASSED!\n";
  return 0;
}