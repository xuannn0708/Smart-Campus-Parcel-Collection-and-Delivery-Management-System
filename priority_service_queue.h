#ifndef PRIORITY_SERVICE_QUEUE_H
#define PRIORITY_SERVICE_QUEUE_H

#include "globals.h"
#include "service_request.h"

// ============================================================
// TASK 2: PriorityServiceQueue — Min-Heap of ServiceRequest
// Rule: lower urgency first, then lower requestID (FIFO tiebreak)
// ============================================================
class PriorityServiceQueue {
private:
    ServiceRequest heap[MAX_PRIORITY_SIZE];
    int            size_;

    void swapReq(ServiceRequest& a, ServiceRequest& b) {
        ServiceRequest t = a; a = b; b = t;
    }

    void heapifyUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (heap[i] < heap[parent]) {
                swapReq(heap[i], heap[parent]);
                i = parent;
            } else break;
        }
    }

    void heapifyDown(int i) {
        while (true) {
            int l = 2 * i + 1, r = 2 * i + 2, best = i;
            if (l < size_ && heap[l] < heap[best]) best = l;
            if (r < size_ && heap[r] < heap[best]) best = r;
            if (best == i) break;
            swapReq(heap[i], heap[best]);
            i = best;
        }
    }

    void saveToFile() const {
        ofstream f(FILE_SERVICE, ios::trunc);
        if (!f.is_open()) { cerr << "Error: Cannot write " << FILE_SERVICE << "\n"; return; }
        f << HEADER_SERVICE << "\n";
        for (int i = 0; i < size_; ++i)
            f << heap[i].toFileLine() << "\n";
        f.close();
    }

    void loadFromFile() {
        ifstream f(FILE_SERVICE);
        if (!f.is_open()) return;
        string line; bool firstLine = true;
        while (getline(f, line)) {
            if (firstLine) { firstLine = false; continue; }
            if (line.empty()) continue;
            ServiceRequest r;
            if (ServiceRequest::fromFileLine(line, r) &&
                size_ < MAX_PRIORITY_SIZE) {
                if (r.status == "Pending") r.status = "Awaiting";
                heap[size_] = r;
                heapifyUp(size_);
                size_++;
            }
        }
        f.close();
    }

public:
    PriorityServiceQueue() : size_(0) { loadFromFile(); }

    bool isEmpty() const { return size_ == 0; }
    bool isFull()  const { return size_ == MAX_PRIORITY_SIZE; }
    int  size()    const { return size_; }

    bool containsRequestID(int requestID) const {
        for (int i = 0; i < size_; ++i)
            if (heap[i].requestID == requestID) return true;
        return false;
    }

    // ---------- Duplicate detection (before insert) ----------
    // Two requests are duplicates if they target the same parcel with the
    // same service type and the existing one is still pending.
    bool hasEquivalentPending(const ServiceRequest& r) const {
        for (int i = 0; i < size_; ++i) {
            if (heap[i].isPending() && heap[i].isEquivalentTo(r)) return true;
        }
        return false;
    }

    bool insert(const ServiceRequest& r) {
        if (isFull()) { cout << "Error: Priority service queue is full.\n"; return false; }
        if (hasEquivalentPending(r)) {
            cout << "Error: Duplicate request - equivalent request already pending.\n";
            return false;
        }
        heap[size_] = r;
        heapifyUp(size_);
        size_++;
        saveToFile();
        return true;
    }

    // Ignore duplicate check (used for reinsert after undo)
    bool forceInsert(const ServiceRequest& r) {
        if (isFull()) return false;
        heap[size_] = r;
        heapifyUp(size_);
        size_++;
        saveToFile();
        return true;
    }

    bool extractMin(ServiceRequest& out) {
        if (isEmpty()) { cout << "Error: Priority service queue is empty.\n"; return false; }
        out = heap[0];
        heap[0] = heap[size_ - 1];
        size_--;
        if (size_ > 0) heapifyDown(0);
        saveToFile();
        return true;
    }

    bool peek(ServiceRequest& out) const {
        if (isEmpty()) return false;
        out = heap[0];
        return true;
    }

    void display() const {
        if (isEmpty()) {
            cout << "Priority service queue is empty.\n";
            return;
        }
        cout << "\n--- Priority Service Queue (" << size_ << " requests, heap order) ---\n";
        cout << left << setw(8)  << "ReqID"
                      << setw(8)  << "Parcel"
                      << setw(18) << "Recipient"
                      << setw(18) << "Service"
                      << setw(8)  << "Urg"
                      << setw(20) << "Created"
                      << setw(13) << "Status"
                      << "Resource\n";
        for (int i = 0; i < size_; ++i) heap[i].display();
    }
};

#endif