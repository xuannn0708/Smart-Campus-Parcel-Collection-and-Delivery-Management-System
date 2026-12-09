#ifndef RESOURCE_CIRCULAR_QUEUE_H
#define RESOURCE_CIRCULAR_QUEUE_H

#include "globals.h"
#include "resource.h"

// ============================================================
// TASK 3: ResourceCircularQueue — round-robin pool of Resource
// ============================================================
class ResourceCircularQueue {
private:
    Resource items[MAX_CIRCULAR];
    int      front, rear, count, capacity;

    void saveToFile() const {
        ofstream f(FILE_RESOURCES, ios::trunc);
        if (!f.is_open()) { cerr << "Error: Cannot write " << FILE_RESOURCES << "\n"; return; }
        f << HEADER_RESOURCES << "\n";
        for (int i = 0; i < count; ++i) {
            int idx = (front + i) % capacity;
            f << items[idx].toFileLine() << "\n";
        }
        f.close();
    }

    void loadFromFile() {
        ifstream f(FILE_RESOURCES);
        if (!f.is_open()) return;
        string line; bool firstLine = true;
        while (getline(f, line)) {
            if (firstLine) { firstLine = false; continue; }
            if (line.empty()) continue;
            Resource r;
            if (Resource::fromFileLine(line, r) && count < capacity) {
                rear = (rear + 1) % capacity;
                items[rear] = r;
                count++;
            }
        }
        f.close();
    }

public:
    ResourceCircularQueue(int cap = MAX_CIRCULAR)
        : front(0), rear(-1), count(0), capacity(cap) {
        loadFromFile();
    }

    bool isEmpty() const { return count == 0; }
    bool isFull()  const { return count == capacity; }
    int  size()    const { return count; }

    bool addResource(const string& id, const string& type) {
        if (isFull()) { cout << "Error: Resource pool is full.\n"; return false; }

        for (int i = 0; i < count; ++i) {
            int idx = (front + i) % capacity;
            if (items[idx].resourceID == id) {
                cout << "Error: Duplicate Resource ID '" << id
                     << "' - already registered.\n";
                return false;
            }
        }

        rear = (rear + 1) % capacity;
        items[rear] = Resource(id, type);
        count++;
        saveToFile();
        return true;
    }

    int findResource(const string& id) const {
        for (int i = 0; i < count; ++i) {
            int idx = (front + i) % capacity;
            if (items[idx].resourceID == id) return idx;
        }
        return -1;
    }

    // Round-robin assignment by type
    bool assignResource(const string& requiredType,
                        int parcelID, int requestID,
                        string& assignedID) {
        if (isEmpty()) {
            cout << "Error: No resources registered.\n";
            return false;
        }

        // Duplicate active assignment check
        for (int i = 0; i < count; ++i) {
            int idx = (front + i) % capacity;
            if (items[idx].assignedRequestID == requestID &&
                items[idx].isOccupied()) {
                cout << "Error: Duplicate active assignment - R"
                     << requestID << " is already assigned to "
                     << items[idx].resourceID << ".\n";
                return false;
            }
        }

        for (int i = 0; i < count; ++i) {
            int idx = (front + i) % capacity;
            if (items[idx].type == requiredType && items[idx].isAvailable()) {
                items[idx].status = "Occupied";
                items[idx].assignedParcelID = parcelID;
                items[idx].assignedRequestID = requestID;
                assignedID = items[idx].resourceID;
                saveToFile();
                return true;
            }
        }

        // Report the exact cause of failure
        int avail = 0, occ = 0, unav = 0;
        for (int i = 0; i < count; ++i) {
            int idx = (front + i) % capacity;
            if (items[idx].type != requiredType) continue;
            if (items[idx].isAvailable())   ++avail;
            else if (items[idx].isOccupied()) ++occ;
            else                             ++unav;
        }
        if (avail == 0 && occ > 0 && unav == 0)
            cout << "INFO: All " << requiredType << " resources are occupied.\n";
        else if (avail == 0 && unav > 0 && occ == 0)
            cout << "INFO: All " << requiredType << " resources are unavailable.\n";
        else if (avail == 0)
            cout << "INFO: No suitable " << requiredType
                 << " resource available ("
                 << occ << " occupied, " << unav << " unavailable).\n";
        else
            cout << "INFO: No suitable resource of type '"
                 << requiredType << "' found.\n";
        return false;
    }

    bool releaseResource(const string& id) {
        int idx = findResource(id);
        if (idx < 0) {
            cout << "Error: Invalid Resource ID '" << id << "'.\n";
            return false;
        }
        if (items[idx].isUnavailable()) {
            cout << "Error: Resource " << id
                 << " is Unavailable - cannot be released.\n";
            return false;
        }
        if (!items[idx].isOccupied()) {
            cout << "Error: Resource " << id
                 << " is not occupied - nothing to release.\n";
            return false;
        }
        items[idx].status = "Available";
        items[idx].assignedParcelID = 0;
        items[idx].assignedRequestID = 0;
        saveToFile();
        return true;
    }

    bool setStatus(const string& id, const string& newStatus) {
        int idx = findResource(id);
        if (idx < 0) { cout << "Error: Invalid Resource ID.\n"; return false; }
        if (items[idx].isOccupied() && newStatus == "Unavailable") {
            cout << "Error: Resource is Occupied - cannot mark Unavailable. Release first.\n";
            return false;
        }
        items[idx].status = newStatus;
        saveToFile();
        return true;
    }

    Resource* getByID(const string& id) {
        int idx = findResource(id);
        return idx < 0 ? nullptr : &items[idx];
    }

    void display() const {
        if (isEmpty()) { cout << "No resources registered.\n"; return; }
        cout << "\n--- Resource Pool (Circular Queue) ---\n";
        cout << left << setw(14) << "ID"
                     << setw(10) << "Type"
                     << setw(14) << "Status"
                     << setw(10) << "Parcel"
                     << "Request\n";
        for (int i = 0; i < count; ++i) {
            int idx = (front + i) % capacity;
            items[idx].display();
        }
    }
};

#endif