#include "CsvStorage.hpp"
#include <fstream>
using namespace std;

DynamicArray<string> split(string line, char sep) {
  DynamicArray<string> cols;
  string cur = "";
  for (int i = 0; i < (int)line.size(); i++) {
    if (line[i] == '\r')
      continue;
    if (line[i] == sep) {
      cols.push_back(cur);
      cur = "";
    } else {
      cur += line[i];
    }
  }
  cols.push_back(cur);
  return cols;
}
string statusToString(ApplyOrderStatus st) {
  if (st == ApplyOrderStatus::pending)
    return "pending";
  if (st == ApplyOrderStatus::dispatched)
    return "dispatched";
  if (st == ApplyOrderStatus::cancelled)
    return "cancelled";
  if (st == ApplyOrderStatus::rejected)
    return "rejected";
  return "pending";
}

ApplyOrderStatus stringToStatus(string s) {
  if (s == "dispatched")
    return ApplyOrderStatus::dispatched;
  if (s == "cancelled")
    return ApplyOrderStatus::cancelled;
  if (s == "rejected")
    return ApplyOrderStatus::rejected;
  return ApplyOrderStatus::pending;
}
WarehouseData CsvStorage::loadAll(string dataDir) {
  WarehouseData data;
  string line;
  ifstream fItems(dataDir + "/items.csv");
  getline(fItems, line);
  while (getline(fItems, line)) {
    if (line == "")
      continue;
    DynamicArray<string> c = split(line, ',');
    if (c.size() < 7)
      continue;

    Item it;
    it.itemid = stoi(c[0]);
    it.itemname = c[1];
    it.category = c[2];
    it.unit = c[3];
    it.price = stoll(c[4]);
    it.totalcount = stoi(c[5]);
    it.remindthreshold = stoi(c[6]);
    data.items.push_back(it);
  }

  ifstream fBatches(dataDir + "/batches.csv");
  getline(fBatches, line);
  while (getline(fBatches, line)) {
    if (line == "")
      continue;
    DynamicArray<string> c = split(line, ',');
    if (c.size() < 6)
      continue;

    Batch b;
    b.batchid = stoi(c[0]);
    b.itemid = stoi(c[1]);
    b.slot = c[2];
    b.expirydate = stoi(c[3]);
    b.initialcount = stoi(c[4]);
    b.allowcount = stoi(c[5]);
    data.batches.push_back(b);
  }
  ifstream fOrders(dataDir + "/orders.csv");
  getline(fOrders, line);
  while (getline(fOrders, line)) {
    if (line == "")
      continue;
    DynamicArray<string> c = split(line, ',');
    if (c.size() < 5)
      continue;

    ApplyOrder o;
    o.applyid = stoi(c[0]);
    o.requesterid = c[1];
    o.status = stringToStatus(c[2]);
    o.createdat = c[3];

    if (c[4] != "") {
      DynamicArray<string> list = split(c[4], ';');
      for (int i = 0; i < list.size(); i++) {
        DynamicArray<string> p = split(list[i], ':');
        if (p.size() < 2)
          continue;
        ApplyOrderItem ai;
        ai.itemid = stoi(p[0]);
        ai.requestedcount = stoi(p[1]);
        o.items.push_back(ai);
      }
    }
    data.applyOrders.push_back(o);
  }

  return data;
}
void CsvStorage::saveAll(string dataDir, const WarehouseData &data) {
  // 1. Ghi items.csv
  ofstream fItems(dataDir + "/items.csv");
  fItems << "itemid,itemname,category,unit,price,totalcount,remindthreshold\n";
  for (int i = 0; i < (int)data.items.size(); i++) {
    Item it = data.items[i];
    fItems << it.itemid << ',' << it.itemname << ',' << it.category << ','
           << it.unit << ',' << it.price << ',' << it.totalcount << ','
           << it.remindthreshold << '\n';
  }
  ofstream fBatches(dataDir + "/batches.csv");
  fBatches << "batchid,itemid,slot,expirydate,initialcount,allowcount\n";
  for (int i = 0; i < (int)data.batches.size(); i++) {
    Batch b = data.batches[i];
    fBatches << b.batchid << ',' << b.itemid << ',' << b.slot << ','
             << b.expirydate << ',' << b.initialcount << ',' << b.allowcount
             << '\n';
  }

  ofstream fOrders(dataDir + "/orders.csv");
  fOrders << "applyid,requesterid,status,createdat,items\n";
  for (int i = 0; i < (int)data.applyOrders.size(); i++) {
    ApplyOrder o = data.applyOrders[i];
    fOrders << o.applyid << ',' << o.requesterid << ','
            << statusToString(o.status) << ',' << o.createdat << ',';

    for (int j = 0; j < (int)o.items.size(); j++) {
      if (j > 0)
        fOrders << ';';
      fOrders << o.items[j].itemid << ':' << o.items[j].requestedcount;
    }
    fOrders << '\n';
  }
}