#ifndef PARCEL_H
#define PARCEL_H

#include "globals.h"

// ============================================================
// STEP 2: Parcel class — shared data model [TASK 1]
// ============================================================
class Parcel {
public:
    int    parcelID;
    string recipientName;
    string recipientContact;
    string deliveryCompany;
    string parcelType;
    string arrivalDate;  // "YYYY-MM-DD HH:MM:SS"
    int    priority;    // 1 = High, 5 = Low
    string status;      // "Registered", "Collected", etc.

    Parcel() : parcelID(0), priority(5), status("None") {}

    Parcel(int id, string name, string contact, string company,
           string type, string date, int prio, string stat)
        : parcelID(id), recipientName(name), recipientContact(contact),
          deliveryCompany(company), parcelType(type),
          arrivalDate(date), priority(prio), status(stat) {}

    // ---------- Display one parcel in a table row ----------
    void display() const {
        cout << left << setw(8)  << parcelID
             << setw(18) << recipientName
             << setw(14) << recipientContact
             << setw(14) << deliveryCompany
             << setw(10) << parcelType
             << setw(20) << arrivalDate
             << setw(6)  << priority
             << status << endl;
    }

    // ---------- Serialize: one pipe-delimited line ----------
    // Format: id|name|contact|company|type|date|priority|status
    string toFileLine() const {
        ostringstream oss;   // ostringstream = in-memory output buffer
        oss << parcelID          << "|"
            << recipientName     << "|"
            << recipientContact  << "|"
            << deliveryCompany   << "|"
            << parcelType        << "|"
            << arrivalDate       << "|"
            << priority          << "|"
            << status;
        return oss.str();
    }

    // ---------- Deserialize: parse one pipe-delimited line ----------
    static bool fromFileLine(const string& line, Parcel& p) {
        if (line.empty()) return false;
        stringstream ss(line); // load the line into the stream
        string token;
        try {
            if (!getline(ss, token, '|') || token.empty()) return false;
            p.parcelID = stoi(token);
            if (!getline(ss, p.recipientName,    '|')) return false;
            if (!getline(ss, p.recipientContact, '|')) return false;
            if (!getline(ss, p.deliveryCompany,  '|')) return false;
            if (!getline(ss, p.parcelType,       '|')) return false;
            if (!getline(ss, p.arrivalDate,      '|')) return false;
            if (!getline(ss, token, '|') || token.empty()) return false;
            p.priority = stoi(token);
            if (!getline(ss, p.status,           '|')) return false;
            return true;
        }
        catch (const exception&) {
            return false;
        }
    }
};

#endif