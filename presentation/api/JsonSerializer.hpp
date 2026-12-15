#pragma once

#include <sstream>
#include <string>

#include "../../core/ds/CancellableQueue.hpp"
#include "../../core/model/applyorder.hpp"
#include "../../core/model/batch.hpp"
#include "../../core/model/item.hpp"
#include "../../core/model/orderaction.hpp"
#include "../../core/model/outorder.hpp"

class JsonSerializer {
public:
    static std::string escape(const std::string& input) {
        std::string out;
        out.reserve(input.size() + 8);
        for (char c : input) {
            switch (c) {
                case '\"': out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\b': out += "\\b"; break;
                case '\f': out += "\\f"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default:   out += c; break;
            }
        }
        return out;
    }

    static std::string quote(const std::string& s) {
        return "\"" + escape(s) + "\"";
    }

    static std::string toJson(int value) {
        return std::to_string(value);
    }

    static std::string toJson(long long value) {
        return std::to_string(value);
    }

    static std::string toJson(double value) {
        std::ostringstream oss;
        oss << value;
        return oss.str();
    }

    static std::string toJson(bool value) {
        return value ? "true" : "false";
    }

    static std::string toJson(const std::string& value) {
        return quote(value);
    }

    static std::string statusToString(ApplyOrderStatus status) {
        switch (status) {
            case ApplyOrderStatus::pending:    return "pending";
            case ApplyOrderStatus::dispatched: return "dispatched";
            case ApplyOrderStatus::cancelled:  return "cancelled";
            case ApplyOrderStatus::rejected:   return "rejected";
        }
        return "unknown";
    }

    static std::string statusToString(OutOrderStatus status) {
        switch (status) {
            case OutOrderStatus::completed: return "completed";
            case OutOrderStatus::cancelled: return "cancelled";
        }
        return "unknown";
    }

    static std::string actionTypeToString(OrderActionType type) {
        switch (type) {
            case OrderActionType::add:    return "add";
            case OrderActionType::remove: return "remove";
        }
        return "unknown";
    }

    template <typename Container>
    static std::string toJsonArray(const Container& container) {
        std::ostringstream oss;
        oss << "[";
        bool first = true;
        for (const auto& elem : container) {
            if (!first) oss << ",";
            first = false;
            oss << toJson(elem);
        }
        oss << "]";
        return oss.str();
    }

    template <typename T>
    static std::string toJson(const DoublyLinkedList<T>& list) {
        std::ostringstream oss;
        oss << "[";
        bool first = true;
        for (auto* curr = list.getHead(); curr != nullptr; curr = curr->next) {
            if (!first) oss << ",";
            first = false;
            oss << toJson(curr->data);
        }
        oss << "]";
        return oss.str();
    }

    static std::string toJson(const Item& item) {
        std::ostringstream oss;
        oss << "{"
            << "\"itemid\":" << item.itemid << ","
            << "\"itemname\":" << quote(item.itemname) << ","
            << "\"category\":" << quote(item.category) << ","
            << "\"unit\":" << quote(item.unit) << ","
            << "\"price\":" << item.price << ","
            << "\"totalcount\":" << item.totalcount << ","
            << "\"remindthreshold\":" << item.remindthreshold << ","
            << "\"isLowStock\":" << toJson(item.isLowStock())
            << "}";
        return oss.str();
    }

    static std::string toJson(const Batch& b) {
        std::ostringstream oss;
        oss << "{"
            << "\"batchid\":" << b.batchid << ","
            << "\"itemid\":" << b.itemid << ","
            << "\"slot\":" << quote(b.slot) << ","
            << "\"expirydate\":" << b.expirydate << ","
            << "\"initialcount\":" << b.initialcount << ","
            << "\"allowcount\":" << b.allowcount
            << "}";
        return oss.str();
    }

    static std::string toJson(const ApplyOrderItem& item) {
        std::ostringstream oss;
        oss << "{"
            << "\"itemid\":" << item.itemid << ","
            << "\"requestedcount\":" << item.requestedcount
            << "}";
        return oss.str();
    }

    static std::string toJson(const ApplyOrder& order) {
        std::ostringstream oss;
        oss << "{"
            << "\"applyid\":" << order.applyid << ","
            << "\"requesterid\":" << quote(order.requesterid) << ","
            << "\"status\":" << quote(statusToString(order.status)) << ","
            << "\"items\":" << toJsonArray(order.items) << ","
            << "\"createdat\":" << quote(order.createdat)
            << "}";
        return oss.str();
    }

    static std::string toJson(const AllocatedBatch& ab) {
        std::ostringstream oss;
        oss << "{"
            << "\"batchid\":" << ab.batchid << ","
            << "\"itemid\":" << ab.itemid << ","
            << "\"slot\":" << quote(ab.slot) << ","
            << "\"expirydate\":" << ab.expirydate << ","
            << "\"allocatedcount\":" << ab.allocatedcount
            << "}";
        return oss.str();
    }

    static std::string toJson(const OutOrder& out) {
        std::ostringstream oss;
        oss << "{"
            << "\"outid\":" << out.outid << ","
            << "\"applyid\":" << out.applyid << ","
            << "\"outdate\":" << out.outdate << ","
            << "\"status\":" << quote(statusToString(out.status)) << ","
            << "\"allocatedbatches\":" << toJsonArray(out.allocatedbatches)
            << "}";
        return oss.str();
    }

    static std::string toJson(const OrderAction& action) {
        std::ostringstream oss;
        oss << "{"
            << "\"type\":" << quote(actionTypeToString(action.type)) << ","
            << "\"batch\":" << toJson(action.batch)
            << "}";
        return oss.str();
    }

    template <typename K, typename V>
    static std::string toJson(const CancellableQueue<K, V>& q) {
        std::ostringstream oss;
        oss << "{"
            << "\"size\":" << q.size() << ","
            << "\"listSize\":" << q.listSize() << ","
            << "\"mapSize\":" << q.mapSize() << ","
            << "\"isConsistent\":" << toJson(q.isConsistent()) << ","
            << "\"items\":[";
        bool first = true;
        q.forEach([&](const typename CancellableQueue<K, V>::Entry& entry) {
            if (!first) oss << ",";
            first = false;
            oss << "{"
                << "\"id\":" << toJson(entry.id) << ","
                << "\"value\":" << toJson(entry.value)
                << "}";
        });
        oss << "]}";
        return oss.str();
    }
};