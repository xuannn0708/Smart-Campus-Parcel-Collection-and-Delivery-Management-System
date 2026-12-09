#ifndef GLOBALS_H
#define GLOBALS_H

// ============================================================
// Global constants, file names, and header strings
// ============================================================

#include <iostream>
#include <string>
#include <iomanip>
#include <ctime>
#include <fstream>
#include <sstream>
#include <exception>
using namespace std;

// ---------- Capacities ----------
const int MAX_QUEUE_SIZE    = 100;
const int MAX_PRIORITY_SIZE = 100;
const int MAX_CIRCULAR      = 20;
const int MAX_STACK         = 200;
const int MAX_REQUESTS      = 500;

// ---------- File names ----------
const string FILE_PARCELS    = "files/parcels.txt";
const string FILE_INTAKE     = "files/intake_queue.txt";
const string FILE_SERVICE    = "files/service_queue.txt";
const string FILE_RESOURCES  = "files/resources.txt";
const string FILE_ACTIVITIES = "files/activities.txt";
const string FILE_REQUESTS   = "files/requests.txt";

// ---------- Header lines ----------

// Parcel data (parcels.txt / intake_queue.txt)
const string HEADER_PARCELS =
    "ParcelID|RecipientName|RecipientContact|DeliveryCompany|"
    "ParcelType|ArrivalDateTime|Priority(1=High,5=Low)|Status";

// Intake queue uses the same parcel fields
const string HEADER_INTAKE = HEADER_PARCELS;

// ServiceRequest data (service_queue.txt / requests.txt)
const string HEADER_SERVICE =
    "RequestID|ParcelID|RecipientName|ServiceType|Urgency|"
    "RequestDateTime|Status|AssignedResource";

// Request table uses the same request fields
const string HEADER_REQUESTS = HEADER_SERVICE;

// Resource: id|type|status|assignedParcelID|assignedRequestID
const string HEADER_RESOURCES =
    "ResourceID|Type|Status|AssignedParcelID|AssignedRequestID";

// Activity: seq|timestamp|parcelID|action|old|new|resource|request|reversible|reversed
const string HEADER_ACTIVITIES =
    "Seq|Timestamp|ParcelID|ActionType|OldStatus|NewStatus|"
    "ResourceID|RequestID|Reversible|Reversed";

#endif