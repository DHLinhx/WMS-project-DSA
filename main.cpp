#include <iostream>
#include <string>

#include "core/service/InventoryService.hpp"
#include "core/service/WarehouseEngine.hpp"
#include "persistence/CsvStorage.hpp"
#include "presentation/api/HttpServer.hpp"
#include "presentation/api/Routes.hpp"

namespace {

void runStartupCheck(const std::string& dataDir) {
    CsvStorage storage;
    WarehouseData data = storage.loadAll(dataDir);

    WarehouseEngine engine;
    for (int i = 0; i < data.items.size(); ++i) {
        engine.addItem(data.items[i]);
    }
    for (int i = 0; i < data.batches.size(); ++i) {
        engine.addBatch(data.batches[i]);
    }
    for (int i = 0; i < data.applyOrders.size(); ++i) {
        engine.loadHistoricalOrder(data.applyOrders[i]);
    }

    InventoryService inventory(engine);
    std::cout << "=== WMS KHO Y TE (CHECK MODE) ===\n"
              << "Persistence -> DSA Core san sang:\n"
              << "  Vat tu (HashTable + Trie) : " << engine.itemCount() << "\n"
              << "  Lo hang (MinHeap + Expiry): " << engine.batchCount() << "\n"
              << "  Don cho (CancellableQueue): " << engine.pendingOrderCount() << "\n";

    const Item* sample = inventory.findById(1001);
    if (sample != nullptr) {
        std::cout << "  Kiem tra MC1 (#1001)      : " << sample->itemname
                  << " (ton = " << sample->totalcount << ")\n";
    }
    std::cout << "[OK] Hoan tat kiem tra khoi dong 3 tang.\n";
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

    if (argc > 1) {
        std::string arg1 = argv[1];
        if (arg1 == "--help" || arg1 == "-h") {
            printUsage();
            return 0;
        }
        if (arg1 == "--check") {
            if (argc > 2) dataDir = argv[2];
            runStartupCheck(dataDir);
            return 0;
        }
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

    // Chi nap Persistence -> DSA Core duy nhat 1 lan trong Routes
    Routes routes(dataDir, benchmarkCsv);
    routes.load();

    HttpServer server(port, webRoot);
    server.setApiHandler([&routes](const HttpRequest& req) {
        return routes.handle(req);
    });

    std::cout << "=== WMS KHO Y TE (C++17 RAM ENGINE) ===\n"
              << "Web Server dang chay tai: http://localhost:" << port << "\n"
              << "  dataDir   = " << dataDir << "\n"
              << "  webRoot   = " << webRoot << "\n"
              << "  benchmark = " << benchmarkCsv << "\n"
              << "Nhan Ctrl+C de dung server.\n";
    std::cout.flush();

    if (!server.start()) {
        std::cerr << "[LOI] Khong the khoi dong HTTP Server o cong " << port << ".\n";
        return 1;
    }
    return 0;
}