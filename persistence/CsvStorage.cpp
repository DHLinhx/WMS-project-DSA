#include "CsvStorage.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace std;

static bool atomicReplaceFile(const string &tmpPath, const string &dstPath) {
  filesystem::path tmpFs(tmpPath);
  filesystem::path dstFs(dstPath);
#ifdef _WIN32
  if (MoveFileExW(tmpFs.c_str(), dstFs.c_str(), MOVEFILE_REPLACE_EXISTING) != 0) {
    return true;
  }
  return false;
#else
  error_code ec;
  filesystem::rename(tmpFs, dstFs, ec);
  return !ec;
#endif
}

static void removeTempQuietly(const string &path) {
  error_code ec;
  filesystem::remove(filesystem::path(path), ec);
}

// Xoa ky tu '\r' o cuoi dong (xu ly file xuong dong kieu Windows CRLF)
static void stripCR(string &line) {
  while (!line.empty() && line.back() == '\r') {
    line.pop_back();
  }
}

// Tach 1 dong CSV theo dau phay, co ho tro chuoi nam trong ngoac kep "..."
static DynamicArray<string> splitCsv(const string &line) {
  DynamicArray<string> cols;
  string cur = "";
  bool inQuotes = false;

  for (int i = 0; i < (int)line.size(); i++) {
    char c = line[i];
    if (c == '"') {
      if (inQuotes && i + 1 < (int)line.size() && line[i + 1] == '"') {
        cur += '"';
        i++;
      } else {
        inQuotes = !inQuotes;
      }
    } else if (c == ',' && !inQuotes) {
      cols.push_back(cur);
      cur = "";
    } else {
      cur += c;
    }
  }
  cols.push_back(cur);
  return cols;
}

// Tach chuoi don gian theo ky tu sep (dung cho cot items dang "1001:50;1004:20")
static DynamicArray<string> splitSimple(const string &text, char sep) {
  DynamicArray<string> parts;
  string cur = "";
  for (int i = 0; i < (int)text.size(); i++) {
    if (text[i] == sep) {
      parts.push_back(cur);
      cur = "";
    } else {
      cur += text[i];
    }
  }
  parts.push_back(cur);
  return parts;
}

// Boc ngoac kep khi ghi CSV neu chuoi chua dau phay hoac ngoac kep
static string escapeCsv(const string &s) {
  bool needQuote = false;
  for (int i = 0; i < (int)s.size(); i++) {
    if (s[i] == ',' || s[i] == '"' || s[i] == '\n' || s[i] == '\r') {
      needQuote = true;
      break;
    }
  }
  if (!needQuote) {
    return s;
  }
  string out = "\"";
  for (int i = 0; i < (int)s.size(); i++) {
    if (s[i] == '"') {
      out += "\"\"";
    } else {
      out += s[i];
    }
  }
  out += "\"";
  return out;
}

static string statusToString(ApplyOrderStatus st) {
  if (st == ApplyOrderStatus::dispatched) return "dispatched";
  if (st == ApplyOrderStatus::cancelled) return "cancelled";
  if (st == ApplyOrderStatus::rejected) return "rejected";
  return "pending";
}

static ApplyOrderStatus stringToStatus(const string &s) {
  if (s == "dispatched") return ApplyOrderStatus::dispatched;
  if (s == "cancelled") return ApplyOrderStatus::cancelled;
  if (s == "rejected") return ApplyOrderStatus::rejected;
  return ApplyOrderStatus::pending;
}

WarehouseData CsvStorage::loadAll(const string &dataDir) {
  WarehouseData data;
  string line;

  // 1. Doc items.csv
  ifstream fItems(dataDir + "/items.csv");
  if (!fItems.is_open()) {
    cerr << "[CsvStorage] Khong mo duoc file: " << dataDir << "/items.csv\n";
  } else {
    getline(fItems, line);
    while (getline(fItems, line)) {
      stripCR(line);
      if (line.empty()) continue;

      DynamicArray<string> c = splitCsv(line);
      if (c.size() < 7) continue;

      try {
        Item it;
        it.itemid = stoi(c[0]);
        it.itemname = c[1];
        it.category = c[2];
        it.unit = c[3];
        it.price = stoll(c[4]);
        it.totalcount = stoi(c[5]);
        it.remindthreshold = stoi(c[6]);
        data.items.push_back(it);
      } catch (const exception &) {
        continue;
      }
    }
  }

  // 2. Doc batches.csv
  ifstream fBatches(dataDir + "/batches.csv");
  if (!fBatches.is_open()) {
    cerr << "[CsvStorage] Khong mo duoc file: " << dataDir << "/batches.csv\n";
  } else {
    getline(fBatches, line);
    while (getline(fBatches, line)) {
      stripCR(line);
      if (line.empty()) continue;

      DynamicArray<string> c = splitCsv(line);
      if (c.size() < 6) continue;

      try {
        Batch b;
        b.batchid = stoi(c[0]);
        b.itemid = stoi(c[1]);
        b.slot = c[2];
        b.expirydate = stoi(c[3]);
        b.initialcount = stoi(c[4]);
        b.allowcount = stoi(c[5]);
        data.batches.push_back(b);
      } catch (const exception &) {
        continue;
      }
    }
  }

  // 3. Doc orders.csv
  ifstream fOrders(dataDir + "/orders.csv");
  if (!fOrders.is_open()) {
    cerr << "[CsvStorage] Khong mo duoc file: " << dataDir << "/orders.csv\n";
  } else {
    getline(fOrders, line);
    while (getline(fOrders, line)) {
      stripCR(line);
      if (line.empty()) continue;

      DynamicArray<string> c = splitCsv(line);
      if (c.size() < 5) continue;

      try {
        ApplyOrder o;
        o.applyid = stoi(c[0]);
        o.requesterid = c[1];
        o.status = stringToStatus(c[2]);
        o.createdat = c[3];

        if (!c[4].empty()) {
          DynamicArray<string> list = splitSimple(c[4], ';');
          for (int i = 0; i < list.size(); i++) {
            DynamicArray<string> p = splitSimple(list[i], ':');
            if (p.size() < 2) continue;
            ApplyOrderItem ai;
            ai.itemid = stoi(p[0]);
            ai.requestedcount = stoi(p[1]);
            o.items.push_back(ai);
          }
        }
        data.applyOrders.push_back(o);
      } catch (const exception &) {
        continue;
      }
    }
  }

  return data;
}

bool CsvStorage::saveAll(const string &dataDir, const WarehouseData &data) {
  const string itemsDst = dataDir + "/items.csv";
  const string batchesDst = dataDir + "/batches.csv";
  const string ordersDst = dataDir + "/orders.csv";

  const string itemsTmp = itemsDst + ".tmp";
  const string batchesTmp = batchesDst + ".tmp";
  const string ordersTmp = ordersDst + ".tmp";

  // 1. Ghi ra 3 file tam (.tmp) truoc khi thay the file chinh
  bool ok = true;

  {
    ofstream fItems(itemsTmp);
    if (!fItems.is_open()) {
      cerr << "[CsvStorage] Khong ghi duoc file: " << itemsTmp << "\n";
      ok = false;
    } else {
      fItems << "itemid,itemname,category,unit,price,totalcount,remindthreshold\n";
      for (int i = 0; i < data.items.size(); i++) {
        const Item &it = data.items[i];
        fItems << it.itemid << ',' << escapeCsv(it.itemname) << ','
               << escapeCsv(it.category) << ',' << escapeCsv(it.unit) << ','
               << it.price << ',' << it.totalcount << ',' << it.remindthreshold
               << '\n';
      }
      fItems.flush();
      if (!fItems.good()) {
        ok = false;
      }
    }
  }

  if (ok) {
    ofstream fBatches(batchesTmp);
    if (!fBatches.is_open()) {
      cerr << "[CsvStorage] Khong ghi duoc file: " << batchesTmp << "\n";
      ok = false;
    } else {
      fBatches << "batchid,itemid,slot,expirydate,initialcount,allowcount\n";
      for (int i = 0; i < data.batches.size(); i++) {
        const Batch &b = data.batches[i];
        fBatches << b.batchid << ',' << b.itemid << ',' << escapeCsv(b.slot)
                 << ',' << b.expirydate << ',' << b.initialcount << ','
                 << b.allowcount << '\n';
      }
      fBatches.flush();
      if (!fBatches.good()) {
        ok = false;
      }
    }
  }

  if (ok) {
    ofstream fOrders(ordersTmp);
    if (!fOrders.is_open()) {
      cerr << "[CsvStorage] Khong ghi duoc file: " << ordersTmp << "\n";
      ok = false;
    } else {
      fOrders << "applyid,requesterid,status,createdat,items\n";
      for (int i = 0; i < data.applyOrders.size(); i++) {
        const ApplyOrder &o = data.applyOrders[i];
        fOrders << o.applyid << ',' << escapeCsv(o.requesterid) << ','
                << statusToString(o.status) << ',' << escapeCsv(o.createdat)
                << ',';

        for (int j = 0; j < (int)o.items.size(); j++) {
          if (j > 0) fOrders << ';';
          fOrders << o.items[j].itemid << ':' << o.items[j].requestedcount;
        }
        fOrders << '\n';
      }
      fOrders.flush();
      if (!fOrders.good()) {
        ok = false;
      }
    }
  }

  if (!ok) {
    removeTempQuietly(itemsTmp);
    removeTempQuietly(batchesTmp);
    removeTempQuietly(ordersTmp);
    return false;
  }

  // 2. Doi ten nguyen tu tu .tmp sang file chinh
  bool renamed = atomicReplaceFile(itemsTmp, itemsDst) &&
                 atomicReplaceFile(batchesTmp, batchesDst) &&
                 atomicReplaceFile(ordersTmp, ordersDst);
  if (!renamed) {
    cerr << "[CsvStorage] Loi khi thay the file CSV chinh tai: " << dataDir << "\n";
    removeTempQuietly(itemsTmp);
    removeTempQuietly(batchesTmp);
    removeTempQuietly(ordersTmp);
    return false;
  }

  return true;
}
