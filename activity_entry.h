#ifndef ACTIVITY_ENTRY_H
#define ACTIVITY_ENTRY_H

#include "globals.h"

// ============================================================
// TASK 4: ActivityEntry — structured record for real undo
// ============================================================
class ActivityEntry {
public:
    int    sequence;
    string timestamp;
    int    parcelID;
    string actionType;
    string oldStatus;
    string newStatus;
    string resourceID;
    int    requestID;
    bool   reversible;
    bool   reversed;

    ActivityEntry()
        : sequence(0), parcelID(-1), requestID(0),
          reversible(false), reversed(false) {}

    ActivityEntry(int seq, const string& ts, int pid,
                  const string& action,
                  const string& oldS, const string& newS,
                  const string& resID, int rid,
                  bool rev)
        : sequence(seq), timestamp(ts), parcelID(pid),
          actionType(action), oldStatus(oldS), newStatus(newS),
          resourceID(resID), requestID(rid),
          reversible(rev), reversed(false) {}

    bool isReversible() const { return reversible && !reversed; }

    void display() const {
        cout << left << setw(6)  << ("#" + to_string(sequence))
                     << setw(21) << timestamp
                     << setw(8)  << (parcelID >= 0 ? "P" + to_string(parcelID) : "-")
                     << setw(14) << actionType
                     << setw(16) << oldStatus
                     << setw(16) << newStatus
                     << setw(12) << (resourceID.empty() ? "-" : resourceID)
                     << (reversible ? "[UNDO-able] " : "[permanent] ")
                     << (reversed   ? "[REVERSED]"  : "")
                     << "\n";
    }

    string toFileLine() const {
        ostringstream oss;
        oss << sequence    << "|"
            << timestamp   << "|"
            << parcelID    << "|"
            << actionType  << "|"
            << oldStatus   << "|"
            << newStatus   << "|"
            << resourceID  << "|"
            << requestID   << "|"
            << (reversible ? 1 : 0) << "|"
            << (reversed   ? 1 : 0);
        return oss.str();
    }

    static bool fromFileLine(const string& line, ActivityEntry& a) {
        if (line.empty()) return false;
        stringstream ss(line);
        string token;
        try {
            if (!getline(ss, token, '|') || token.empty()) return false;
            a.sequence = stoi(token);

            if (!getline(ss, a.timestamp,  '|')) return false;

            if (!getline(ss, token, '|')) return false;
            a.parcelID = token.empty() ? -1 : stoi(token);

            if (!getline(ss, a.actionType, '|')) return false;
            if (!getline(ss, a.oldStatus,  '|')) return false;
            if (!getline(ss, a.newStatus,  '|')) return false;
            if (!getline(ss, a.resourceID, '|')) return false;

            if (!getline(ss, token, '|')) token = "0";
            a.requestID = token.empty() ? 0 : stoi(token);

            if (!getline(ss, token, '|')) token = "0";
            a.reversible = (token == "1");

            if (!getline(ss, token, '|')) token = "0";
            a.reversed = (token == "1");

            return true;
        }
        catch (const exception&) { return false; }
    }
};

#endif