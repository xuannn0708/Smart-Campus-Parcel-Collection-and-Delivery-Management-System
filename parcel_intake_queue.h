#ifndef PARCEL_INTAKE_QUEUE_H
#define PARCEL_INTAKE_QUEUE_H

#include "globals.h"
#include "parcel.h"

// ============================================================
// STEP 3: ParcelIntakeQueue — FIFO circular queue  [TASK 1]
// ============================================================
class ParcelIntakeQueue {
private:
    Parcel items[MAX_QUEUE_SIZE];
    int front;
    int rear;
    int count;

    // ---------- Persist the queue to file ----------
    void saveToFile() const {
        ofstream f(FILE_INTAKE, ios::trunc);
        if (!f.is_open()) {
            cerr << "Error: Unable to open file " << FILE_INTAKE
                 << " for writing.\n";
            return;
        }
        f << HEADER_INTAKE << "\n";
        for (int i = 0; i < count; ++i) {
            int index = (front + i) % MAX_QUEUE_SIZE;
            f << items[index].toFileLine() << "\n";
        }
        f.close();
    }

    // ---------- Load queue from file ----------
    void loadFromFile() {
        ifstream f(FILE_INTAKE);
        if (!f.is_open()) return;   // first run: no file yet

        string line;
        bool firstLine = true;
        while (getline(f, line)) {
            if (firstLine) { firstLine = false; continue; }//skip header
            if (line.empty()) continue;                   // skip blanks

            Parcel p;
            if (Parcel::fromFileLine(line, p)) {
                if (count < MAX_QUEUE_SIZE) {
                    rear = (rear + 1) % MAX_QUEUE_SIZE;
                    items[rear] = p;
                    count++;
                } else {
                    cerr << "[WARN] " << FILE_INTAKE
                         << " exceeds capacity; extra records ignored.\n";
                    break;
                }
            } else {
                cerr << "[WARN] Skipping malformed line in "
                     << FILE_INTAKE << "\n";
            }
        }
        f.close();
    }

public:
    // ---------- Constructor: restore from file ----------
    ParcelIntakeQueue() : front(0), rear(-1), count(0) {
        loadFromFile();
    }

    // ---------- State checks ----------
    bool isEmpty() const { return count == 0; }
    bool isFull()  const { return count == MAX_QUEUE_SIZE; }

    bool enqueue(const Parcel& p) {
        if (isFull()) {
            cout << "Error: Intake queue is full.\n";
            return false;
        }
        rear = (rear + 1) % MAX_QUEUE_SIZE;
        items[rear] = p;
        count++;
        saveToFile();
        return true;
    }

    bool dequeue(Parcel& p) {
        if (isEmpty()) {
            cout << "Error: Intake queue is empty.\n";
            return false;
        }
        p = items[front];
        front = (front + 1) % MAX_QUEUE_SIZE;
        count--;
        saveToFile();
        return true;
    }
    
    // ---------- Display all queued parcels ----------
    void display() const {
        if (isEmpty()) {
            cout << "Parcel Intake Queue is empty.\n";
            return;
        }
        cout << "\n--- Parcel Intake Queue (" << count << " waiting) ---\n";
        cout << left << setw(8)  << "ID"
                      << setw(18) << "Recipient"
                      << setw(14) << "Contact"
                      << setw(14) << "Company"
                      << setw(10) << "Type"
                      << setw(20) << "Date"
                      << setw(6)  << "Prio"
                      << "Status\n";
        int index = front;
        for (int i = 0; i < count; ++i) {
            items[index].display();
            index = (index + 1) % MAX_QUEUE_SIZE;
        }
    }

    int size() const { return count; }
};

#endif