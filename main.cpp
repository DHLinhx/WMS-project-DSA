#include <iostream>
#include <string>

#include "core/service/InventoryService.hpp"
#include "core/service/WarehouseEngine.hpp"
#include "persistence/CsvStorage.hpp"
#include "presentation/api/HttpServer.hpp"
#include "presentation/api/Routes.hpp"

namespace {

// Bước 1 & 2: Nạp dữ liệu từ Tầng 3 (Persistence) để dựng Tầng 2 (DSA Core) trên RAM
void loadCoreEngine(const std::string& dataDir, WarehouseEngine& engine) {
    CsvStorage storage;
    WarehouseData data = storage.loadAll(dataDir);

    engine.clear();
    for (int i = 0; i < data.items.size(); ++i) {
        Item item = data.items[i];
        item.totalcount = 0;  // Tính lại tồn kho chuẩn theo từng lô hàng
        engine.addItem(item);
    }
    for (int i = 0; i < data.batches.size(); ++i) {
        engine.addBatch(data.batches[i]);
    }
    for (int i = 0; i < data.applyOrders.size(); ++i) {
        engine.loadHistoricalOrder(data.applyOrders[i]);
    }
}

void printUsage() {
    std::cout << "Cach dung:\n"
              << "  wms_app.exe [port] [dataDir] [webRoot] [benchmarkCsv]\n"
              << "  wms_app.exe --check [dataDir]   (chi kiem tra nap Persistence -> DSA Core)\n"
              << "Mac dinh: port=8080, dataDir=persistence/data, webRoot=presentation/web\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    int port = 8080;
    std::string dataDir = "persistence/data";
    std::string webRoot = "presentation/web";
    std::string benchmarkCsv = "build/benchmark_results.csv";
    bool checkOnly = false;

    if (argc > 1) {
        std::string arg1 = argv[1];
        if (arg1 == "--help" || arg1 == "-h") {
            printUsage();
            return 0;
        }
        if (arg1 == "--check") {
            checkOnly = true;
            if (argc > 2) dataDir = argv[2];
        } else {
            try {
                int parsed = std::stoi(arg1);
                if (parsed > 0 && parsed <= 65535) {
                    port = parsed;
                }
            } catch (...) {
                port = 8080;
            }
            if (argc > 2) dataDir = argv[2];
            if (argc > 3) webRoot = argv[3];
            if (argc > 4) benchmarkCsv = argv[4];
        }
    }

    // === TANG 3 (Persistence) -> TANG 2 (DSA Core) ===
    WarehouseEngine engine;
    loadCoreEngine(dataDir, engine);
    InventoryService inventory(engine);

    std::cout << "=== WMS KHO Y TE (C++17 RAM ENGINE) ===\n";
    std::cout << "[1/2] Persistence -> DSA Core san sang:\n"
              << "      Vat tu (HashTable + Trie) : " << engine.itemCount() << "\n"
              << "      Lo hang (MinHeap + Expiry): " << engine.batchCount() << "\n"
              << "      Don cho (CancellableQueue): " << engine.pendingOrderCount() << "\n";

    // Kiem tra nhanh MC1 O(1) qua InventoryService
    const Item* sample = inventory.findById(1001);
    if (sample != nullptr) {
        std::cout << "      Kiem tra MC1 (#1001)      : " << sample->itemname
                  << " (ton = " << sample->totalcount << ")\n";
    }

    if (checkOnly) {
        std::cout << "[OK] Hoan tat kiem tra khoi dong 3 tang.\n";
        return 0;
    }

    // === TANG 1 (Presentation: HTTP API + Web Visualization) ===
    Routes routes(dataDir, benchmarkCsv);
    routes.load();

    HttpServer server(port, webRoot);
    server.setApiHandler([&routes](const HttpRequest& req) {
        return routes.handle(req);
    });

    std::cout << "[2/2] Presentation Web Server dang chay tai: http://localhost:" << port << "\n"
              << "      dataDir   = " << dataDir << "\n"
              << "      webRoot   = " << webRoot << "\n"
              << "      benchmark = " << benchmarkCsv << "\n"
              << "      Nhan Ctrl+C de dung server.\n";
    std::cout.flush();

    if (!server.start()) {
        std::cerr << "[LOI] Khong the khoi dong HTTP Server o cong " << port << ".\n";
        return 1;
    }
    return 0;
}