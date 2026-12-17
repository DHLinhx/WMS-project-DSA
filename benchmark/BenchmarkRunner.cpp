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

// Dat ten ngan gon cho kieu moc thoi gian
using TimePoint = chrono::steady_clock::time_point;

// Bien dung de hung ket qua do, tranh trinh bien dich -O2 bo qua vong lap
static volatile long long gSink = 0;

// Lay thoi diem hien tai
static TimePoint getTime() {
  return chrono::steady_clock::now();
}

// Tinh thoi gian da chay (don vi: mili-giay)
static double getElapsedMs(TimePoint start) {
  TimePoint end = chrono::steady_clock::now();
  return chrono::duration<double, milli>(end - start).count();
}

// Tao 1 dong ket qua benchmark (tu dong tinh he so nhanh hon SpeedUp)
static BenchmarkRow makeRow(int scale, string task, double naiveMs, double dsaMs) {
  BenchmarkRow row;
  row.scale = scale;
  row.task = task;
  row.naiveMs = naiveMs;
  row.dsaMs = dsaMs;
  if (dsaMs <= 0.0001) {
    row.speedUp = naiveMs / 0.0001;
  } else {
    row.speedUp = naiveMs / dsaMs;
  }
  return row;
}

// Tim vi tri lo co han dung som nhat bang cach duyet thuong O(n)
static int findEarliestBatch(const DynamicArray<Batch> &batches) {
  int best = -1;
  for (int i = 0; i < batches.size(); i++) {
    if (batches[i].allowcount <= 0) {
      continue;
    }
    if (best == -1) {
      best = i;
    } else if (batches[i].expirydate < batches[best].expirydate) {
      best = i;
    } else if (batches[i].expirydate == batches[best].expirydate &&
               batches[i].batchid < batches[best].batchid) {
      best = i;
    }
  }
  return best;
}

// Bai 1: Do thoi gian ghi va doc lai toan bo file CSV
static BenchmarkRow benchCsv(int scale, const WarehouseData &data) {
  CsvStorage storage;
  string folder = "build/bench_" + to_string(scale);
  filesystem::create_directories(folder);

  TimePoint start = getTime();
  storage.saveAll(folder, data);
  WarehouseData loaded = storage.loadAll(folder);
  double ms = getElapsedMs(start);

  gSink += loaded.items.size();
  return makeRow(scale, "BulkLoad_CSV", ms, ms);
}

// Bai 2 (MC1): Do 1000 lan tim vat tu theo ID (Naive vs BinarySearch vs HashTable)
static void benchMc1(int scale, const WarehouseData &data,
                     DynamicArray<BenchmarkRow> &rows) {
  NaiveBaseline naive;
  BinarySearch bs;

  // Nap tat ca vat tu vao HashTable
  HashTable<int, Item> ht;
  for (int i = 0; i < data.items.size(); i++) {
    ht.insert(data.items[i].itemid, data.items[i]);
  }

  // Tao 1000 ma ngau nhien (seed = 123) de 3 cach tim chay tren cung du lieu
  mt19937 rng(123);
  DynamicArray<int> queryIds;
  for (int i = 0; i < 1000; i++) {
    int id = 1 + (int)(rng() % scale);
    queryIds.push_back(id);
  }

  // 2a. Tim tuyen tinh O(n)
  TimePoint start = getTime();
  for (int i = 0; i < 1000; i++) {
    gSink += naive.findItemLinear(data.items, queryIds[i]);
  }
  double naiveMs = getElapsedMs(start);

  // 2b. Tim nhi phan O(log n)
  start = getTime();
  for (int i = 0; i < 1000; i++) {
    gSink += bs.findItemById(data.items, queryIds[i]);
  }
  double bsMs = getElapsedMs(start);

  // 2c. Tim bang bam HashTable O(1)
  start = getTime();
  for (int i = 0; i < 1000; i++) {
    Item *found = ht.find(queryIds[i]);
    if (found != nullptr) {
      gSink += found->itemid;
    }
  }
  double htMs = getElapsedMs(start);

  rows.push_back(makeRow(scale, "MC1_BinarySearch_1000q", naiveMs, bsMs));
  rows.push_back(makeRow(scale, "MC1_HashTable_1000q", naiveMs, htMs));
}

// Bai 3 (MC2): Do 100 lan loc lo can han tu 20261201 den 20270115
static BenchmarkRow benchExpiry(int scale, const WarehouseData &data) {
  NaiveBaseline naive;
  ExpiryIndex expiryIndex;
  for (int i = 0; i < data.batches.size(); i++) {
    expiryIndex.insert(data.batches[i]);
  }

  int fromDate = 20261201;
  int toDate = 20270115;

  // 3a. Duyet tung lo O(n)
  TimePoint start = getTime();
  for (int i = 0; i < 100; i++) {
    DynamicArray<Batch> res =
        naive.filterByExpiryLinear(data.batches, fromDate, toDate);
    gSink += res.size();
  }
  double naiveMs = getElapsedMs(start);

  // 3b. Loc theo khoang bang ExpiryIndex O(log n + K)
  start = getTime();
  for (int i = 0; i < 100; i++) {
    auto res = expiryIndex.queryRange(fromDate, toDate);
    gSink += (long long)res.size();
  }
  double bstMs = getElapsedMs(start);

  return makeRow(scale, "MC2_ExpiryIndex_100q", naiveMs, bstMs);
}

// Bai 4 (MC2): Do 200 lan lay lo het han som nhat (FEFO: Naive vs MinHeap)
static BenchmarkRow benchFefo(int scale, const WarehouseData &data) {
  MinHeap<Batch, BatchFefoLess> fefoHeap;
  DynamicArray<Batch> naiveBatches = data.batches;

  for (int i = 0; i < data.batches.size(); i++) {
    if (data.batches[i].allowcount > 0) {
      fefoHeap.push(data.batches[i]);
    }
  }

  // 4a. Quet mang tim lo nho nhat 200 lan: O(n) moi lan
  TimePoint start = getTime();
  for (int step = 0; step < 200; step++) {
    int best = findEarliestBatch(naiveBatches);
    if (best != -1) {
      gSink += naiveBatches[best].batchid;
      naiveBatches[best].allowcount = 0;
    }
  }
  double naiveMs = getElapsedMs(start);

  // 4b. Rut dinh MinHeap 200 lan: O(log n) moi lan
  start = getTime();
  for (int step = 0; step < 200; step++) {
    if (fefoHeap.isEmpty()) {
      break;
    }
    Batch top = fefoHeap.pop();
    gSink += top.batchid;
  }
  double heapMs = getElapsedMs(start);

  return makeRow(scale, "MC2_MinHeap_FEFO_200pop", naiveMs, heapMs);
}

// Chay du 4 bai do tren 1 moc quy mo (10.000 hoac 100.000)
DynamicArray<BenchmarkRow> BenchmarkRunner::runScale(int scale) {
  DataGenerator gen;
  WarehouseData data = gen.generate(scale, 42);

  DynamicArray<BenchmarkRow> rows;
  rows.push_back(benchCsv(scale, data));
  benchMc1(scale, data, rows);
  rows.push_back(benchExpiry(scale, data));
  rows.push_back(benchFefo(scale, data));
  return rows;
}

// Chay ca 2 moc 10k & 100k, in ra man hinh va ghi file CSV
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

  ofstream fout(csvPath);
  fout << "scale,task,naive_ms,dsa_ms,speedup\n";

  cout << fixed << setprecision(3);
  fout << fixed << setprecision(3);
  cout << "Scale\tTask\t\t\tNaive(ms)\tDSA(ms)\tSpeedUp\n";

  for (int i = 0; i < allRows.size(); i++) {
    BenchmarkRow r = allRows[i];
    cout << r.scale << "\t" << r.task << "\t" << r.naiveMs << "\t"
         << r.dsaMs << "\t" << r.speedUp << "x\n";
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
