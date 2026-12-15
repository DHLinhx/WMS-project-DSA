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

static double calcMs(chrono::steady_clock::time_point start) {
  auto end = chrono::steady_clock::now();
  return chrono::duration<double, milli>(end - start).count();
}

static double calcSpeedUp(double naiveMs, double dsaMs) {
  if (dsaMs <= 0.0001)
    return naiveMs / 0.0001;
  return naiveMs / dsaMs;
}

DynamicArray<BenchmarkRow> BenchmarkRunner::runScale(int scale) {
  DataGenerator gen;
  CsvStorage storage;
  NaiveBaseline naive;
  BinarySearch bs;
  DynamicArray<BenchmarkRow> rows;

  WarehouseData data = gen.generate(scale, 42);
  volatile long long sink = 0;

  string tmpDir = "build/bench_" + to_string(scale);
  filesystem::create_directories(tmpDir);
  auto t0 = chrono::steady_clock::now();
  storage.saveAll(tmpDir, data);
  WarehouseData loaded = storage.loadAll(tmpDir);
  double bulkMs = calcMs(t0);
  sink += (long long)loaded.items.size();
  rows.push_back({scale, "BulkLoad_CSV", bulkMs, bulkMs, 1.0});

  HashTable<int, Item> ht;
  for (int i = 0; i < (int)data.items.size(); i++) {
    ht.insert(data.items[i].itemid, data.items[i]);
  }

  mt19937 rng(123);
  DynamicArray<int> qIds;
  for (int i = 0; i < 1000; i++) {
    qIds.push_back(1 + (int)(rng() % scale));
  }

  t0 = chrono::steady_clock::now();
  for (int i = 0; i < 1000; i++) {
    sink += naive.findItemLinear(data.items, qIds[i]);
  }
  double mc1NaiveMs = calcMs(t0);

  t0 = chrono::steady_clock::now();
  for (int i = 0; i < 1000; i++) {
    sink += bs.findItemById(data.items, qIds[i]);
  }
  double mc1BsMs = calcMs(t0);

  t0 = chrono::steady_clock::now();
  for (int i = 0; i < 1000; i++) {
    Item *found = ht.find(qIds[i]);
    if (found != nullptr) {
      sink += found->itemid;
    }
  }
  double mc1HtMs = calcMs(t0);

  rows.push_back({scale, "MC1_BinarySearch_1000q", mc1NaiveMs, mc1BsMs,
                  calcSpeedUp(mc1NaiveMs, mc1BsMs)});
  rows.push_back({scale, "MC1_HashTable_1000q", mc1NaiveMs, mc1HtMs,
                  calcSpeedUp(mc1NaiveMs, mc1HtMs)});

  ExpiryIndex expiryIndex;
  for (int i = 0; i < (int)data.batches.size(); i++) {
    expiryIndex.insert(data.batches[i]);
  }

  int fromDate = 20261201;
  int toDate = 20270115;

  t0 = chrono::steady_clock::now();
  for (int i = 0; i < 100; i++) {
    DynamicArray<Batch> res =
        naive.filterByExpiryLinear(data.batches, fromDate, toDate);
    sink += (long long)res.size();
  }
  double mc2RangeNaiveMs = calcMs(t0);

  t0 = chrono::steady_clock::now();
  for (int i = 0; i < 100; i++) {
    auto res = expiryIndex.queryRange(fromDate, toDate);
    sink += (long long)res.size();
  }
  double mc2RangeBstMs = calcMs(t0);

  rows.push_back({scale, "MC2_ExpiryIndex_100q", mc2RangeNaiveMs, mc2RangeBstMs,
                  calcSpeedUp(mc2RangeNaiveMs, mc2RangeBstMs)});

  MinHeap<Batch, BatchFefoLess> fefoHeap;
  DynamicArray<Batch> naiveBatches = data.batches;
  for (int i = 0; i < (int)data.batches.size(); i++) {
    if (data.batches[i].allowcount > 0) {
      fefoHeap.push(data.batches[i]);
    }
  }

  t0 = chrono::steady_clock::now();
  for (int step = 0; step < 200; step++) {
    int best = -1;
    for (int i = 0; i < (int)naiveBatches.size(); i++) {
      if (naiveBatches[i].allowcount <= 0)
        continue;
      if (best == -1 ||
          naiveBatches[i].expirydate < naiveBatches[best].expirydate ||
          (naiveBatches[i].expirydate == naiveBatches[best].expirydate &&
           naiveBatches[i].batchid < naiveBatches[best].batchid)) {
        best = i;
      }
    }
    if (best != -1) {
      sink += naiveBatches[best].batchid;
      naiveBatches[best].allowcount = 0;
    }
  }
  double mc2FefoNaiveMs = calcMs(t0);

  t0 = chrono::steady_clock::now();
  for (int step = 0; step < 200 && !fefoHeap.isEmpty(); step++) {
    Batch top = fefoHeap.pop();
    sink += top.batchid;
  }
  double mc2FefoHeapMs = calcMs(t0);

  rows.push_back({scale, "MC2_MinHeap_FEFO_200pop", mc2FefoNaiveMs,
                  mc2FefoHeapMs, calcSpeedUp(mc2FefoNaiveMs, mc2FefoHeapMs)});

  (void)sink;
  return rows;
}

void BenchmarkRunner::runAllAndExport(const string &csvPath) {
  DynamicArray<BenchmarkRow> allRows;
  DynamicArray<BenchmarkRow> r10 = runScale(10000);
  DynamicArray<BenchmarkRow> r100 = runScale(100000);

  for (int i = 0; i < (int)r10.size(); i++) {
    allRows.push_back(r10[i]);
  }
  for (int i = 0; i < (int)r100.size(); i++) {
    allRows.push_back(r100[i]);
  }

  cout << left << setw(8) << "Scale" << setw(26) << "Task" << right << setw(12)
       << "Naive (ms)" << setw(12) << "DSA (ms)" << setw(12) << "SpeedUp\n";
  cout << string(70, '-') << '\n';

  ofstream fout(csvPath);
  fout << "scale,task,naive_ms,dsa_ms,speedup\n";

  cout << fixed << setprecision(3);
  fout << fixed << setprecision(3);

  for (int i = 0; i < (int)allRows.size(); i++) {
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
