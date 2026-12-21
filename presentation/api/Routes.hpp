#ifndef ROUTES_HPP
#define ROUTES_HPP

#include <string>

#include "../../core/algorithm/BinarySearch.hpp"
#include "../../core/algorithm/fefodispatcher.hpp"
#include "../../core/ds/DynamicArray.hpp"
#include "../../core/ds/ExpiryIndex.hpp"
#include "../../core/ds/Stack.hpp"
#include "../../core/ds/Trie.hpp"
#include "../../core/ds/hashtable.hpp"
#include "../../core/model/applyorder.hpp"
#include "../../core/model/batch.hpp"
#include "../../core/model/item.hpp"
#include "../../core/model/orderaction.hpp"
#include "../../core/service/ExpiryAlertService.hpp"
#include "../../core/service/InboundService.hpp"
#include "../../core/service/OrderDispatchService.hpp"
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

  HashTable<int, Item> itemTable_;
  DynamicArray<int> itemIds_;
  DynamicArray<Batch *> batches_;
  HashTable<int, Batch *> batchTable_;
  HashTable<int, BatchMinHeap *> itemHeaps_;
  ExpiryIndex expiryIndex_;
  Trie nameTrie_;

  Stack<OrderAction> undoStack_;
  DynamicArray<OrderAction> undoMirror_;

  ExpiryAlertService expiryAlertService_;
  InboundService *inboundService_;
  DynamicArray<OrderAction> stagingUndoMirror_;

  OrderDispatchService *dispatchService_;
  DynamicArray<ApplyOrder> historicalOrders_;

  int nextItemId_;
  int nextBatchId_;
  int nextApplyId_;

  void clearState();
  void syncBatchesForItem(int itemId);
  DynamicArray<Item> collectAllItems() const;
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
