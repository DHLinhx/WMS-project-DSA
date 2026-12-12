#include "DataGenerator.hpp"
#include <random>
using namespace std;

WarehouseData DataGenerator::generate(int scale, int seed) {
  WarehouseData data;
  mt19937 rng(seed); // bộ sinh số ngẫu nhiên theo seed cố định

  string prefixes[4] = {"Thuoc", "Khau trang", "Bong bang", "Dung dich"};
  string categories[4] = {"Thuoc", "Vat tu", "Vat tu", "Dung dich"};
  string units[4] = {"Hop", "Hop", "Goi", "Chai"};

  // 1. Sinh scale vật tư (itemid từ 1 đến scale)
  for (int i = 1; i <= scale; i++) {
    Item it;
    it.itemid = i;
    it.itemname = prefixes[i % 4] + " Ma-" + to_string(i);
    it.category = categories[i % 4];
    it.unit = units[i % 4];
    it.price = (10 + rng() % 490) * 1000LL;
    it.totalcount = 0;
    it.remindthreshold = 20 + rng() % 150;
    data.items.push_back(it);
  }

  for (int i = 0; i < scale * 2; i++) {
    int owner = (i < scale) ? i : (int)(rng() % scale);
    int year = 2026 + (int)(rng() % 3);
    int month = 1 + (int)(rng() % 12);
    int day = 1 + (int)(rng() % 28);

    Batch b;
    b.batchid = i + 1;
    b.itemid = data.items[owner].itemid;
    b.slot = "A" + to_string(1 + rng() % 9) + "-" + to_string(10 + rng() % 89);
    b.expirydate = year * 10000 + month * 100 + day;
    b.initialcount = 20 + (int)(rng() % 180);
    b.allowcount = (int)(rng() % (b.initialcount + 1));

    data.items[owner].totalcount += b.allowcount;
    data.batches.push_back(b);
  }
  // 3. Sinh scale / 5 đơn hàng (applyOrders)
  string requesters[4] = {"KHOA-NOI", "KHOA-NGOAI", "KHOA-CAP-CUU", "KHOA-NHI"};
  int orderCount = (scale >= 5) ? (scale / 5) : 1;

  for (int i = 1; i <= orderCount; i++) {
    ApplyOrder o;
    o.applyid = i;
    o.requesterid = requesters[i % 4];
    o.createdat = "2026-12-" + to_string(10 + rng() % 18);

    int pct = (int)(rng() % 100);
    if (pct < 60)
      o.status = ApplyOrderStatus::pending;
    else if (pct < 85)
      o.status = ApplyOrderStatus::dispatched;
    else if (pct < 95)
      o.status = ApplyOrderStatus::cancelled;
    else
      o.status = ApplyOrderStatus::rejected;

    int lines = 1 + (int)(rng() % 3); // 1 -> 3 món hàng mỗi đơn
    for (int j = 0; j < lines; j++) {
      ApplyOrderItem ai;
      ai.itemid = 1 + (int)(rng() % scale);
      ai.requestedcount = 5 + (int)(rng() % 50);
      o.items.push_back(ai);
    }
    data.applyOrders.push_back(o);
  }
  return data;
}