#include "BenchmarkRunner.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>

#include "../core/algorithm/BinarySearch.hpp"
#include "../core/ds/ExpiryIndex.hpp"
#include "../core/ds/hashtable.hpp"
#include "../core/ds/minheap.hpp"
#include "DataGenerator.hpp"
#include "NaiveBaseline.hpp"

using namespace std;

// Tinh so mili-giay da troi qua ke tu luc bat dau
static double calcMs(chrono::steady_clock::time_point start) {
  auto end = chrono::steady_clock::now();
  return chrono::duration<double, milli>(end - start).count();
}

// Tinh he so tang toc = Thoi gian Naive / Thoi gian DSA
static double calcSpeedUp(double naiveMs, double dsaMs) {
  if (dsaMs <= 0.0001) {
    return naiveMs / 0.0001;
  }
  return naiveMs / dsaMs;
}

// Tim vi tri lo co han dung som nhat bang cach quet tuyen tinh O(n)
static int findEarliestBatchIndex(const DynamicArray<Batch> &batches) {
  int best = -1;
  for (int i = 0; i < batches.size(); i++) {
    if (batches[i].allowcount <= 0) {
      continue;
    }
    if (best == -1 ||
        batches[i].expirydate < batches[best].expirydate ||
        (batches[i].expirydate == batches[best].expirydate &&
         batches[i].batchid < batches[best].batchid)) {
      best = i;
    }
  }
  return best;
}

// Bai 1: Do thoi gian ghi va nap lai toan bo file CSV (Tang 3 Persistence)
static BenchmarkRow measureBulkCsv(int scale, const WarehouseData &data,
                                   volatile long long &sink) {
  CsvStorage storage;
  string tmpDir = "build/bench_" + to_string(scale);
  filesystem::create_directories(tmpDir);

  auto t0 = chrono::steady_clock::now();
  storage.saveAll(tmpDir, data);
  WarehouseData loaded = storage.loadAll(tmpDir);
  double bulkMs = calcMs(t0);

  sink += loaded.items.size();
  return {scale, "BulkLoad_CSV", bulkMs, bulkMs, 1.0};
}

// Bai 2 (MC1): Do 1000 lan tim vat tu theo ID (Naive vs BinarySearch vs HashTable)
static void measureMc1Lookup(int scale, const WarehouseData &data,
                             DynamicArray<BenchmarkRow> &rows,
                             volatile long long &sink) {
  NaiveBaseline naive;
  BinarySearch bs;

  // Nap du lieu vao HashTable truoc khi do
  HashTable<int, Item> ht;
  for (int i = 0; i < data.items.size(); i++) {
    ht.insert(data.items[i].itemid, data.items[i]);
  }

  // Sinh cung 1000 ma can tim (seed co dinh = 123) de so sanh cong bang
  mt19937 rng(123);
  DynamicArray<int> queryIds;
  for (int i = 0; i < 1000; i++) {
    queryIds.push_back(1 + (int)(rng() % scale));
  }

  // 2a. Tim tuyen tinh Naive O(n)
  auto t0 = chrono::steady_clock::now();
  for (int i = 0; i < 1000; i++) {
    sink += naive.findItemLinear(data.items, queryIds[i]);
  }
  double naiveMs = calcMs(t0);

  // 2b. Tim nhi phan BinarySearch O(log n)
  t0 = chrono::steady_clock::now();
  for (int i = 0; i < 1000; i++) {
    sink += bs.findItemById(data.items, queryIds[i]);
  }
  double bsMs = calcMs(t0);

  // 2c. Tim bang bam HashTable O(1) trung binh
  t0 = chrono::steady_clock::now();
  for (int i = 0; i < 1000; i++) {
    Item *found = ht.find(queryIds[i]);
    if (found != nullptr) {
      sink += found->itemid;
    }
  }
  double htMs = calcMs(t0);

  rows.push_back({scale, "MC1_BinarySearch_1000q", naiveMs, bsMs,
                  calcSpeedUp(naiveMs, bsMs)});
  rows.push_back({scale, "MC1_HashTable_1000q", naiveMs, htMs,
                  calcSpeedUp(naiveMs, htMs)});
}

// Bai 3 (MC2): Do 100 lan loc lo can han trong doan [fromDate..toDate]
static BenchmarkRow measureMc2ExpiryRange(int scale, const WarehouseData &data,
                                          volatile long long &sink) {
  NaiveBaseline naive;
  ExpiryIndex expiryIndex;
  for (int i = 0; i < data.batches.size(); i++) {
    expiryIndex.insert(data.batches[i]);
  }

  int fromDate = 20261201;
  int toDate = 20270115;

  // 3a. Loc tuyen tinh Naive O(n)
  auto t0 = chrono::steady_clock::now();
  for (int i = 0; i < 100; i++) {
    DynamicArray<Batch> res =
        naive.filterByExpiryLinear(data.batches, fromDate, toDate);
    sink += res.size();
  }
  double naiveMs = calcMs(t0);

  // 3b. Truy van doan bang ExpiryIndex O(log n + K)
  t0 = chrono::steady_clock::now();
  for (int i = 0; i < 100; i++) {
    auto res = expiryIndex.queryRange(fromDate, toDate);
    sink += (long long)res.size();
  }
  double bstMs = calcMs(t0);

  return {scale, "MC2_ExpiryIndex_100q", naiveMs, bstMs,
          calcSpeedUp(naiveMs, bstMs)};
}

// Bai 4 (MC2): Do 200 lan rut lo het han som nhat (FEFO: Naive vs MinHeap)
static BenchmarkRow measureMc2Fefo(int scale, const WarehouseData &data,
                                   volatile long long &sink) {
  MinHeap<Batch, BatchFefoLess> fefoHeap;
  DynamicArray<Batch> naiveBatches = data.batches;

  for (int i = 0; i < data.batches.size(); i++) {
    if (data.batches[i].allowcount > 0) {
      fefoHeap.push(data.batches[i]);
    }
  }

  // 4a. Quet mang tim lo nho nhat 200 lan: O(n) moi lan
  auto t0 = chrono::steady_clock::now();
  for (int step = 0; step < 200; step++) {
    int best = findEarliestBatchIndex(naiveBatches);
    if (best != -1) {
      sink += naiveBatches[best].batchid;
      naiveBatches[best].allowcount = 0;
    }
  }
  double naiveMs = calcMs(t0);

  // 4b. Rut dinh MinHeap 200 lan: O(log n) moi lan
  t0 = chrono::steady_clock::now();
  for (int step = 0; step < 200 && !fefoHeap.isEmpty(); step++) {
    Batch top = fefoHeap.pop();
    sink += top.batchid;
  }
  double heapMs = calcMs(t0);

  return {scale, "MC2_MinHeap_FEFO_200pop", naiveMs, heapMs,
          calcSpeedUp(naiveMs, heapMs)};
}

// Chay du 4 bai do tren mot quy mo du lieu (10.000 hoac 100.000)
DynamicArray<BenchmarkRow> BenchmarkRunner::runScale(int scale) {
  DataGenerator gen;
  WarehouseData data = gen.generate(scale, 42);

  // Bien volatile ngan trinh bien dich -O2 tu dong xoa bo vong lap do
  volatile long long sink = 0;

  DynamicArray<BenchmarkRow> rows;
  rows.push_back(measureBulkCsv(scale, data, sink));
  measureMc1Lookup(scale, data, rows, sink);
  rows.push_back(measureMc2ExpiryRange(scale, data, sink));
  rows.push_back(measureMc2Fefo(scale, data, sink));

  (void)sink;
  return rows;
}

// Chay ca 2 moc (10k & 100k), in bang ra man hinh va xuat file CSV
void BenchmarkRunner::runAllAndExport(const string &csvPath) {
  DynamicArray<BenchmarkRow> allRows;
  DynamicArray<BenchmarkRow> r10 = runScale(10000);
  DynamicArray<BenchmarkRow> r100 = runScale(100000);

  for (int i = 0; i < r10.size(); i++) {
    allRows.push_back(r10[i]);
  }
  for (int i = 0; i < r100.size(); i++) {
    allRows.push_back(r100[i]);
  }

  cout << left << setw(8) << "Scale" << setw(26) << "Task" << right << setw(12)
       << "Naive (ms)" << setw(12) << "DSA (ms)" << setw(12) << "SpeedUp\n";
  cout << string(70, '-') << '\n';

  ofstream fout(csvPath);
  fout << "scale,task,naive_ms,dsa_ms,speedup\n";

  cout << fixed << setprecision(3);
  fout << fixed << setprecision(3);

  for (int i = 0; i < allRows.size(); i++) {
    const BenchmarkRow &r = allRows[i];
    cout << left << setw(8) << r.scale << setw(26) << r.task << right
         << setw(12) << r.naiveMs << setw(12) << r.dsaMs << setw(11)
         << r.speedUp << "x\n";
    fout << r.scale << ',' << r.task << ',' << r.naiveMs << ',' << r.dsaMs
         << ',' << r.speedUp << '\n';
  }
  cout << "\nDa xuat ket qua ra: " << csvPath << '\n';
}

#ifdef BENCHMARK_MAIN
int main() {
  BenchmarkRunner runner;
  filesystem::create_directories("build");
  runner.runAllAndExport("build/benchmark_results.csv");
  return 0;
}
#endif
