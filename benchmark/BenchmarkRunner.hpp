#ifndef BENCHMARK_RUNNER_HPP
#define BENCHMARK_RUNNER_HPP

#include <string>

#include "../core/ds/DynamicArray.hpp"

struct BenchmarkRow {
  int scale;
  std::string task;
  double naiveMs;
  double dsaMs;
  double speedUp;
};

class BenchmarkRunner {
public:
  DynamicArray<BenchmarkRow> runScale(int scale);
  void runAllAndExport(const std::string &csvPath);
};

#endif
