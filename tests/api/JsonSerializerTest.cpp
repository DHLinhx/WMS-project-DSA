#include <cassert>
#include <iostream>
#include <string>

#include "../../presentation/api/JsonSerializer.hpp"

int main() {
    assert(JsonSerializer::escape("A\"B\\C\nD") == "A\\\"B\\\\C\\nD");

    Batch b{101, 1, "A-01", 20261231, 50, 30};
    std::string bJson = JsonSerializer::toJson(b);
    assert(bJson == "{\"batchid\":101,\"itemid\":1,\"slot\":\"A-01\",\"expirydate\":20261231,\"initialcount\":50,\"allowcount\":30}");

    ApplyOrder ord;
    ord.applyid = 7;
    ord.requesterid = "NV\"07";
    ord.status = ApplyOrderStatus::pending;
    ord.items.push_back(ApplyOrderItem{1, 10});
    ord.createdat = "2026-12-14";

    CancellableQueue<int, ApplyOrder> q;
    q.enqueue(ord.applyid, ord);
    std::string qJson = JsonSerializer::toJson(q);
    assert(qJson.find("\"size\":1") != std::string::npos);
    assert(qJson.find("\"isConsistent\":true") != std::string::npos);
    assert(qJson.find("\"requesterid\":\"NV\\\"07\"") != std::string::npos);

    OutOrder out;
    out.outid = 500;
    out.applyid = 7;
    out.outdate = 20261214;
    out.status = OutOrderStatus::completed;
    out.allocatedbatches.push_back(AllocatedBatch{101, 1, "A-01", 20261231, 10});
    std::string outJson = JsonSerializer::toJson(out);
    assert(outJson.find("\"outid\":500") != std::string::npos);
    assert(outJson.find("\"status\":\"completed\"") != std::string::npos);

    Item lowItem{10, "Sua tuoi \"Vinamilk\"", "Thuc pham", "Hop", 25000LL, 5, 10};
    std::string lowItemJson = JsonSerializer::toJson(lowItem);
    assert(lowItemJson.find("\"itemid\":10") != std::string::npos);
    assert(lowItemJson.find("\"itemname\":\"Sua tuoi \\\"Vinamilk\\\"\"") != std::string::npos);
    assert(lowItemJson.find("\"category\":\"Thuc pham\"") != std::string::npos);
    assert(lowItemJson.find("\"unit\":\"Hop\"") != std::string::npos);
    assert(lowItemJson.find("\"price\":25000") != std::string::npos);
    assert(lowItemJson.find("\"totalcount\":5") != std::string::npos);
    assert(lowItemJson.find("\"remindthreshold\":10") != std::string::npos);
    assert(lowItemJson.find("\"isLowStock\":true") != std::string::npos);

    Item normalItem{11, "Gao ST25", "Luong thuc", "Kg", 35000LL, 50, 10};
    std::string normalItemJson = JsonSerializer::toJson(normalItem);
    assert(normalItemJson.find("\"isLowStock\":false") != std::string::npos);

    std::cout << "[PASS] All JsonSerializer tests passed!" << std::endl;
    std::cout << "Sample Queue JSON: " << qJson << std::endl;
    return 0;
}