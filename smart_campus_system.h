#ifndef SMART_CAMPUS_SYSTEM_H
#define SMART_CAMPUS_SYSTEM_H

#include "globals.h"
#include "parcel.h"
#include "parcel_intake_queue.h"
#include "parcel_bst.h"
#include "service_request.h"
#include "priority_service_queue.h"
#include "resource.h"
#include "resource_circular_queue.h"
#include "activity_entry.h"
#include "activity_stack.h"

// ============================================================
// SmartCampusParcelSystem — integrated controller for Tasks 1-5
// ============================================================
class SmartCampusParcelSystem {
private:
    // ---- Shared data structures ----
    ParcelIntakeQueue     intakeQueue;      // Task 1
    ParcelBST             parcelBST;        // Task 1 / 5
    PriorityServiceQueue  serviceQueue;     // Task 2
    ResourceCircularQueue resourcePool;     // Task 3
    ActivityStack         activityLog;      // Task 4

    // ---- Request table (Task 2) ----
    ServiceRequest requests[MAX_REQUESTS];
    int            requestCount;

    // ---- ID counters ----
    int nextParcelID;
    int nextRequestID;
    int nextActivitySeq;

    // ============================================================
    // Validation helpers
    // ============================================================
    int validateInt(const string& prompt, int minVal, int maxVal) {
        int val;
        while (true) {
            cout << prompt;
            if (cin >> val && val >= minVal && val <= maxVal) {
                cin.ignore();
                return val;
            }
            cout << "Error: Invalid input. Enter between "
                 << minVal << " and " << maxVal << ".\n";
            cin.clear();
            cin.ignore(10000, '\n');
        }
    }

    string validateString(const string& prompt) {
        string s;
        while (true) {
            cout << prompt;
            getline(cin, s);
            if (!s.empty()) return s;
            cout << "Error: Input cannot be empty.\n";
        }
    }

    string currentDateTime() {
        time_t now = time(0);
        char buf[100];
        tm* ltm = localtime(&now);
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", ltm);
        return string(buf);
    }

    // ============================================================
    // ID generators (survive restart)
    // ============================================================
    int generateNextParcelID() {
        int maxID = 1000;
        ifstream f(FILE_PARCELS);
        if (f) {
            string line; bool firstLine = true;
            while (getline(f, line)) {
                if (firstLine) { firstLine = false; continue; }
                if (line.empty()) continue;
                Parcel p;
                if (Parcel::fromFileLine(line, p) && p.parcelID > maxID)
                    maxID = p.parcelID;
            }
            f.close();
        }
        return maxID + 1;
    }

    int generateNextRequestID() {
        int maxID = 2000;
        ifstream f(FILE_REQUESTS);
        if (f) {
            string line; bool firstLine = true;
            while (getline(f, line)) {
                if (firstLine) { firstLine = false; continue; }
                if (line.empty()) continue;
                ServiceRequest r;
                if (ServiceRequest::fromFileLine(line, r) && r.requestID > maxID)
                    maxID = r.requestID;
            }
            f.close();
        }
        return maxID + 1;
    }

    int generateNextActivitySeq() {
        int maxSeq = 0;
        ifstream f(FILE_ACTIVITIES);
        if (f) {
            string line; bool firstLine = true;
            while (getline(f, line)) {
                if (firstLine) { firstLine = false; continue; }
                if (line.empty()) continue;
                ActivityEntry a;
                if (ActivityEntry::fromFileLine(line, a) && a.sequence > maxSeq)
                    maxSeq = a.sequence;
            }
            f.close();
        }
        return maxSeq + 1;
    }

    // ============================================================
    // Request table persistence
    // ============================================================
    void saveRequests() {
        ofstream f(FILE_REQUESTS, ios::trunc);
        if (!f.is_open()) return;
        f << HEADER_REQUESTS << "\n";
        for (int i = 0; i < requestCount; ++i)
            f << requests[i].toFileLine() << "\n";
        f.close();
    }

    void loadRequests() {
        ifstream f(FILE_REQUESTS);
        if (!f.is_open()) return;
        string line; bool firstLine = true;
        bool migratedLegacyStatus = false;
        while (getline(f, line)) {
            if (firstLine) { firstLine = false; continue; }
            if (line.empty()) continue;
            ServiceRequest r;
            if (ServiceRequest::fromFileLine(line, r) &&
                requestCount < MAX_REQUESTS) {
                if (r.status == "Pending") {
                    r.status = "Awaiting";
                    migratedLegacyStatus = true;
                }
                requests[requestCount++] = r;
            }
        }
        f.close();
        if (migratedLegacyStatus) saveRequests();
    }

    void restorePendingRequestsToQueue() {
        for (int i = 0; i < requestCount; ++i) {
            const ServiceRequest& request = requests[i];
            if (request.status != "Awaiting" ||
                serviceQueue.containsRequestID(request.requestID))
                continue;

            if (!serviceQueue.forceInsert(request)) {
                cerr << "Error: Cannot restore pending request R"
                     << request.requestID
                     << " because the priority service queue is full.\n";
            }
        }
    }

    ServiceRequest* findRequest(int reqID) {
        for (int i = 0; i < requestCount; ++i)
            if (requests[i].requestID == reqID) return &requests[i];
        return nullptr;
    }

    ServiceRequest* activeRequestFor(int parcelID) {
        for (int i = 0; i < requestCount; ++i) {
            if (requests[i].parcelID == parcelID &&
                (requests[i].status == "Awaiting" ||
                 requests[i].status == "InProgress")) {
                return &requests[i];
            }
        }
        return nullptr;
    }

    // ============================================================
    // Activity log helper (Task 4)
    // ============================================================
    void log(int parcelID, const string& action,
             const string& oldStatus, const string& newStatus,
             const string& resourceID, int reqID,
             bool reversible) {
        ActivityEntry e(nextActivitySeq++,
                        currentDateTime(),
                        parcelID, action,
                        oldStatus, newStatus,
                        resourceID, reqID,
                        reversible);
        activityLog.push(e);
    }

    // ============================================================
    // Resource bootstrap
    // ============================================================
    void bootstrapResourcesIfEmpty() {
        if (resourcePool.size() == 0) {
            resourcePool.addResource("Counter-A", "Counter");
            resourcePool.addResource("Counter-B", "Counter");
            resourcePool.addResource("Counter-C", "Counter");
            resourcePool.addResource("Rider-Ali",  "Rider");
            resourcePool.addResource("Rider-Siti", "Rider");
            resourcePool.addResource("Rider-Raju", "Rider");
            log(-1, "Bootstrap", "-", "ResourcesSeeded", "", 0, false);
        }
    }

public:
    // ============================================================
    // Constructor
    // ============================================================
    SmartCampusParcelSystem()
        : requestCount(0),
          nextParcelID(0), nextRequestID(0), nextActivitySeq(1) {
        loadRequests();
        restorePendingRequestsToQueue();
        nextParcelID    = generateNextParcelID();
        nextRequestID   = generateNextRequestID();
        nextActivitySeq = generateNextActivitySeq();

        bootstrapResourcesIfEmpty();
        log(-1, "Init", "-", "SystemInitialised", "", 0, false);
    }

    // ============================================================
    // TASK 1 — Register / Search / Sort / Update / Remove
    // ============================================================
    void registerParcel() {
        cout << "\n===== REGISTER NEW PARCEL =====\n";
        string name    = validateString("Recipient Name    : ");
        string contact = validateString("Recipient Contact : ");
        string company = validateString("Delivery Company  : ");

        cout << "Parcel Type (1=Document, 2=Small, 3=Medium, 4=Large, 5=Fragile):\n";
        int typeChoice = validateInt("Choice: ", 1, 5);
        string types[] = {"","Document","Small","Medium","Large","Fragile"};
        string ptype = types[typeChoice];

        int prio = validateInt("Priority (1=Highest .. 5=Lowest): ", 1, 5);
        int id = nextParcelID++;

        Parcel p(id, name, contact, company, ptype,
                 currentDateTime(), prio, "Registered");

        if (parcelBST.insert(p)) {
            intakeQueue.enqueue(p);
            log(id, "Register", "-", "Registered", "", 0, false);
            cout << "SUCCESS: Parcel P" << id << " registered.\n";
        }
    }

    void displayAllParcels() { parcelBST.displayInOrder(); }
    void displayIntake()     { intakeQueue.display(); }

    void searchParcel() {
        cout << "\n===== SEARCH PARCEL =====\n";
        int id = validateInt("Enter Parcel ID: ", 1, 999999);
        Parcel* p = parcelBST.search(id);
        if (!p) { cout << "ERROR: Parcel ID " << id << " not found.\n"; return; }

        cout << "\n--- Parcel Found ---\n";
        cout << left << setw(15) << "Parcel ID" << p->parcelID         << "\n"
                     << setw(15) << "Recipient" << p->recipientName    << "\n"
                     << setw(15) << "Contact"   << p->recipientContact << "\n"
                     << setw(15) << "Company"   << p->deliveryCompany  << "\n"
                     << setw(15) << "Type"      << p->parcelType       << "\n"
                     << setw(15) << "Arrival"   << p->arrivalDate      << "\n"
                     << setw(15) << "Priority"  << p->priority         << "\n"
                     << setw(15) << "Status"    << p->status           << "\n";

        ServiceRequest* r = activeRequestFor(id);
        if (r) cout << setw(15) << "Active Req" << "R" << r->requestID
                    << " (" << r->serviceType << ", " << r->status << ")\n";
    }

    // ----- Sort & process: creates a Task 2 request -----
    void processNextIntake() {
        cout << "\n===== PROCESS NEXT INTAKE PARCEL =====\n";
        Parcel p;
        if (!intakeQueue.dequeue(p)) {
            cout << "INFO: No parcels waiting for processing.\n";
            return;
        }

        cout << "Processing Parcel ID P" << p.parcelID
             << " (" << p.recipientName << ")\n";
        cout << "Select next action:\n"
             << "  1. Ready for Collection\n"
             << "  2. Out for Delivery\n"
             << "  3. Special Handling\n"
             << "  4. Return to Sender\n"
             << "  5. Hold for Investigation\n";

        int choice = validateInt("Choice: ", 1, 5);
        string oldStatus = p.status;
        string serviceType;

        switch (choice) {
            case 1: p.status = "ReadyForCollection"; serviceType = "Collection";     break;
            case 2: p.status = "OutForDelivery";     serviceType = "Delivery";       break;
            case 3: p.status = "SpecialHandling";    serviceType = "SpecialHandling";break;
            case 4: p.status = "Returned";           serviceType = "ReturnToSender"; break;
            case 5: p.status = "OnHold";             serviceType = "";               break;
        }

        parcelBST.updateRecord(p.parcelID, p.status, -1, "");

        if (!serviceType.empty()) {
            ServiceRequest r(nextRequestID++, p.parcelID, p.recipientName,
                             serviceType, p.priority, currentDateTime(),
                             "Awaiting");

            // Duplicate/equivalent rejection handled inside insert()
            if (!serviceQueue.insert(r)) {
                cout << "ERROR: Service request rejected (duplicate or full queue).\n";
                // Roll back the parcel's status
                parcelBST.updateRecord(p.parcelID, oldStatus, -1, "");
                // Re-enqueue for reprocessing
                Parcel back;
                if (parcelBST.search(p.parcelID)) {
                    back = *parcelBST.search(p.parcelID);
                    intakeQueue.enqueue(back);
                }
                return;
            }

            requests[requestCount++] = r;
            saveRequests();

            log(p.parcelID, "CreateRequest", oldStatus, p.status,
                "", r.requestID, true);

            cout << "SUCCESS: Parcel P" << p.parcelID
                 << " sorted -> " << p.status
                 << " | Request R" << r.requestID << " created.\n";
        } else {
            log(p.parcelID, "Sort-Hold", oldStatus, p.status,
                "", 0, true);
            cout << "SUCCESS: Parcel P" << p.parcelID
                 << " sorted -> " << p.status << "\n";
        }
    }

    void updateParcel() {
        cout << "\n===== UPDATE PARCEL =====\n";
        int id = validateInt("Enter Parcel ID to update: ", 1, 999999);
        Parcel* p = parcelBST.search(id);
        if (!p) { cout << "ERROR: Parcel not found.\n"; return; }

        cout << "1. Update Status\n2. Update Priority\n3. Update Contact\n";
        int c = validateInt("Choice: ", 1, 3);
        string newStatus = ""; int newPriority = -1; string newContact = "";
        if (c == 1)      newStatus   = validateString("New Status: ");
        else if (c == 2) newPriority = validateInt("New Priority (1-5): ", 1, 5);
        else             newContact  = validateString("New Contact: ");

        string oldStatus = p->status;

        if (!parcelBST.updateRecord(id, newStatus, newPriority, newContact)) {
            cout << "ERROR: Update refused - record no longer exists.\n";
            return;
        }

        if (!newStatus.empty() && newStatus != oldStatus)
            log(id, "UpdateStatus", oldStatus, newStatus, "", 0, false);
        else
            log(id, "UpdateDetails", oldStatus, oldStatus, "", 0, false);

        cout << "SUCCESS: Parcel updated.\n";
    }

    void removeParcel() {
        cout << "\n===== REMOVE PARCEL =====\n";
        int id = validateInt("Enter Parcel ID to remove: ", 1, 999999);
        Parcel* p = parcelBST.search(id);
        if (!p) { cout << "ERROR: Parcel not found.\n"; return; }

        string status = p->status;
        if (parcelBST.remove(id)) {
            log(id, "Remove", status, "-", "", 0, false);
            cout << "SUCCESS: Parcel removed.\n";
        }
    }

    // ============================================================
    // TASK 2 — Priority Service
    // ============================================================
    void displayServiceQueue() { serviceQueue.display(); }

    void displayAllRequests() {
        if (requestCount == 0) {
            cout << "No service requests created yet.\n";
            return;
        }
        cout << "\n--- All Service Requests ---\n";
        cout << left << setw(8)  << "ReqID"
                      << setw(8)  << "Parcel"
                      << setw(18) << "Recipient"
                      << setw(18) << "Service"
                      << setw(8)  << "Urg"
                      << setw(20) << "Created"
                      << setw(13) << "Status"
                      << "Resource\n";
        for (int i = 0; i < requestCount; ++i) requests[i].display();
    }

    void serveNextPriorityParcel() {
        cout << "\n===== SERVE NEXT PRIORITY REQUEST =====\n";
        ServiceRequest r;
        if (!serviceQueue.extractMin(r)) {
            cout << "INFO: No pending requests.\n";
            return;
        }
        ServiceRequest* tbl = findRequest(r.requestID);
        if (!tbl || tbl->status != "Awaiting") {
            cout << "INFO: The top request was no longer pending (skipped).\n";
            return;
        }

        cout << "Serving Request R" << r.requestID
             << " | Parcel P" << r.parcelID
             << " | Service " << r.serviceType
             << " | Urgency " << r.urgency << "\n";

        string needed = (r.serviceType == "Collection" ||
                         r.serviceType == "SpecialHandling") ? "Counter" : "Rider";

        string assigned;
        if (!resourcePool.assignResource(needed, r.parcelID, r.requestID, assigned)) {
            // No resource available - re-queue with elevated urgency
            if (r.urgency > 1) r.urgency--;
            serviceQueue.forceInsert(r);
            cout << "INFO: No " << needed << " available. Request re-queued"
                 << " with urgency " << r.urgency << ".\n";
            return;
        }

        tbl->status = "InProgress";
        tbl->assignedResource = assigned;
        saveRequests();

        log(r.parcelID, "Assign", "Awaiting", "InProgress",
            assigned, r.requestID, true);

        cout << "Assigned resource: " << assigned << "\n";

        cout << "Outcome:\n"
             << "  1. Completed (delivered/collected)\n"
             << "  2. Returned\n"
             << "  3. Cancelled\n"
             << "  4. Missing\n";
        int outcome = validateInt("Choice: ", 1, 4);
        string newStatus, parcelStatus;

        switch (outcome) {
            case 1:
                newStatus = "Completed";
                parcelStatus = (r.serviceType == "Collection" ||
                                r.serviceType == "SpecialHandling")
                                 ? "Collected" : "Delivered";
                break;
            case 2: newStatus = "Completed"; parcelStatus = "Returned"; break;
            case 3: newStatus = "Cancelled"; parcelStatus = "OnHold";   break;
            case 4: newStatus = "Cancelled"; parcelStatus = "Missing";  break;
        }

        Parcel* p = parcelBST.search(r.parcelID);
        string prevStatus = p ? p->status : "?";
        if (p) parcelBST.updateRecord(r.parcelID, parcelStatus, -1, "");

        tbl->status = newStatus;
        saveRequests();

        log(r.parcelID, "Complete", prevStatus, parcelStatus,
            assigned, r.requestID, false);

        cout << "SUCCESS: Request R" << r.requestID
             << " -> " << newStatus
             << " | Parcel P" << r.parcelID
             << " -> " << parcelStatus << "\n"
             << "INFO: Resource " << assigned
             << " remains occupied. Use option 14 to release it.\n";
    }

    void cancelActiveRequest() {
        cout << "\n===== CANCEL A REQUEST =====\n";
        int rid = validateInt("Enter Request ID (numeric part): ", 1, 999999);
        ServiceRequest* r = findRequest(rid);
        if (!r) { cout << "ERROR: Request not found.\n"; return; }
        if (r->status == "Completed") {
            cout << "ERROR: Cannot cancel a completed request.\n"; return;
        }
        if (r->status == "Cancelled") {
            cout << "INFO: Request already cancelled.\n"; return;
        }

        string prev = r->status;
        string res  = r->assignedResource;

        if (r->status == "InProgress" && !res.empty())
            resourcePool.releaseResource(res);

        r->status = "Cancelled";
        r->assignedResource = "";
        saveRequests();

        Parcel* p = parcelBST.search(r->parcelID);
        if (p) parcelBST.updateRecord(r->parcelID, "OnHold", -1, "");

        log(r->parcelID, "CancelRequest", prev, "Cancelled",
            res, r->requestID, false);

        cout << "SUCCESS: Request R" << rid << " cancelled.\n";
    }

    // ============================================================
    // TASK 3 — Resources
    // ============================================================
    void displayResources() { resourcePool.display(); }

    void addResource() {
        cout << "\n===== ADD RESOURCE =====\n";
        string id = validateString("Resource ID (e.g. Counter-D / Rider-X): ");
        int t = validateInt("Type (1=Counter, 2=Rider): ", 1, 2);
        string type = (t == 1) ? "Counter" : "Rider";
        if (resourcePool.addResource(id, type)) {
            log(-1, "AddResource", "-", type, id, 0, false);
            cout << "SUCCESS: " << type << " " << id << " registered.\n";
        }
    }

    void releaseResourceManually() {
        cout << "\n===== RELEASE RESOURCE =====\n";
        resourcePool.display();
        string id = validateString("Resource ID to release: ");
        Resource* r = resourcePool.getByID(id);
        if (!r) { cout << "ERROR: Invalid Resource ID.\n"; return; }
        if (r->isUnavailable()) {
            cout << "ERROR: Resource is Unavailable - cannot be released.\n"; return;
        }
        if (!r->isOccupied()) {
            cout << "INFO: Resource is not occupied - nothing to release.\n"; return;
        }
        if (resourcePool.releaseResource(id)) {
            log(-1, "ReleaseResource", "Occupied", "Available", id, 0, false);
            cout << "SUCCESS: " << id << " released.\n";
        }
    }

    void updateResourceStatus() {
        cout << "\n===== UPDATE RESOURCE STATUS =====\n";
        resourcePool.display();
        string id = validateString("Resource ID: ");
        Resource* r = resourcePool.getByID(id);
        if (!r) { cout << "ERROR: Resource not found.\n"; return; }
        if (r->isOccupied()) {
            cout << "WARN: Resource is currently occupied. Release first.\n";
            return;
        }
        cout << "1. Available\n2. Unavailable\n";
        int c = validateInt("Choice: ", 1, 2);
        string ns = (c == 1) ? "Available" : "Unavailable";
        string old = r->status;
        if (!resourcePool.setStatus(id, ns)) {
            cout << "ERROR: Status change refused.\n";
            return;
        }
        log(-1, "UpdateResource", old, ns, id, 0, false);
        cout << "SUCCESS: " << id << " -> " << ns << "\n";
    }

    // ============================================================
    // TASK 4 — Activity log
    // ============================================================
    void displayActivities() { activityLog.displayRecent(15); }

    void displayParcelHistory() {
        int id = validateInt("Enter Parcel ID: ", 1, 999999);
        activityLog.displayForParcel(id);
    }

    void reviewLastActivity() {
        int id = validateInt("Enter Parcel ID: ", 1, 999999);
        ActivityEntry* e = activityLog.latestFor(id);
        if (!e) { cout << "No activity for that parcel.\n"; return; }
        cout << "\nLatest activity for P" << id << ":\n";
        e->display();
    }

    // ---------- REAL UNDO ----------
    void undoLastActivity() {
        cout << "\n===== UNDO RECENT ACTIVITY =====\n";
        int id = validateInt("Enter Parcel ID: ", 1, 999999);

        string reason;
        ActivityEntry* e = activityLog.findLatestReversibleFor(id, reason);
        if (!e) {
            cout << "INFO: " << reason << "\n";
            return;
        }

        // Copy everything we need BEFORE we push a new log entry
        int    seq     = e->sequence;
        string actType = e->actionType;
        string oldS    = e->oldStatus;
        string newS    = e->newStatus;
        string resID   = e->resourceID;
        int    reqID   = e->requestID;

        cout << "\nMost recent reversible activity:\n";
        e->display();

        if (!validateInt("1=Undo it, 0=Cancel: ", 0, 1)) {
            cout << "Cancelled.\n"; return;
        }

        Parcel* p = parcelBST.search(id);
        if (!p) { cout << "ERROR: Parcel no longer exists. Cannot undo.\n"; return; }

        // Case 1 - Sort / Hold / Status change
        if (actType == "Sort-Hold" || actType == "UpdateStatus") {
            if (p->status != newS) {
                cout << "ERROR: Parcel status changed; undo would leave an invalid status.\n";
                return;
            }
            parcelBST.updateRecord(id, oldS, -1, "");
        }
        // Case 2 - CreateRequest
        else if (actType == "CreateRequest") {
            if (p->status != newS) {
                cout << "ERROR: Parcel status changed; undo would leave an invalid status.\n";
                return;
            }
            ServiceRequest* r = findRequest(reqID);
            if (!r || r->status != "Awaiting") {
                cout << "ERROR: Request is not Awaiting; cannot undo.\n";
                return;
            }
            r->status = "Cancelled";
            saveRequests();
            parcelBST.updateRecord(id, oldS, -1, "");
        }
        // Case 3 - Assign
        else if (actType == "Assign") {
            ServiceRequest* r = findRequest(reqID);
            if (!r || r->status != "InProgress") {
                cout << "ERROR: Request already processed; cannot undo.\n";
                return;
            }
            resourcePool.releaseResource(resID);
            r->status = "Awaiting";
            r->assignedResource = "";
            saveRequests();

            ServiceRequest copy = *r;
            serviceQueue.forceInsert(copy);

            parcelBST.updateRecord(id, oldS, -1, "");
        }
        else {
            cout << "INFO: This action (" << actType << ") cannot be undone.\n";
            return;
        }

        activityLog.markReversed(seq);
        log(id, "Undo", newS, oldS, "", reqID, false);

        cout << "SUCCESS: Activity #" << seq << " undone.\n";
    }

    // ============================================================
    // TASK 5 — Category filter (BST traversal)
    // ============================================================
    void displayParcelsByCategory() {
        cout << "\n===== DISPLAY PARCELS BY CATEGORY =====\n";
        cout << "Filter by:\n"
             << "  1. Status\n"
             << "  2. Parcel Type\n"
             << "  3. Priority\n"
             << "  4. Delivery Company\n";
        int c = validateInt("Choice: ", 1, 4);

        string key;
        if (c == 1)      key = validateString("Enter status: ");
        else if (c == 2) key = validateString("Enter parcel type: ");
        else if (c == 3) key = to_string(validateInt("Enter priority (1-5): ", 1, 5));
        else             key = validateString("Enter delivery company: ");

        if (key.empty()) {
            cout << "ERROR: Invalid organisation key.\n";
            return;
        }

        cout << "\n--- Parcels matching \"" << key << "\" ---\n";
        cout << left << setw(8)  << "ID"
                      << setw(18) << "Recipient"
                      << setw(14) << "Contact"
                      << setw(14) << "Company"
                      << setw(10) << "Type"
                      << setw(20) << "Date"
                      << setw(6)  << "Prio"
                      << "Status\n";

        int matches = 0;

        if (c == 1) {
            parcelBST.traverse([&](const Parcel& p) {
                return p.status == key;
            }, matches);
        } else if (c == 2) {
            parcelBST.traverse([&](const Parcel& p) {
                return p.parcelType == key;
            }, matches);
        } else if (c == 3) {
            int wanted;
            try {
                wanted = stoi(key);
            } catch (...) {
                cout << "ERROR: Invalid priority key.\n";
                return;
            }
            parcelBST.traverse([&](const Parcel& p) {
                return p.priority == wanted;
            }, matches);
        } else {
            parcelBST.traverse([&](const Parcel& p) {
                return p.deliveryCompany == key;
            }, matches);
        }

        if (matches == 0)
            cout << "(no matches found)\n";
        else
            cout << "(" << matches << " match" << (matches == 1 ? "" : "es") << ")\n";
    }

    // ============================================================
    // MASTER MENU
    // ============================================================
    void run() {
        int choice;
        do {
            cout << "\n=========================================================\n";
            cout << "  SMART CAMPUS PARCEL COLLECTION & DELIVERY SYSTEM\n";
            cout << "=========================================================\n";
            cout << "  --- TASK 1: Intake & Processing ---\n";
            cout << "   1. Register New Parcel\n";
            cout << "   2. Display All Parcels\n";
            cout << "   3. Display Intake Queue\n";
            cout << "   4. Search Parcel\n";
            cout << "   5. Process Next Intake Parcel\n";
            cout << "   6. Update Parcel\n";
            cout << "   7. Remove Parcel\n";
            cout << "  --- TASK 2: Priority Service ---\n";
            cout << "   8. Display Priority Service Queue\n";
            cout << "   9. Serve Next Priority Request\n";
            cout << "  10. Display All Requests\n";
            cout << "  11. Cancel a Request\n";
            cout << "  --- TASK 3: Resources ---\n";
            cout << "  12. Display Resource Pool\n";
            cout << "  13. Add Resource\n";
            cout << "  14. Release Resource\n";
            cout << "  15. Update Resource Status\n";
            cout << "  --- TASK 4: Activity Log ---\n";
            cout << "  16. Display Recent Activities\n";
            cout << "  17. Display Parcel History\n";
            cout << "  18. Review Last Activity for Parcel\n";
            cout << "  19. Undo Recent Activity (real undo)\n";
            cout << "  --- TASK 5: Category Filter ---\n";
            cout << "  20. Display Parcels by Category\n";
            cout << "   0. Exit\n";
            cout << "---------------------------------------------------------\n";
            choice = validateInt("Enter choice: ", 0, 20);

            switch (choice) {
                case 1:  registerParcel();            break;
                case 2:  displayAllParcels();         break;
                case 3:  displayIntake();             break;
                case 4:  searchParcel();              break;
                case 5:  processNextIntake();         break;
                case 6:  updateParcel();              break;
                case 7:  removeParcel();              break;
                case 8:  displayServiceQueue();       break;
                case 9:  serveNextPriorityParcel();   break;
                case 10: displayAllRequests();        break;
                case 11: cancelActiveRequest();       break;
                case 12: displayResources();          break;
                case 13: addResource();               break;
                case 14: releaseResourceManually();   break;
                case 15: updateResourceStatus();      break;
                case 16: displayActivities();         break;
                case 17: displayParcelHistory();      break;
                case 18: reviewLastActivity();        break;
                case 19: undoLastActivity();          break;
                case 20: displayParcelsByCategory();  break;
                case 0:  cout << "Exiting. All data saved.\n"; break;
            }
        } while (choice != 0);
    }
};

#endif