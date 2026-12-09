#ifndef RESOURCE_H
#define RESOURCE_H

#include "globals.h"

// ============================================================
// TASK 3: Resource — Counter or Rider
// ============================================================
class Resource {
public:
    string resourceID;
    string type;               // "Counter" or "Rider"
    string status;             // "Available" / "Occupied" / "Unavailable"
    int    assignedParcelID;
    int    assignedRequestID;

    Resource() : assignedParcelID(0), assignedRequestID(0),
                 status("Available"), type("Counter") {}

    Resource(const string& id, const string& t)
        : resourceID(id), type(t), status("Available"),
          assignedParcelID(0), assignedRequestID(0) {}

    bool isAvailable()   const { return status == "Available"; }
    bool isOccupied()    const { return status == "Occupied"; }
    bool isUnavailable() const { return status == "Unavailable"; }

    void display() const {
        string ap = assignedParcelID  ? ("P" + to_string(assignedParcelID))  : "-";
        string ar = assignedRequestID ? ("R" + to_string(assignedRequestID)) : "-";
        cout << left << setw(14) << resourceID
                     << setw(10) << type
                     << setw(14) << status
                     << setw(10) << ap
                     << ar << "\n";
    }

    string toFileLine() const {
        ostringstream oss;
        oss << resourceID          << "|"
            << type                << "|"
            << status              << "|"
            << assignedParcelID    << "|"
            << assignedRequestID;
        return oss.str();
    }

    static bool fromFileLine(const string& line, Resource& r) {
        if (line.empty()) return false;
        stringstream ss(line);
        string token;
        try {
            if (!getline(ss, r.resourceID, '|')) return false;
            if (!getline(ss, r.type,       '|')) return false;
            if (!getline(ss, r.status,     '|')) return false;

            if (!getline(ss, token, '|')) token = "0";
            r.assignedParcelID = token.empty() ? 0 : stoi(token);

            if (!getline(ss, token, '|')) token = "0";
            r.assignedRequestID = token.empty() ? 0 : stoi(token);

            return true;
        }
        catch (const exception&) { return false; }
    }
};

#endif