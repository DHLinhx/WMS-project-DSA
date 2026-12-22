#ifndef ROUTES_HPP
#define ROUTES_HPP

#include <string>

#include "../../core/algorithm/BinarySearch.hpp"
#include "../../core/ds/DynamicArray.hpp"
#include "../../core/ds/Stack.hpp"
#include "../../core/model/applyorder.hpp"
#include "../../core/model/batch.hpp"
#include "../../core/model/item.hpp"
#include "../../core/model/orderaction.hpp"
#include "../../core/model/outorder.hpp"
#include "../../core/service/ExpiryAlertService.hpp"
#include "../../core/service/InboundService.hpp"
#include "../../core/service/InventoryService.hpp"
#include "../../core/service/WarehouseEngine.hpp"
#include "../../persistence/CsvStorage.hpp"
#include "HttpServer.hpp"

class Routes {
public:
  Routes(const std::string &dataDir, const std::string &benchmarkCsvPath);
  ~Routes();

  Routes(const Routes &) = delete;
  Routes &operator=(const Routes &) = delete;

  void load();
  bool save();
  HttpResponse handle(const HttpRequest &req);

private:
  std::string dataDir_;
  std::string benchmarkCsvPath_;
  CsvStorage storage_;
  BinarySearch binarySearch_;

  // Tang 2: Core Engine & Services (Linh, Dieu, Hao, Huy)
  WarehouseEngine engine_;
  InventoryService inventoryService_;
  ExpiryAlertService expiryAlertService_;
  InboundService *inboundService_;

  // Lich su Undo & phieu xuat phien lam viec cho Web
  Stack<OrderAction> undoStack_;
  DynamicArray<OrderAction> undoMirror_;
  DynamicArray<OrderAction> stagingUndoMirror_;
  DynamicArray<OutOrder> sessionOutOrders_;

  int nextItemId_;
  int nextBatchId_;
  int nextApplyId_;
  int nextSessionOutId_;

  void clearState();
  void rebuildEngineWithoutBatch(int targetBatchId);
  DynamicArray<Item> collectAllItems() const;
  DynamicArray<Batch> collectAllBatches() const;
  HttpResponse jsonResponse(int status, const std::string &body) const;
  HttpResponse errorResponse(int status, const std::string &msg) const;

  HttpResponse handleHealth() const;
  HttpResponse handleGetItems(const HttpRequest &req) const;
  HttpResponse handlePrefixItems(const HttpRequest &req) const;
  HttpResponse handleGetItemById(int itemId) const;
  HttpResponse handleCreateItem(const HttpRequest &req);
  HttpResponse handleUpdateItem(int itemId, const HttpRequest &req);
  HttpResponse handleGetBatches(const HttpRequest &req) const;
  HttpResponse handleInbound(const HttpRequest &req);
  HttpResponse handleInboundUndo();
  HttpResponse handleInboundStack() const;
  HttpResponse handleGetInboundCart() const;
  HttpResponse handleStageAddBatch(const HttpRequest &req);
  HttpResponse handleStageRemoveBatch(int batchId);
  HttpResponse handleStageUndo();
  HttpResponse handleCommitInbound();
  HttpResponse handleGetOrders() const;
  HttpResponse handleCreateOrder(const HttpRequest &req);
  HttpResponse handleCancelOrder(int applyId);
  HttpResponse handleDispatchOrder(const HttpRequest &req);
  HttpResponse handleAlerts(const HttpRequest &req) const;
  HttpResponse handleViz(const HttpRequest &req) const;
  HttpResponse handleGetBenchmark() const;
  HttpResponse handleRunBenchmark() const;
  HttpResponse handleSelfTest() const;
  HttpResponse handleSave();
  HttpResponse handleReset();
};

#endif
