#ifndef CSV_STORAGE_HPP
#define CSV_STORAGE_HPP

#include <string>

#include "../core/ds/DynamicArray.hpp"
#include "../core/model/applyorder.hpp"
#include "../core/model/batch.hpp"
#include "../core/model/item.hpp"
#include "../core/model/outorder.hpp"

struct WarehouseData {
  DynamicArray<Item> items;
  DynamicArray<Batch> batches;
  DynamicArray<ApplyOrder> applyOrders;
  DynamicArray<OutOrder> outOrders;
};

class CsvStorage {
public:
  WarehouseData loadAll(const std::string &dataDir);
  void saveAll(const std::string &dataDir, const WarehouseData &data);
};

#endif
