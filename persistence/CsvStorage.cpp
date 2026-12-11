#include "CsvStorage.hpp"
#include <fstream>
#include <sstream>

// TODO 1: Viết helper parseCsvLine(line) và escapeCsv(field)
// TODO 2: Viết chuyển đổi enum ApplyOrderStatus / OutOrderStatus <-> string
// TODO 3: Viết serialize/parse cho ApplyOrder::items (dạng "itemid:qty;...")
// TODO 4: Cài loadItems, loadBatches, loadOrders và CsvStorage::loadAll
// TODO 5: Cài CsvStorage::saveAll
