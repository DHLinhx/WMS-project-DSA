#ifndef BENCHMARK_RUNNER_HPP
#define BENCHMARK_RUNNER_HPP

#include <string>
#include <vector>

struct BenchmarkRow {
  int scale;
  std::string task;
  double naiveMs;
  double dsaMs;
  double speedUp;
};

class BenchmarkRunner {
public:
  std::vector<BenchmarkRow> runScale(int scale);
  void runAllAndExport(const std::string &csvPath);
};

#endif
