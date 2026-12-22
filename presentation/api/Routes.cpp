#include "Routes.hpp"

#include <cctype>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>

#include "../../benchmark/BenchmarkRunner.hpp"
#include "../../core/algorithm/sorting.hpp"
#include "JsonSerializer.hpp"

namespace {

bool isAllDigits(const std::string &s) {
  if (s.empty())
    return false;
  for (std::size_t i = 0; i < s.size(); ++i) {
    if (!std::isdigit(static_cast<unsigned char>(s[i])))
      return false;
  }
  return true;
}

bool hasCsvUnsafeChars(const std::string &s,
                       bool forbidColonSemicolon = false) {
  if (s.find(',') != std::string::npos || s.find('\n') != std::string::npos ||
      s.find('\r') != std::string::npos) {
    return true;
  }
  if (forbidColonSemicolon &&
      (s.find(':') != std::string::npos || s.find(';') != std::string::npos)) {
    return true;
  }
  return false;
}

bool isValidDateYyyymmdd(int d) {
  if (d < 20000101 || d > 20991231)
    return false;
  int year = d / 10000;
  int month = (d / 100) % 100;
  int day = d % 100;
  if (month < 1 || month > 12)
    return false;
  static const int kDaysInMonth[12] = {31, 28, 31, 30, 31, 30,
                                       31, 31, 30, 31, 30, 31};
  int maxDay = kDaysInMonth[month - 1];
  bool isLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
  if (month == 2 && isLeap)
    maxDay = 29;
  return day >= 1 && day <= maxDay;
}

std::size_t findJsonKeyValuePos(const std::string &json,
                                const std::string &key) {
  std::string needle = "\"" + key + "\"";
  std::size_t pos = 0;
  bool inString = false;
  while (pos < json.size()) {
    char c = json[pos];
    if (c == '\"') {
      if (!inString && pos + needle.size() <= json.size() &&
          json.compare(pos, needle.size(), needle) == 0) {
        std::size_t after = pos + needle.size();
        while (after < json.size() &&
               std::isspace(static_cast<unsigned char>(json[after]))) {
          ++after;
        }
        if (after < json.size() && json[after] == ':') {
          ++after;
          while (after < json.size() &&
                 std::isspace(static_cast<unsigned char>(json[after]))) {
            ++after;
          }
          return after;
        }
      }
      inString = !inString;
    } else if (inString && c == '\\' && pos + 1 < json.size()) {
      ++pos;
    }
    ++pos;
  }
  return std::string::npos;
}

bool jsonGetString(const std::string &json, const std::string &key,
                   std::string &out) {
  std::size_t pos = findJsonKeyValuePos(json, key);
  if (pos == std::string::npos || pos >= json.size() || json[pos] != '\"') {
    return false;
  }
  ++pos;
  out.clear();
  while (pos < json.size()) {
    char c = json[pos++];
    if (c == '\\' && pos < json.size()) {
      char esc = json[pos++];
      switch (esc) {
      case '\"':
        out += '\"';
        break;
      case '\\':
        out += '\\';
        break;
      case '/':
        out += '/';
        break;
      case 'b':
        out += '\b';
        break;
      case 'f':
        out += '\f';
        break;
      case 'n':
        out += '\n';
        break;
      case 'r':
        out += '\r';
        break;
      case 't':
        out += '\t';
        break;
      default:
        out += esc;
        break;
      }
    } else if (c == '\"') {
      return true;
    } else {
      out += c;
    }
  }
  return false;
}

bool jsonGetLongLong(const std::string &json, const std::string &key,
                     long long &out) {
  std::size_t pos = findJsonKeyValuePos(json, key);
  if (pos == std::string::npos || pos >= json.size())
    return false;
  if (json[pos] == '\"') {
    std::string raw;
    if (!jsonGetString(json, key, raw) || raw.empty())
      return false;
    try {
      out = std::stoll(raw);
      return true;
    } catch (...) {
      return false;
    }
  }
  std::size_t end = pos;
  if (json[end] == '-')
    ++end;
  while (end < json.size() &&
         std::isdigit(static_cast<unsigned char>(json[end]))) {
    ++end;
  }
  if (end == pos || (end == pos + 1 && json[pos] == '-'))
    return false;
  try {
    out = std::stoll(json.substr(pos, end - pos));
    return true;
  } catch (...) {
    return false;
  }
}

bool jsonGetInt(const std::string &json, const std::string &key, int &out) {
  long long v = 0;
  if (!jsonGetLongLong(json, key, v))
    return false;
  if (v < std::numeric_limits<int>::min() ||
      v > std::numeric_limits<int>::max()) {
    return false;
  }
  out = static_cast<int>(v);
  return true;
}

bool jsonHasKey(const std::string &json, const std::string &key) {
  return findJsonKeyValuePos(json, key) != std::string::npos;
}

void jsonParseOrderItems(const std::string &json, ApplyOrder &order) {
  std::size_t pos = findJsonKeyValuePos(json, "items");
  if (pos == std::string::npos || pos >= json.size() || json[pos] != '[')
    return;
  int depth = 0;
  std::size_t objStart = std::string::npos;
  bool inString = false;
  for (std::size_t i = pos; i < json.size(); ++i) {
    char c = json[i];
    if (c == '\"') {
      inString = !inString;
    } else if (inString && c == '\\') {
      ++i;
      continue;
    } else if (!inString) {
      if (c == '[' || c == '{') {
        if (c == '{' && depth == 1)
          objStart = i;
        ++depth;
      } else if (c == '}' || c == ']') {
        --depth;
        if (c == '}' && depth == 1 && objStart != std::string::npos) {
          std::string objStr = json.substr(objStart, i - objStart + 1);
          ApplyOrderItem line;
          if (jsonGetInt(objStr, "itemid", line.itemid) &&
              jsonGetInt(objStr, "requestedcount", line.requestedcount)) {
            order.items.push_back(line);
          }
          objStart = std::string::npos;
        } else if (c == ']' && depth == 0) {
          break;
        }
      }
    }
  }
}

int parseIntOrDefault(const std::string &s, int fallback) {
  if (s.empty())
    return fallback;
  try {
    return std::stoi(s);
  } catch (...) {
    return fallback;
  }
}

struct BenchmarkRowInternal {
  int scale;
  std::string task;
  double naiveMs;
  double dsaMs;
  double speedUp;
};

DynamicArray<BenchmarkRowInternal> readBenchmarkCsv(const std::string &csvPath,
                                                    bool &existsOut) {
  DynamicArray<BenchmarkRowInternal> rows;
  std::ifstream fin(csvPath.c_str());
  if (!fin.is_open()) {
    existsOut = false;
    return rows;
  }
  existsOut = true;
  std::string line;
  std::getline(fin, line);
  while (std::getline(fin, line)) {
    if (line.empty())
      continue;
    if (line.back() == '\r')
      line.pop_back();
    std::istringstream ss(line);
    std::string c0, c1, c2, c3, c4;
    if (!std::getline(ss, c0, ','))
      continue;
    if (!std::getline(ss, c1, ','))
      continue;
    if (!std::getline(ss, c2, ','))
      continue;
    if (!std::getline(ss, c3, ','))
      continue;
    if (!std::getline(ss, c4, ','))
      continue;
    try {
      BenchmarkRowInternal r;
      r.scale = std::stoi(c0);
      r.task = c1;
      r.naiveMs = std::stod(c2);
      r.dsaMs = std::stod(c3);
      r.speedUp = std::stod(c4);
      rows.push_back(r);
    } catch (...) {
      continue;
    }
  }
  return rows;
}

std::string
serializeBenchmarkRows(const DynamicArray<BenchmarkRowInternal> &rows) {
  std::ostringstream oss;
  oss << "[";
  for (int i = 0; i < rows.size(); ++i) {
    if (i > 0)
      oss << ",";
    const BenchmarkRowInternal &r = rows[i];
    oss << "{"
        << "\"scale\":" << r.scale << ","
        << "\"task\":" << JsonSerializer::quote(r.task) << ","
        << "\"naiveMs\":" << JsonSerializer::toJson(r.naiveMs) << ","
        << "\"dsaMs\":" << JsonSerializer::toJson(r.dsaMs) << ","
        << "\"speedup\":" << JsonSerializer::toJson(r.speedUp) << "}";
  }
  oss << "]";
  return oss.str();
}

} // namespace

Routes::Routes(const std::string &dataDir, const std::string &benchmarkCsvPath)
    : dataDir_(dataDir), benchmarkCsvPath_(benchmarkCsvPath),
      inventoryService_(engine_), inboundService_(nullptr), nextItemId_(1001),
      nextBatchId_(2001), nextApplyId_(3001) {}

Routes::~Routes() { clearState(); }

void Routes::clearState() {
  engine_.clear();
  undoStack_.clear();
  undoMirror_.clear();
  stagingUndoMirror_.clear();

  delete inboundService_;
  inboundService_ = nullptr;
}

void Routes::load() {
  clearState();
  inboundService_ = new InboundService();

  WarehouseData raw = storage_.loadAll(dataDir_);
  int maxItem = 1000;
  int maxBatch = 2000;
  int maxApply = 3000;

  for (int i = 0; i < raw.items.size(); ++i) {
    Item it = raw.items[i];
    it.totalcount = 0; // Tinh lai chinh xac tu cac Batch de khong cong doi
    inventoryService_.addItem(it);
    if (it.itemid > maxItem)
      maxItem = it.itemid;
  }

  for (int i = 0; i < raw.batches.size(); ++i) {
    const Batch &b = raw.batches[i];
    engine_.addBatch(b);
    if (b.batchid > maxBatch)
      maxBatch = b.batchid;
  }

  for (int i = 0; i < raw.applyOrders.size(); ++i) {
    const ApplyOrder &ord = raw.applyOrders[i];
    if (ord.applyid > maxApply)
      maxApply = ord.applyid;
    engine_.loadHistoricalOrder(ord);
  }

  nextItemId_ = maxItem + 1;
  nextBatchId_ = maxBatch + 1;
  nextApplyId_ = maxApply + 1;
}

bool Routes::save() {
  WarehouseData out;
  DynamicArray<Item> items = collectAllItems();
  mergeSort(items.data(), items.size(),
            [](const Item &a, const Item &b) { return a.itemid < b.itemid; });
  for (int i = 0; i < items.size(); ++i) {
    out.items.push_back(items[i]);
  }

  DynamicArray<Batch> batches = collectAllBatches();
  mergeSort(batches.data(), batches.size(),
            [](const Batch &a, const Batch &b) { return a.batchid < b.batchid; });
  for (int i = 0; i < batches.size(); ++i) {
    out.batches.push_back(batches[i]);
  }

  DynamicArray<ApplyOrder> allOrders;
  engine_.pendingOrders().forEach(
      [&allOrders](const CancellableQueue<int, ApplyOrder>::Entry &entry) {
        allOrders.push_back(entry.value);
      });
  engine_.doneOrders().foreach(
      [&allOrders](int, const ApplyOrder &o) { allOrders.push_back(o); });

  mergeSort(allOrders.data(), allOrders.size(),
            [](const ApplyOrder &a, const ApplyOrder &b) {
              return a.applyid < b.applyid;
            });
  for (int i = 0; i < allOrders.size(); ++i) {
    out.applyOrders.push_back(allOrders[i]);
  }

  return storage_.saveAll(dataDir_, out);
}

DynamicArray<Item> Routes::collectAllItems() const {
  DynamicArray<Item> res(engine_.itemCount() > 0 ? engine_.itemCount() : 4);
  engine_.items().foreach([&res](int, const Item &it) { res.push_back(it); });
  return res;
}

DynamicArray<Batch> Routes::collectAllBatches() const {
  DynamicArray<Batch> res(engine_.batchCount() > 0 ? engine_.batchCount() : 4);
  engine_.batches().foreach([&res](int, const Batch &b) { res.push_back(b); });
  return res;
}

DynamicArray<OutOrder> Routes::collectAllOutOrders() const {
  int cnt = engine_.outOrders().size();
  DynamicArray<OutOrder> res(cnt > 0 ? cnt : 4);
  engine_.outOrders().foreach(
      [&res](int, const OutOrder &o) { res.push_back(o); });
  mergeSort(res.data(), res.size(),
            [](const OutOrder &a, const OutOrder &b) { return a.outid < b.outid; });
  return res;
}

HttpResponse Routes::jsonResponse(int status, const std::string &body) const {
  return {status, "application/json; charset=utf-8", body};
}

HttpResponse Routes::errorResponse(int status, const std::string &msg) const {
  return jsonResponse(status, "{\"error\":" + JsonSerializer::quote(msg) + "}");
}

HttpResponse Routes::handle(const HttpRequest &req) {
  std::string path = req.path;
  while (path.size() > 1 && path.back() == '/') {
    path.pop_back();
  }

  if (req.method == "GET" && path == "/api/health")
    return handleHealth();
  if (req.method == "GET" && path == "/api/items")
    return handleGetItems(req);
  if (req.method == "GET" && path == "/api/items/prefix")
    return handlePrefixItems(req);
  if (req.method == "GET" && path.rfind("/api/items/", 0) == 0) {
    std::string idStr = path.substr(11);
    if (!isAllDigits(idStr))
      return errorResponse(400, "Ma vat tu khong hop le");
    return handleGetItemById(parseIntOrDefault(idStr, 0));
  }
  if (req.method == "POST" && path == "/api/items")
    return handleCreateItem(req);
  if (req.method == "POST" && path.rfind("/api/items/", 0) == 0) {
    std::string rest = path.substr(11);
    const std::string suffix = "/update";
    if (rest.size() > suffix.size() &&
        rest.compare(rest.size() - suffix.size(), suffix.size(), suffix) == 0) {
      std::string idStr = rest.substr(0, rest.size() - suffix.size());
      if (!isAllDigits(idStr))
        return errorResponse(400, "Ma vat tu khong hop le");
      return handleUpdateItem(parseIntOrDefault(idStr, 0), req);
    }
  }

  if (req.method == "GET" && path == "/api/batches")
    return handleGetBatches(req);
  if (req.method == "POST" && path == "/api/inbound")
    return handleInbound(req);
  if (req.method == "POST" && path == "/api/inbound/undo")
    return handleInboundUndo();
  if (req.method == "GET" && path == "/api/inbound/stack")
    return handleInboundStack();
  if (req.method == "GET" && path == "/api/inbound/cart")
    return handleGetInboundCart();
  if (req.method == "POST" && path == "/api/inbound/stage")
    return handleStageAddBatch(req);
  if (req.method == "POST" && path == "/api/inbound/stage/undo")
    return handleStageUndo();
  if (req.method == "POST" && path == "/api/inbound/commit")
    return handleCommitInbound();
  if (req.method == "POST" && path.rfind("/api/inbound/stage/", 0) == 0) {
    std::string rest = path.substr(19);
    const std::string suffix = "/remove";
    if (rest.size() > suffix.size() &&
        rest.compare(rest.size() - suffix.size(), suffix.size(), suffix) == 0) {
      std::string idStr = rest.substr(0, rest.size() - suffix.size());
      if (!isAllDigits(idStr))
        return errorResponse(400, "Ma lo khong hop le");
      return handleStageRemoveBatch(parseIntOrDefault(idStr, 0));
    }
  }

  if (req.method == "GET" && path == "/api/orders")
    return handleGetOrders();
  if (req.method == "POST" && path == "/api/orders")
    return handleCreateOrder(req);
  if (req.method == "POST" && path == "/api/orders/dispatch")
    return handleDispatchOrder(req);
  if (req.method == "POST" && path.rfind("/api/orders/", 0) == 0) {
    std::string rest = path.substr(12);
    const std::string suffix = "/cancel";
    if (rest.size() > suffix.size() &&
        rest.compare(rest.size() - suffix.size(), suffix.size(), suffix) == 0) {
      std::string idStr = rest.substr(0, rest.size() - suffix.size());
      if (!isAllDigits(idStr))
        return errorResponse(400, "Ma don khong hop le");
      return handleCancelOrder(parseIntOrDefault(idStr, 0));
    }
  }

  if (req.method == "GET" && path == "/api/alerts")
    return handleAlerts(req);
  if (req.method == "GET" && path == "/api/viz")
    return handleViz(req);
  if (req.method == "GET" && path == "/api/benchmark")
    return handleGetBenchmark();
  if (req.method == "POST" && path == "/api/benchmark/run")
    return handleRunBenchmark();
  if (req.method == "POST" && path == "/api/selftest")
    return handleSelfTest();
  if (req.method == "POST" && path == "/api/save")
    return handleSave();
  if (req.method == "POST" && path == "/api/reset")
    return handleReset();

  return errorResponse(404, "Endpoint khong ton tai: " + path);
}

HttpResponse Routes::handleHealth() const {
  std::ostringstream oss;
  oss << "{"
      << "\"status\":\"ok\","
      << "\"itemCount\":" << engine_.itemCount() << ","
      << "\"batchCount\":" << engine_.batchCount() << ","
      << "\"pendingCount\":" << engine_.pendingOrderCount() << ","
      << "\"undoCount\":" << undoStack_.size() << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleGetItems(const HttpRequest &req) const {
  std::string sortMode = req.getQueryParam("sort");
  if (sortMode.empty())
    sortMode = "id";

  DynamicArray<Item> items = collectAllItems();
  if (sortMode == "lowstock") {
    mergeSort(items.data(), items.size(), ItemLowStockLess());
  } else if (sortMode == "price") {
    mergeSort(items.data(), items.size(), [](const Item &a, const Item &b) {
      if (a.price != b.price)
        return a.price > b.price;
      return a.itemid < b.itemid;
    });
  } else if (sortMode == "stock") {
    mergeSort(items.data(), items.size(), [](const Item &a, const Item &b) {
      if (a.totalcount != b.totalcount)
        return a.totalcount < b.totalcount;
      return a.itemid < b.itemid;
    });
  } else {
    sortMode = "id";
    mergeSort(items.data(), items.size(),
              [](const Item &a, const Item &b) { return a.itemid < b.itemid; });
  }

  std::ostringstream oss;
  oss << "{"
      << "\"sort\":" << JsonSerializer::quote(sortMode) << ","
      << "\"count\":" << items.size() << ","
      << "\"items\":" << JsonSerializer::toJsonArray(items) << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handlePrefixItems(const HttpRequest &req) const {
  std::string query = req.getQueryParam("q");
  DynamicArray<Item> matched;

  if (query.empty()) {
    matched = collectAllItems();
  } else if (isAllDigits(query)) {
    DynamicArray<Item> all = collectAllItems();
    for (int i = 0; i < all.size(); ++i) {
      std::string idStr = std::to_string(all[i].itemid);
      if (idStr.rfind(query, 0) == 0) {
        matched.push_back(all[i]);
      }
    }
  } else {
    matched = inventoryService_.searchByPrefix(query);
  }

  mergeSort(matched.data(), matched.size(),
            [](const Item &a, const Item &b) { return a.itemid < b.itemid; });

  std::ostringstream oss;
  oss << "{"
      << "\"query\":" << JsonSerializer::quote(query) << ","
      << "\"matchMode\":\"trie-prefix\","
      << "\"count\":" << matched.size() << ","
      << "\"items\":" << JsonSerializer::toJsonArray(matched) << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleGetItemById(int itemId) const {
  const Item *hashFound = inventoryService_.findById(itemId);
  DynamicArray<Item> sorted = collectAllItems();
  mergeSort(sorted.data(), sorted.size(),
            [](const Item &a, const Item &b) { return a.itemid < b.itemid; });
  int binaryIdx = binarySearch_.findItemById(sorted, itemId);

  if (hashFound == nullptr) {
    return errorResponse(404, "Khong tim thay vat tu itemid=" +
                                  std::to_string(itemId));
  }

  DynamicArray<Batch> itemBatches;
  engine_.batches().foreach([&itemBatches, itemId](int, const Batch &b) {
    if (b.itemid == itemId) {
      itemBatches.push_back(b);
    }
  });
  mergeSort(itemBatches.data(), itemBatches.size(), BatchFefoLess());

  DynamicArray<Batch> heapOrder;
  const BatchMinHeap *hp = engine_.findFefoHeap(itemId);
  if (hp != nullptr) {
    for (std::size_t i = 0; i < hp->size(); ++i) {
      heapOrder.push_back(*(hp->at(i)));
    }
  }

  std::ostringstream oss;
  oss << "{"
      << "\"item\":" << JsonSerializer::toJson(*hashFound) << ","
      << "\"batches\":" << JsonSerializer::toJsonArray(itemBatches) << ","
      << "\"heapOrder\":" << JsonSerializer::toJsonArray(heapOrder) << ","
      << "\"lookup\":{"
      << "\"hashFound\":" << JsonSerializer::toJson(hashFound != nullptr) << ","
      << "\"binaryIndex\":" << binaryIdx << ","
      << "\"hashComplexity\":\"O(1) trung binh\","
      << "\"binaryComplexity\":\"O(log n)\""
      << "}"
      << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleCreateItem(const HttpRequest &req) {
  Item item;
  int reqId = 0;
  if (jsonHasKey(req.body, "itemid") && !jsonGetInt(req.body, "itemid", reqId)) {
    return errorResponse(400, "Ma vat tu (itemid) vuot pham vi so nguyen");
  }
  item.itemid = (reqId > 0) ? reqId : nextItemId_;

  if (!jsonGetString(req.body, "itemname", item.itemname) ||
      item.itemname.empty()) {
    return errorResponse(400, "Ten vat tu (itemname) khong duoc de trong");
  }
  jsonGetString(req.body, "category", item.category);
  if (item.category.empty())
    item.category = "Vat tu";
  jsonGetString(req.body, "unit", item.unit);
  if (item.unit.empty())
    item.unit = "Hop";

  if (hasCsvUnsafeChars(item.itemname) || hasCsvUnsafeChars(item.category) ||
      hasCsvUnsafeChars(item.unit)) {
    return errorResponse(
        400, "Du lieu chuoi khong duoc chua dau phay hoac xuong dong");
  }

  if (jsonHasKey(req.body, "price") && !jsonGetLongLong(req.body, "price", item.price)) {
    return errorResponse(400, "Don gia (price) khong hop le");
  }
  if (jsonHasKey(req.body, "remindthreshold") &&
      !jsonGetInt(req.body, "remindthreshold", item.remindthreshold)) {
    return errorResponse(400, "Nguong canh bao vuot pham vi so nguyen");
  }
  item.totalcount = 0;

  if (item.price < 0 || item.remindthreshold < 0) {
    return errorResponse(400, "Gia va nguong canh bao phai >= 0");
  }
  if (inventoryService_.findById(item.itemid) != nullptr) {
    return errorResponse(400, "Ma vat tu (itemid) da ton tai: " +
                                  std::to_string(item.itemid));
  }

  if (!inventoryService_.addItem(item)) {
    return errorResponse(400, "Khong the them vat tu vao InventoryService");
  }
  if (item.itemid >= nextItemId_) {
    nextItemId_ = item.itemid + 1;
  }

  const Item *saved = inventoryService_.findById(item.itemid);
  return jsonResponse(
      201, "{\"item\":" + JsonSerializer::toJson(saved ? *saved : item) + "}");
}

HttpResponse Routes::handleUpdateItem(int itemId, const HttpRequest &req) {
  const Item *cur = inventoryService_.findById(itemId);
  if (cur == nullptr) {
    return errorResponse(
        404, "Khong tim thay vat tu itemid=" + std::to_string(itemId));
  }

  Item updated = *cur;
  jsonGetString(req.body, "itemname", updated.itemname);
  jsonGetString(req.body, "category", updated.category);
  jsonGetString(req.body, "unit", updated.unit);
  if (jsonHasKey(req.body, "price") && !jsonGetLongLong(req.body, "price", updated.price)) {
    return errorResponse(400, "Don gia (price) khong hop le");
  }
  if (jsonHasKey(req.body, "remindthreshold") &&
      !jsonGetInt(req.body, "remindthreshold", updated.remindthreshold)) {
    return errorResponse(400, "Nguong canh bao vuot pham vi so nguyen");
  }

  if (updated.itemname.empty()) {
    return errorResponse(400, "Ten vat tu (itemname) khong duoc de trong");
  }
  if (hasCsvUnsafeChars(updated.itemname) ||
      hasCsvUnsafeChars(updated.category) || hasCsvUnsafeChars(updated.unit)) {
    return errorResponse(
        400, "Du lieu chuoi khong duoc chua dau phay hoac xuong dong");
  }
  if (updated.price < 0 || updated.remindthreshold < 0) {
    return errorResponse(400, "Gia va nguong canh bao phai >= 0");
  }
  if (updated.category.empty())
    updated.category = "Vat tu";
  if (updated.unit.empty())
    updated.unit = "Hop";

  if (!inventoryService_.updateItem(updated)) {
    return errorResponse(400, "Khong the cap nhat vat tu itemid=" +
                                  std::to_string(itemId));
  }
  const Item *saved = inventoryService_.findById(itemId);
  return jsonResponse(
      200,
      "{\"item\":" + JsonSerializer::toJson(saved ? *saved : updated) + "}");
}

HttpResponse Routes::handleGetBatches(const HttpRequest &req) const {
  std::string itemFilterStr = req.getQueryParam("itemid");
  int filterItemId =
      itemFilterStr.empty() ? 0 : parseIntOrDefault(itemFilterStr, -1);

  DynamicArray<Batch> result;
  engine_.batches().foreach([&result, filterItemId](int, const Batch &b) {
    if (filterItemId <= 0 || b.itemid == filterItemId) {
      result.push_back(b);
    }
  });
  mergeSort(result.data(), result.size(), BatchFefoLess());

  std::ostringstream oss;
  oss << "{\"count\":" << result.size()
      << ",\"batches\":" << JsonSerializer::toJsonArray(result) << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleInbound(const HttpRequest &req) {
  int itemId = 0;
  int reqBatchId = 0;
  int expiryDate = 0;
  int qty = 0;
  std::string slot;

  int batchId = 0;
  if (jsonHasKey(req.body, "batchid") && !jsonGetInt(req.body, "batchid", reqBatchId)) {
    return errorResponse(400, "Ma lo (batchid) vuot pham vi so nguyen");
  }
  if (!jsonGetInt(req.body, "itemid", itemId)) {
    return errorResponse(400, "Thieu ma vat tu (itemid)");
  }
  if (inventoryService_.findById(itemId) == nullptr) {
    return errorResponse(404, "Khong tim thay vat tu itemid=" +
                                  std::to_string(itemId));
  }
  if (!jsonGetString(req.body, "slot", slot) || slot.empty()) {
    return errorResponse(400, "Vi tri ke (slot) khong duoc de trong");
  }
  if (hasCsvUnsafeChars(slot, true)) {
    return errorResponse(400,
                         "Vi tri ke khong duoc chua ky tu dac biet (, : ;)");
  }
  if (!jsonGetInt(req.body, "expirydate", expiryDate) ||
      !isValidDateYyyymmdd(expiryDate)) {
    return errorResponse(400,
                         "Han su dung phai theo dinh dang YYYYMMDD hop le");
  }
  if (!jsonGetInt(req.body, "initialcount", qty) || qty <= 0) {
    return errorResponse(400, "So luong nhap (initialcount) phai > 0");
  }

  batchId = (reqBatchId > 0) ? reqBatchId : nextBatchId_;
  if (engine_.findBatch(batchId) != nullptr) {
    return errorResponse(400, "Ma lo (batchid) da ton tai: " +
                                  std::to_string(batchId));
  }

  Batch b{batchId, itemId, slot, expiryDate, qty, qty};
  if (!engine_.addBatch(b)) {
    return errorResponse(400, "Khong the nhap lo vao WarehouseEngine");
  }
  if (batchId >= nextBatchId_) {
    nextBatchId_ = batchId + 1;
  }

  OrderAction action{OrderActionType::add, b};
  undoStack_.push(action);
  undoMirror_.push_back(action);

  const Item *item = inventoryService_.findById(itemId);
  std::ostringstream oss;
  oss << "{"
      << "\"batch\":" << JsonSerializer::toJson(b) << ","
      << "\"item\":" << JsonSerializer::toJson(*item) << ","
      << "\"undoDepth\":" << undoStack_.size() << "}";
  return jsonResponse(201, oss.str());
}

HttpResponse Routes::handleInboundUndo() {
  if (undoStack_.isEmpty()) {
    return errorResponse(
        400, "Stack Undo dang rong, khong co lo nhap nao de hoan tac");
  }

  const OrderAction &topAct = undoStack_.peek();
  if (topAct.type == OrderActionType::add) {
    const Batch *liveBatch = engine_.findBatch(topAct.batch.batchid);
    if (liveBatch != nullptr && liveBatch->allowcount < liveBatch->initialcount) {
      return errorResponse(
          400, "Lo #" + std::to_string(liveBatch->batchid) +
                   " da duoc xuat kho mot phan, khong the thu hoi");
    }
  }

  OrderAction act = undoStack_.pop();
  if (!undoMirror_.empty())
    undoMirror_.pop_back();

  if (act.type == OrderActionType::add &&
      engine_.findBatch(act.batch.batchid) != nullptr) {
    engine_.removeBatch(act.batch.batchid);
  }

  const Item *updatedItem = inventoryService_.findById(act.batch.itemid);
  std::ostringstream oss;
  oss << "{"
      << "\"undone\":" << JsonSerializer::toJson(act) << ","
      << "\"undoDepth\":" << undoStack_.size();
  if (updatedItem != nullptr) {
    oss << ",\"item\":" << JsonSerializer::toJson(*updatedItem);
  }
  oss << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleInboundStack() const {
  DynamicArray<OrderAction> topFirst;
  for (int i = undoMirror_.size() - 1; i >= 0; --i) {
    topFirst.push_back(undoMirror_[i]);
  }
  std::ostringstream oss;
  oss << "{"
      << "\"size\":" << undoStack_.size() << ","
      << "\"actions\":" << JsonSerializer::toJsonArray(topFirst) << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleGetInboundCart() const {
  DynamicArray<Batch> staged =
      inboundService_ ? inboundService_->getStagingBatches()
                      : DynamicArray<Batch>();
  DynamicArray<OrderAction> stagingTopFirst;
  for (int i = stagingUndoMirror_.size() - 1; i >= 0; --i) {
    stagingTopFirst.push_back(stagingUndoMirror_[i]);
  }
  DynamicArray<OrderAction> committedTopFirst;
  for (int i = undoMirror_.size() - 1; i >= 0; --i) {
    committedTopFirst.push_back(undoMirror_[i]);
  }

  std::ostringstream oss;
  oss << "{"
      << "\"stagingCount\":" << staged.size() << ","
      << "\"undoCount\":" << (inboundService_ ? inboundService_->undoCount() : 0)
      << ","
      << "\"stagingBatches\":" << JsonSerializer::toJsonArray(staged) << ","
      << "\"undoActions\":" << JsonSerializer::toJsonArray(stagingTopFirst)
      << ","
      << "\"committedUndoCount\":" << undoStack_.size() << ","
      << "\"committedActions\":"
      << JsonSerializer::toJsonArray(committedTopFirst) << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleStageAddBatch(const HttpRequest &req) {
  if (inboundService_ == nullptr) {
    return errorResponse(500, "InboundService chua khoi tao");
  }
  int itemId = 0;
  int reqBatchId = 0;
  int batchId = 0;
  int expiryDate = 0;
  int qty = 0;
  std::string slot;

  if (jsonHasKey(req.body, "batchid") && !jsonGetInt(req.body, "batchid", reqBatchId)) {
    return errorResponse(400, "Ma lo (batchid) vuot pham vi so nguyen");
  }
  if (!jsonGetInt(req.body, "itemid", itemId) ||
      inventoryService_.findById(itemId) == nullptr) {
    return errorResponse(
        404, "Khong tim thay vat tu itemid=" + std::to_string(itemId));
  }
  if (!jsonGetString(req.body, "slot", slot) || slot.empty()) {
    return errorResponse(400, "Vi tri ke (slot) khong duoc de trong");
  }
  if (hasCsvUnsafeChars(slot, true)) {
    return errorResponse(
        400, "Vi tri ke khong duoc chua ky tu dac biet (, : ;)");
  }
  if (!jsonGetInt(req.body, "expirydate", expiryDate) ||
      !isValidDateYyyymmdd(expiryDate)) {
    return errorResponse(400,
                         "Han su dung phai theo dinh dang YYYYMMDD hop le");
  }
  if (!jsonGetInt(req.body, "initialcount", qty) || qty <= 0) {
    return errorResponse(400, "So luong nhap phai > 0");
  }

  batchId = (reqBatchId > 0) ? reqBatchId : nextBatchId_;
  if (engine_.findBatch(batchId) != nullptr) {
    return errorResponse(400, "Ma lo (batchid) da ton tai trong kho: " +
                                  std::to_string(batchId));
  }

  Batch b{batchId, itemId, slot, expiryDate, qty, qty};
  if (!inboundService_->stageAddBatch(b)) {
    return errorResponse(
        400, "Khong the them lo vao gio nhap (co the trung ma lo trong gio)");
  }
  if (batchId >= nextBatchId_) {
    nextBatchId_ = batchId + 1;
  }
  stagingUndoMirror_.push_back(OrderAction{OrderActionType::add, b});

  std::ostringstream oss;
  oss << "{"
      << "\"staged\":" << JsonSerializer::toJson(b) << ","
      << "\"stagingCount\":" << inboundService_->stagingCount() << ","
      << "\"undoCount\":" << inboundService_->undoCount() << "}";
  return jsonResponse(201, oss.str());
}

HttpResponse Routes::handleStageRemoveBatch(int batchId) {
  if (inboundService_ == nullptr) {
    return errorResponse(500, "InboundService chua khoi tao");
  }
  DynamicArray<Batch> staged = inboundService_->getStagingBatches();
  Batch target;
  bool found = false;
  for (int i = 0; i < staged.size(); ++i) {
    if (staged[i].batchid == batchId) {
      target = staged[i];
      found = true;
      break;
    }
  }
  if (!found || !inboundService_->stageRemoveBatch(batchId)) {
    return errorResponse(404, "Khong tim thay lo #" + std::to_string(batchId) +
                                  " trong gio nhap");
  }
  stagingUndoMirror_.push_back(OrderAction{OrderActionType::remove, target});

  std::ostringstream oss;
  oss << "{"
      << "\"removed\":" << JsonSerializer::toJson(target) << ","
      << "\"stagingCount\":" << inboundService_->stagingCount() << ","
      << "\"undoCount\":" << inboundService_->undoCount() << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleStageUndo() {
  if (inboundService_ == nullptr || !inboundService_->canUndo()) {
    return errorResponse(400, "Stack Undo cua gio nhap dang rong");
  }
  OrderAction undone;
  if (!inboundService_->undo(&undone)) {
    return errorResponse(400, "Khong the hoan tac thao tac trong gio nhap");
  }
  if (!stagingUndoMirror_.empty()) {
    stagingUndoMirror_.pop_back();
  }

  std::ostringstream oss;
  oss << "{"
      << "\"undone\":" << JsonSerializer::toJson(undone) << ","
      << "\"stagingCount\":" << inboundService_->stagingCount() << ","
      << "\"undoCount\":" << inboundService_->undoCount() << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleCommitInbound() {
  if (inboundService_ == nullptr) {
    return errorResponse(500, "InboundService chua khoi tao");
  }
  InboundCommitResult res = inboundService_->commitInbound(
      [this](const Batch &b) {
        return inventoryService_.findById(b.itemid) != nullptr &&
               engine_.findBatch(b.batchid) == nullptr;
      },
      [this](const Batch &b) {
        if (engine_.addBatch(b)) {
          OrderAction act{OrderActionType::add, b};
          undoStack_.push(act);
          undoMirror_.push_back(act);
        }
      });

  if (!res.success) {
    return errorResponse(400, res.message);
  }
  stagingUndoMirror_.clear();

  std::ostringstream oss;
  oss << "{"
      << "\"success\":true,"
      << "\"committedCount\":" << res.committedCount << ","
      << "\"committedBatches\":"
      << JsonSerializer::toJsonArray(res.committedBatches) << ","
      << "\"committedUndoCount\":" << undoStack_.size() << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleGetOrders() const {
  DynamicArray<ApplyOrder> allProcessed;
  engine_.doneOrders().foreach(
      [&allProcessed](int, const ApplyOrder &o) { allProcessed.push_back(o); });
  mergeSort(allProcessed.data(), allProcessed.size(),
            [](const ApplyOrder &a, const ApplyOrder &b) {
              return a.applyid < b.applyid;
            });

  DynamicArray<OutOrder> allOutOrders = collectAllOutOrders();

  std::ostringstream oss;
  oss << "{"
      << "\"pendingQueue\":" << JsonSerializer::toJson(engine_.pendingOrders())
      << ","
      << "\"processedOrders\":" << JsonSerializer::toJsonArray(allProcessed)
      << ","
      << "\"outOrders\":" << JsonSerializer::toJsonArray(allOutOrders)
      << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleCreateOrder(const HttpRequest &req) {
  ApplyOrder order;
  int reqApplyId = 0;
  if (jsonHasKey(req.body, "applyid") && !jsonGetInt(req.body, "applyid", reqApplyId)) {
    return errorResponse(400, "Ma don (applyid) vuot pham vi so nguyen");
  }
  order.applyid = (reqApplyId > 0) ? reqApplyId : nextApplyId_;

  if (!jsonGetString(req.body, "requesterid", order.requesterid) ||
      order.requesterid.empty()) {
    return errorResponse(400,
                         "Don vi yeu cau (requesterid) khong duoc de trong");
  }
  if (hasCsvUnsafeChars(order.requesterid, true)) {
    return errorResponse(
        400, "Don vi yeu cau khong duoc chua ky tu dac biet (, : ;)");
  }

  jsonGetString(req.body, "createdat", order.createdat);
  if (order.createdat.empty())
    order.createdat = "2026-12-15";
  if (hasCsvUnsafeChars(order.createdat, true)) {
    return errorResponse(400, "Ngay tao don khong hop le");
  }

  jsonParseOrderItems(req.body, order);
  if (order.items.empty()) {
    return errorResponse(400, "Don xuat phai co it nhat 1 dong vat tu hop le");
  }

  for (int i = 0; i < order.items.size(); ++i) {
    const ApplyOrderItem &line = order.items[i];
    if (inventoryService_.findById(line.itemid) == nullptr) {
      return errorResponse(404, "Khong tim thay vat tu itemid=" +
                                    std::to_string(line.itemid));
    }
    if (line.requestedcount <= 0) {
      return errorResponse(400, "So luong yeu cau phai > 0");
    }
  }

  if (engine_.pendingOrders().contains(order.applyid) ||
      engine_.doneOrders().contains(order.applyid)) {
    return errorResponse(400, "Ma don (applyid) da ton tai trong he thong");
  }

  if (!engine_.submitOrder(order)) {
    return errorResponse(400, "Khong the them don vao WarehouseEngine");
  }

  if (order.applyid >= nextApplyId_) {
    nextApplyId_ = order.applyid + 1;
  }

  order.status = ApplyOrderStatus::pending;
  std::ostringstream oss;
  oss << "{"
      << "\"order\":" << JsonSerializer::toJson(order) << ","
      << "\"pendingCount\":" << engine_.pendingOrderCount() << "}";
  return jsonResponse(201, oss.str());
}

HttpResponse Routes::handleCancelOrder(int applyId) {
  if (!engine_.cancelOrder(applyId)) {
    return errorResponse(404, "Khong tim thay don cho duyet applyid=" +
                                  std::to_string(applyId));
  }
  std::ostringstream oss;
  oss << "{"
      << "\"cancelled\":true,"
      << "\"applyid\":" << applyId << ","
      << "\"pendingCount\":" << engine_.pendingOrderCount() << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleDispatchOrder(const HttpRequest &req) {
  if (engine_.pendingOrderCount() == 0) {
    return errorResponse(400, "Hang doi cho duyet dang rong");
  }

  int outDate = 20261215;
  if (jsonHasKey(req.body, "outdate") && !jsonGetInt(req.body, "outdate", outDate)) {
    return errorResponse(400, "Ngay xuat (outdate) khong hop le");
  }
  if (!isValidDateYyyymmdd(outDate)) {
    return errorResponse(400, "Ngay xuat (outdate) phai co dang YYYYMMDD hop le");
  }

  int headApplyId = engine_.pendingOrders().peek().applyid;
  OutOrder outOrder;
  bool ok = engine_.dispatchNextOrder(outDate, outOrder);

  const ApplyOrder *processed = engine_.doneOrders().find(headApplyId);
  ApplyOrder applyResult = (processed != nullptr) ? *processed : ApplyOrder{};
  std::string message = ok ? "OK"
                           : ("Khong du ton kho kha dung cho don #" +
                              std::to_string(headApplyId));

  std::ostringstream oss;
  oss << "{"
      << "\"success\":" << JsonSerializer::toJson(ok) << ","
      << "\"message\":" << JsonSerializer::quote(message) << ","
      << "\"applyOrder\":" << JsonSerializer::toJson(applyResult) << ","
      << "\"outOrder\":" << JsonSerializer::toJson(outOrder) << ","
      << "\"pendingCount\":" << engine_.pendingOrderCount() << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleAlerts(const HttpRequest &req) const {
  int fromDate = parseIntOrDefault(req.getQueryParam("from"), 20261201);
  int toDate = parseIntOrDefault(req.getQueryParam("to"), 20270131);
  int onlyAvail = parseIntOrDefault(req.getQueryParam("onlyAvailable"), 1);
  int today = parseIntOrDefault(req.getQueryParam("today"), 20261215);
  int topK = parseIntOrDefault(req.getQueryParam("topK"), 10);
  if (topK <= 0)
    topK = 10;

  if (fromDate > toDate) {
    return errorResponse(
        400, "Ngay bat dau (from) khong duoc lon hon ngay ket thuc (to)");
  }

  DynamicArray<Item> all = collectAllItems();
  ExpiryAlertSummary summary = expiryAlertService_.buildSummary(
      engine_.expiryIndex(), all, today, fromDate, toDate, topK,
      onlyAvail != 0);

  std::ostringstream oss;
  oss << "{"
      << "\"from\":" << fromDate << ","
      << "\"to\":" << toDate << ","
      << "\"today\":" << today << ","
      << "\"topK\":" << topK << ","
      << "\"onlyAvailable\":" << JsonSerializer::toJson(onlyAvail != 0) << ","
      << "\"expiredBatches\":"
      << JsonSerializer::toJsonArray(summary.expiredBatches) << ","
      << "\"expiringBatches\":"
      << JsonSerializer::toJsonArray(summary.expiringBatches) << ","
      << "\"lowStockItems\":"
      << JsonSerializer::toJsonArray(summary.lowStockItems) << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleViz(const HttpRequest &req) const {
  DynamicArray<Item> allItems = collectAllItems();
  mergeSort(allItems.data(), allItems.size(),
            [](const Item &a, const Item &b) { return a.itemid < b.itemid; });

  int defaultItemId = (allItems.size() > 0) ? allItems[0].itemid : 1001;
  int selectedItemId =
      parseIntOrDefault(req.getQueryParam("itemid"), defaultItemId);
  const Item *selItem = inventoryService_.findById(selectedItemId);
  if (selItem == nullptr && allItems.size() > 0) {
    selectedItemId = allItems[0].itemid;
    selItem = inventoryService_.findById(selectedItemId);
  }

  long long totalUnits = 0;
  int lowStockCount = 0;
  for (int i = 0; i < allItems.size(); ++i) {
    totalUnits += allItems[i].totalcount;
    if (allItems[i].isLowStock())
      ++lowStockCount;
  }

  const BatchMinHeap *heap = engine_.findFefoHeap(selectedItemId);

  DynamicArray<OrderAction> topFirst;
  for (int i = undoMirror_.size() - 1; i >= 0; --i) {
    topFirst.push_back(undoMirror_[i]);
  }

  std::ostringstream oss;
  oss << "{"
      << "\"summary\":{"
      << "\"itemCount\":" << engine_.itemCount() << ","
      << "\"batchCount\":" << engine_.batchCount() << ","
      << "\"totalUnits\":" << totalUnits << ","
      << "\"lowStockCount\":" << lowStockCount << ","
      << "\"pendingCount\":" << engine_.pendingOrderCount() << ","
      << "\"undoCount\":" << undoStack_.size() << ","
      << "\"stagingCount\":"
      << (inboundService_ ? inboundService_->stagingCount() : 0) << ","
      << "\"stagingUndoCount\":"
      << (inboundService_ ? inboundService_->undoCount() : 0) << ","
      << "\"outOrderCount\":" << engine_.outOrders().size() << "},"
      << "\"hashTable\":{"
      << "\"size\":" << engine_.items().size() << ","
      << "\"bucketCount\":" << engine_.items().bucketcount() << ","
      << "\"loadFactor\":" << JsonSerializer::toJson(engine_.items().loadfactor())
      << "},"
      << "\"minHeap\":{"
      << "\"itemid\":" << selectedItemId << ","
      << "\"itemname\":"
      << JsonSerializer::quote(selItem ? selItem->itemname : "") << ","
      << "\"size\":" << (heap ? heap->size() : 0) << ","
      << "\"capacity\":" << (heap ? heap->capacity() : 0) << ","
      << "\"isValidHeap\":"
      << JsonSerializer::toJson(heap ? heap->isValidHeap() : true) << ","
      << "\"nodes\":[";

  if (heap != nullptr) {
    std::size_t sz = heap->size();
    for (std::size_t i = 0; i < sz; ++i) {
      const Batch *b = heap->at(i);
      long long parentIdx = (i == 0) ? -1 : static_cast<long long>((i - 1) / 2);
      long long leftIdx =
          (2 * i + 1 < sz) ? static_cast<long long>(2 * i + 1) : -1;
      long long rightIdx =
          (2 * i + 2 < sz) ? static_cast<long long>(2 * i + 2) : -1;
      if (i > 0)
        oss << ",";
      oss << "{"
          << "\"index\":" << i << ","
          << "\"batchid\":" << b->batchid << ","
          << "\"expirydate\":" << b->expirydate << ","
          << "\"allowcount\":" << b->allowcount << ","
          << "\"initialcount\":" << b->initialcount << ","
          << "\"slot\":" << JsonSerializer::quote(b->slot) << ","
          << "\"parentIndex\":" << parentIdx << ","
          << "\"leftIndex\":" << leftIdx << ","
          << "\"rightIndex\":" << rightIdx << "}";
    }
  }

  oss << "]},"
      << "\"cancellableQueue\":"
      << JsonSerializer::toJson(engine_.pendingOrders()) << ","
      << "\"undoStack\":{"
      << "\"size\":" << undoStack_.size() << ","
      << "\"actions\":" << JsonSerializer::toJsonArray(topFirst) << "},"
      << "\"expiryIndex\":{"
      << "\"size\":" << engine_.expiryIndex().size() << "},"
      << "\"trie\":{"
      << "\"size\":" << engine_.nameTrie().size() << ","
      << "\"nodeCount\":" << engine_.nameTrie().nodeCount() << "}"
      << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleGetBenchmark() const {
  bool exists = false;
  DynamicArray<BenchmarkRowInternal> rows =
      readBenchmarkCsv(benchmarkCsvPath_, exists);
  std::ostringstream oss;
  oss << "{"
      << "\"exists\":" << JsonSerializer::toJson(exists) << ","
      << "\"csvPath\":" << JsonSerializer::quote(benchmarkCsvPath_) << ","
      << "\"rows\":" << serializeBenchmarkRows(rows) << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleRunBenchmark() const {
  std::filesystem::path p(benchmarkCsvPath_);
  if (p.has_parent_path()) {
    std::filesystem::create_directories(p.parent_path());
  }
  BenchmarkRunner runner;
  runner.runAllAndExport(benchmarkCsvPath_);

  bool exists = false;
  DynamicArray<BenchmarkRowInternal> rows =
      readBenchmarkCsv(benchmarkCsvPath_, exists);
  std::ostringstream oss;
  oss << "{"
      << "\"exists\":" << JsonSerializer::toJson(exists) << ","
      << "\"ranLive\":true,"
      << "\"rows\":" << serializeBenchmarkRows(rows) << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleSave() {
  if (!save()) {
    return errorResponse(
        500, "Khong the ghi du lieu ra thu muc CSV (file co the dang bi khoa): " +
                 dataDir_);
  }
  std::ostringstream oss;
  oss << "{"
      << "\"saved\":true,"
      << "\"dataDir\":" << JsonSerializer::quote(dataDir_) << ","
      << "\"itemCount\":" << engine_.itemCount() << ","
      << "\"batchCount\":" << engine_.batchCount() << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleReset() {
  load();
  std::ostringstream oss;
  oss << "{"
      << "\"reset\":true,"
      << "\"itemCount\":" << engine_.itemCount() << ","
      << "\"batchCount\":" << engine_.batchCount() << ","
      << "\"pendingCount\":" << engine_.pendingOrderCount() << "}";
  return jsonResponse(200, oss.str());
}

HttpResponse Routes::handleSelfTest() const {
  bool t0 = false;
  std::string d0;
  try {
    DynamicArray<int> arr;
    for (int i = 1; i <= 9; ++i)
      arr.push_back(i * 10);
    DynamicArray<int> copyArr = arr;
    copyArr[0] = 999;
    DynamicArray<int> initArr = {1, 2, 3};
    bool caught = false;
    try {
      (void)arr[9];
    } catch (const std::out_of_range &) {
      caught = true;
    }
    t0 = (arr.size() == 9 && arr.capacity() == 16 && arr[0] == 10 &&
          copyArr[0] == 999 && initArr.size() == 3 && caught);
    d0 = "Doubling 4->8->16, deep copy, initializer_list, out_of_range";
  } catch (...) {
    t0 = false;
    d0 = "Exception trong DynamicArray";
  }

  bool t1 = false;
  std::string d1;
  try {
    std::string tmpDir = "build/web_selftest";
    std::filesystem::create_directories(tmpDir);
    CsvStorage st;
    WarehouseData wd;
    Item it{1, "Thuoc giam dau, \"A\"", "Thuoc", "Hop", 25000, 10, 5};
    wd.items.push_back(it);
    st.saveAll(tmpDir, wd);
    WarehouseData back = st.loadAll(tmpDir);
    std::filesystem::remove_all(tmpDir);
    t1 = (back.items.size() == 1 && back.items[0].itemname == it.itemname);
    d1 = "CsvStorage Round-Trip + escape dau phay/ngoac kep";
  } catch (...) {
    t1 = false;
    d1 = "Exception trong CsvStorage Round-Trip";
  }

  bool t2 = false;
  std::string d2;
  try {
    DynamicArray<Item> sorted = collectAllItems();
    mergeSort(sorted.data(), sorted.size(),
              [](const Item &a, const Item &b) { return a.itemid < b.itemid; });
    bool idOk = sorted.empty() ||
                (binarySearch_.findItemById(sorted, sorted[0].itemid) == 0 &&
                 binarySearch_.findItemById(sorted, -999) == -1);
    DynamicArray<Batch> bArr;
    bArr.push_back(Batch{1, 1, "A1", 20261210, 10, 10});
    bArr.push_back(Batch{2, 1, "A2", 20261220, 10, 10});
    bArr.push_back(Batch{3, 1, "A3", 20261220, 10, 10});
    int lb = binarySearch_.lowerBoundByExpiry(bArr, 20261220);
    t2 = idOk && (lb == 1);
    d2 = "findItemById O(log n) & lowerBoundByExpiry O(log n)";
  } catch (...) {
    t2 = false;
    d2 = "Exception trong BinarySearch";
  }

  bool t3 = true;
  int heapChecked = 0;
  DynamicArray<Item> allItems = collectAllItems();
  DynamicArray<Batch> allBatches = collectAllBatches();
  for (int i = 0; i < allItems.size(); ++i) {
    const BatchMinHeap *hp = engine_.findFefoHeap(allItems[i].itemid);
    if (hp != nullptr) {
      ++heapChecked;
      if (!hp->isValidHeap())
        t3 = false;
    }
    int sumAllow = 0;
    for (int j = 0; j < allBatches.size(); ++j) {
      if (allBatches[j].itemid == allItems[i].itemid) {
        sumAllow += allBatches[j].allowcount;
      }
    }
    if (sumAllow != allItems[i].totalcount)
      t3 = false;
  }
  bool cqOk = engine_.pendingOrders().isConsistent();
  bool trieOk =
      (engine_.nameTrie().size() == static_cast<std::size_t>(engine_.itemCount()));
  t3 = t3 && cqOk && trieOk;
  std::string d3 = "WarehouseEngine: " + std::to_string(heapChecked) +
                   " MinHeaps, Queue O(1), Trie & tong ton khop 100%";

  int passed = (t0 ? 1 : 0) + (t1 ? 1 : 0) + (t2 ? 1 : 0) + (t3 ? 1 : 0);
  std::ostringstream oss;
  oss << "{"
      << "\"allPassed\":" << JsonSerializer::toJson(passed == 4) << ","
      << "\"passedCount\":" << passed << ","
      << "\"totalCount\":4,"
      << "\"tests\":["
      << "{\"name\":\"Test 0: DynamicArray\",\"passed\":"
      << JsonSerializer::toJson(t0)
      << ",\"detail\":" << JsonSerializer::quote(d0) << "},"
      << "{\"name\":\"Test 1: CsvStorage Round-Trip\",\"passed\":"
      << JsonSerializer::toJson(t1)
      << ",\"detail\":" << JsonSerializer::quote(d1) << "},"
      << "{\"name\":\"Test 2: BinarySearch\",\"passed\":"
      << JsonSerializer::toJson(t2)
      << ",\"detail\":" << JsonSerializer::quote(d2) << "},"
      << "{\"name\":\"Test 3: WarehouseEngine Invariants (Heap/Queue/Trie)\",\"passed\":"
      << JsonSerializer::toJson(t3)
      << ",\"detail\":" << JsonSerializer::quote(d3) << "}"
      << "]}";
  return jsonResponse(200, oss.str());
}
