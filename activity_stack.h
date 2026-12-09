#ifndef ACTIVITY_STACK_H
#define ACTIVITY_STACK_H

#include "globals.h"
#include "activity_entry.h"

// ============================================================
// TASK 4: ActivityStack — stack of structured ActivityEntry
// ============================================================
class ActivityStack {
private:
    ActivityEntry items[MAX_STACK];
    int           top;

    void saveToFile() const {
        ofstream f(FILE_ACTIVITIES, ios::trunc);
        if (!f.is_open()) { cerr << "Error: Cannot write " << FILE_ACTIVITIES << "\n"; return; }
        f << HEADER_ACTIVITIES << "\n";
        for (int i = 0; i <= top; ++i)
            f << items[i].toFileLine() << "\n";
        f.close();
    }

    void loadFromFile() {
        ifstream f(FILE_ACTIVITIES);
        if (!f.is_open()) return;
        string line; bool firstLine = true;
        while (getline(f, line)) {
            if (firstLine) { firstLine = false; continue; }
            if (line.empty()) continue;
            ActivityEntry a;
            if (ActivityEntry::fromFileLine(line, a)) {
                if (top < MAX_STACK - 1) items[++top] = a;
                else {
                    for (int i = 0; i < MAX_STACK - 1; ++i) items[i] = items[i + 1];
                    items[MAX_STACK - 1] = a;
                }
            }
        }
        f.close();
    }

public:
    ActivityStack() : top(-1) { loadFromFile(); }

    bool isEmpty() const { return top == -1; }
    bool isFull()  const { return top == MAX_STACK - 1; }
    int  size()    const { return top + 1; }

    bool push(const ActivityEntry& a) {
        if (isFull()) {
            for (int i = 0; i < MAX_STACK - 1; ++i) items[i] = items[i + 1];
            items[MAX_STACK - 1] = a;
        } else {
            items[++top] = a;
        }
        saveToFile();
        return true;
    }

    bool pop(ActivityEntry& out) {
        if (isEmpty()) return false;
        out = items[top--];
        saveToFile();
        return true;
    }

    // Find the most recent reversible entry for a parcel.
    // Reports the exact failure cause through a status string.
    ActivityEntry* findLatestReversibleFor(int parcelID, string& reason) {
        if (isEmpty()) {
            reason = "No activity history exists.";
            return nullptr;
        }
        bool parcelFound = false;
        for (int i = top; i >= 0; --i) {
            if (items[i].parcelID != parcelID) continue;
            parcelFound = true;
            if (items[i].reversed) continue;
            if (!items[i].reversible) continue;
            return &items[i];
        }
        if (!parcelFound)      reason = "Invalid parcel ID - no history for this parcel.";
        else                   reason = "Latest activity for this parcel is not reversible or already reversed.";
        return nullptr;
    }

    bool markReversed(int sequence) {
        for (int i = 0; i <= top; ++i) {
            if (items[i].sequence == sequence) {
                items[i].reversed = true;
                saveToFile();
                return true;
            }
        }
        return false;
    }

    ActivityEntry* latestFor(int parcelID) {
        for (int i = top; i >= 0; --i)
            if (items[i].parcelID == parcelID) return &items[i];
        return nullptr;
    }

    void displayRecent(int n = 15) const {
        if (isEmpty()) { cout << "No activities recorded.\n"; return; }
        cout << "\n--- Recent Activities (most recent first) ---\n";
        int shown = 0;
        for (int i = top; i >= 0 && shown < n; --i, ++shown)
            items[i].display();
    }

    void displayForParcel(int parcelID) const {
        bool found = false;
        for (int i = 0; i <= top; ++i) {
            if (items[i].parcelID == parcelID) {
                if (!found) {
                    cout << "\n--- History for parcel P" << parcelID
                         << " (oldest first) ---\n";
                    found = true;
                }
                items[i].display();
            }
        }
        if (!found) cout << "No activities for parcel P" << parcelID << ".\n";
    }
};

#endif