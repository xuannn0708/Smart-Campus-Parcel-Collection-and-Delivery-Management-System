#ifndef SERVICE_REQUEST_H
#define SERVICE_REQUEST_H

#include "globals.h"

// ============================================================
// TASK 2: ServiceRequest — first-class entity with its own ID
// ============================================================
class ServiceRequest {
public:
    int    requestID;
    int    parcelID;
    string recipientName;
    string serviceType;
    int    urgency;
    string requestDateTime;
    string status;              // Awaiting, InProgress, Completed, Cancelled
    string assignedResource;

    ServiceRequest()
        : requestID(0), parcelID(0), urgency(3), status("Awaiting"),
          assignedResource("") {}

    ServiceRequest(int rid, int pid, const string& rname,
                   const string& svc, int urg,
                   const string& dt, const string& st)
        : requestID(rid), parcelID(pid), recipientName(rname),
          serviceType(svc), urgency(urg), requestDateTime(dt),
          status(st), assignedResource("") {}

    // Priority rule (documented):
    //   1. Lower urgency number first (1 = most urgent)
    //   2. Same urgency -> earlier requestID first (FIFO tiebreak)
    bool operator<(const ServiceRequest& o) const {
        if (urgency != o.urgency) return urgency < o.urgency;
        return requestID < o.requestID;
    }

    // Equivalent processing conditions check: two requests are "equivalent"
    // if they target the same parcel with the same service type.
    bool isEquivalentTo(const ServiceRequest& o) const {
        return parcelID == o.parcelID && serviceType == o.serviceType;
    }

    bool isPending() const { return status == "Awaiting" || status == "Pending"; }
    bool isFinal()   const { return status == "Completed" ||
                                    status == "Cancelled"; }

    void display() const {
        cout << left << setw(8)  << ("R" + to_string(requestID))
             << setw(8)  << ("P" + to_string(parcelID))
             << setw(18) << recipientName
             << setw(18) << serviceType
             << setw(8)  << urgency
             << setw(20) << requestDateTime
             << setw(13) << status
             << assignedResource << "\n";
    }

    string toFileLine() const {
        ostringstream oss;
        oss << requestID        << "|"
            << parcelID         << "|"
            << recipientName    << "|"
            << serviceType      << "|"
            << urgency          << "|"
            << requestDateTime  << "|"
            << status           << "|"
            << assignedResource;
        return oss.str();
    }

    static bool fromFileLine(const string& line, ServiceRequest& r) {
        if (line.empty()) return false;
        stringstream ss(line);
        string token;
        try {
            if (!getline(ss, token, '|') || token.empty()) return false;
            r.requestID = stoi(token);

            if (!getline(ss, token, '|') || token.empty()) return false;
            r.parcelID = stoi(token);

            if (!getline(ss, r.recipientName,   '|')) return false;
            if (!getline(ss, r.serviceType,     '|')) return false;

            if (!getline(ss, token, '|') || token.empty()) return false;
            r.urgency = stoi(token);

            if (!getline(ss, r.requestDateTime, '|')) return false;
            if (!getline(ss, r.status,          '|')) return false;
            if (!getline(ss, r.assignedResource,'|')) r.assignedResource = "";

            return true;
        }
        catch (const exception&) { return false; }
    }
};

#endif