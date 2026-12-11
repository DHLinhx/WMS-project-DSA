#ifndef CSV_STORAGE_HPP
#define CSV_STORAGE_HPP

#include <string>
#include <vector>

#include "../core/model/applyorder.hpp"
#include "../core/model/batch.hpp"
#include "../core/model/item.hpp"
#include "../core/model/outorder.hpp"

struct WarehouseData {
  std::vector<Item> items;
  std::vector<Batch> batches;
  std::vector<ApplyOrder> applyOrders;
  std::vector<OutOrder> outOrders;
};

class CsvStorage {
public:
  WarehouseData loadAll(std::string dataDir);
  void saveAll(std::string dataDir, const WarehouseData &data);
};

#endif
