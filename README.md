# Smart Campus Parcel Collection and Delivery Management System

**Assignment:** Lab Evaluation Work #2 (CT077-3-2-DSTR)
**Institution:** Asia Pacific University of Technology and Innovation (APU)
**Language:** C++ (C++11)
**Type:** One integrated prototype with five modules
**Assessment:** Group Development + Individual Evaluation

---

## 1. Background

APU receives hundreds of parcels every day from different delivery companies
(J&T Express, Pos Laju, Shopee Express, DHL, Ninja Van, GDEX, City-Link, etc.).
During peak periods — semester start, exam weeks, festive seasons — the campus
delivery centre is overwhelmed.

Each parcel goes through a lifecycle:

1. Arrives at the delivery centre
2. Is registered into the system
3. Is sorted for its next action
4. May need a service request (collection, delivery, redelivery, return)
5. Is assigned to a collection counter or a delivery rider
6. Is processed
7. Is marked collected / delivered / returned / cancelled / on-hold / missing

Doing all of this manually is slow and error-prone. The university therefore
needs a **Smart Campus Parcel Collection and Delivery Management System** — a
C++ prototype that uses the **right data structure** for each operational
problem so that peak loads can be handled efficiently and important records
are never lost.

---

## 2. Introduction

This project is a **single, integrated C++ prototype** with **five modules**,
one per task in the assignment brief. Each module is implemented using a
**hand-written data structure** — no STL containers (`vector`, `list`,
`stack`, `queue`, `priority_queue`, `deque`) are used.

| # | Module | Data Structure | Purpose | Member |
|---|--------|----------------|---------|--------|
| 1 | Parcel Intake, Sorting & Processing | **FIFO Queue** + **BST** | Register parcels, hold them in arrival order, sort to next stage | LIM JUN WEI |
| 2 | Parcel Service & Collection Management | **Min-Heap (Priority Queue)** | Serve the most urgent service request first | TANG SHYE AN |
| 3 | Collection Counter & Delivery Resource | **Circular Queue** | Allocate counters / riders round-robin, track busy/available | LIM FU YUNG |
| 4 | Parcel Activity & Record Management | **Stack** | Record every action; allow most-recent undo | DING DEXUAN |
| 5 | Parcel Category Organization | **Binary Search Tree** | Organize, search, filter, update, remove parcel records | ONG JIA SOON |

All five modules **share data** — a parcel moves from Module 1 → Module 2 →
Module 3 → Module 4 → Module 5 during its lifetime. This satisfies the
assignment's **Integrated System Requirement**.

All state is **persisted to text files** so it survives program restarts.

---

## 3. Task Distribution

The assignment has **five compulsory tasks**, each implemented in one or more
header files. The table below shows the group member responsible and the
exact scripts they wrote.

| Task | Description | Member | Related Script(s) |
|------|-------------|--------|-------------------|
| **Task 1** | Parcel Intake, Sorting & Processing | **LIM JUN WEI** | `parcel.h`, `parcel_intake_queue.h` |
| **Task 2** | Parcel Service & Collection Management | **TANG SHYE AN** | `service_request.h`, `priority_service_queue.h` |
| **Task 3** | Collection Counter & Delivery Resource | **LIM FU YUNG** | `resource.h`, `resource_circular_queue.h` |
| **Task 4** | Parcel Activity & Record Management | **DING DEXUAN** | `activity_entry.h`, `activity_stack.h` |
| **Task 5** | Parcel Category Organization | **ONG JIA SOON** | `parcel_bst.h` + Task 5 logic in `smart_campus_system.h` |
| **Integration** | Master controller + menu | *All members* | `smart_campus_system.h`, `main.cpp`, `globals.h` |

---

### Task 1 — Parcel Intake, Sorting and Processing Module
**Member:** LIM JUN WEI
**Scripts:** `parcel.h`, `parcel_intake_queue.h`

**Purpose:** Manage parcels at arrival, maintain records, sort them for their
next action, and update or remove them as circumstances change.

**Data structures:**
- **FIFO Queue** (`ParcelIntakeQueue`) — parcels waiting to be processed
- **Binary Search Tree** (`ParcelBST`, shared with Task 5) — master records

**Functional requirements covered:**
1. Register a new parcel with unique ID; prevent duplicates / incomplete input
2. Maintain and locate records (display all, search by ID, view details)
3. Sort and process incoming parcels to one of five routing outcomes
4. Update or remove parcel records with validation
5. Handle exceptional conditions (empty queue, duplicate ID, invalid input,
   non-existent parcel, etc.)

---

### Task 2 — Parcel Service and Collection Management Module
**Member:** TANG SHYE AN
**Scripts:** `service_request.h`, `priority_service_queue.h`

**Purpose:** Manage service requests created for parcels (collection,
delivery, special handling, return to sender, redelivery).

**Data structure:** **Min-Heap** (`PriorityServiceQueue`) keyed by urgency
value (1 = highest urgency, 5 = lowest).

**Priority rule (justified):**
1. Lower urgency number first (1 = most urgent)
2. Same urgency → earlier Request ID first (FIFO tiebreak)

**Functional requirements covered:**
1. Create a service request with a unique Request ID when a parcel is sorted
2. Maintain active service requests — display all awaiting / in-progress /
   completed / cancelled
3. Determine the next request to handle by the priority rule above
4. Process and update service requests; reject completed/cancelled ones
5. Handle exceptional conditions (empty set, no resources, invalid ID, etc.)

---

### Task 3 — Collection Counter and Delivery Resource Management Module
**Member:** LIM FU YUNG
**Scripts:** `resource.h`, `resource_circular_queue.h`

**Purpose:** Register counters and riders, allocate them to parcels by
service type, and release them after service.

**Data structure:** **Circular Queue** (`ResourceCircularQueue`) for
round-robin allocation.

**Allocation rule (justified):**
- Collection / Special Handling → **Counter**
- Delivery / Re-delivery / Return → **Rider**
- Within each type: first AVAILABLE resource in round-robin order is used

**Functional requirements covered:**
1. Register and maintain resources with unique ID, type, and status
2. Display availability (Available / Occupied / Unavailable) plus the
   currently assigned parcel and request
3. Assign a resource to a parcel's service request
4. Update resource status (Available / Occupied / Unavailable)
5. Handle allocation exceptions (no resource, invalid ID, occupied, etc.)

---

### Task 4 — Parcel Activity and Record Management Module
**Member:** DING DEXUAN
**Scripts:** `activity_entry.h`, `activity_stack.h`

**Purpose:** Keep a chronological history of important activities and
allow the most recent reversible action to be undone.

**Data structure:** **Stack** (`ActivityStack`) — LIFO, so the newest
activity is always on top.

**Undo rules (justified):**
- Only the latest non-reversed, reversible activity of a parcel can be undone
- Registration, completion, request cancellation, and removal are permanent
  records (not reversible)
- Sort, Request Creation, Assignment, and simple Status Changes are reversible
- Reversed activities stay in the stack (marked REVERSED) so history is kept

**Functional requirements covered:**
1. Record activities with parcel ID, action type, timestamp, previous/new
   status, related request and resource
2. Display recent activity history (most recent first)
3. Retrieve and review a parcel's activities (oldest first)
4. Reverse an appropriate recent activity — restoring parcel, request, and
   resource state together
5. Handle activity-history exceptions (empty, invalid parcel, already
   reversed, not reversible)

---

### Task 5 — Parcel Category Organization Module
**Member:** ONG JIA SOON
**Scripts:** `parcel_bst.h`, Task 5 logic in `smart_campus_system.h`

**Purpose:** Organize parcels into a tree structure; search by parcel ID or
by category (status, type, priority, delivery company).

**Data structure:** **Binary Search Tree** — the same BST from Task 1,
reused for category-based retrieval, update, and remove.

**Functional requirements covered:**
1. Create and maintain a tree-based organization structure
2. Insert new parcel records with uniqueness enforcement
3. Search by Parcel ID or by category key (using in-order traversal with a
   predicate)
4. Display stored parcel information
5. Update or remove a parcel record while preserving tree properties
6. Handle exceptional conditions (empty tree, duplicate key, missing record,
   invalid ID, deleting non-existent, updating non-existent, removing root)

---

### Integrated System
**Members:** ALL
**Scripts:** `smart_campus_system.h`, `main.cpp`, `globals.h`

The `SmartCampusParcelSystem` class ties all five modules together and
exposes **one master menu**. Every action updates the relevant modules so
information is never duplicated or lost.

---

## 4. Project File Layout

```
project/
├── .vscode/
│   └── tasks.json                    # build task
├── files/                            # runtime data (auto-created)
│   ├── parcels.txt                   # Task 1 / 5
│   ├── intake_queue.txt              # Task 1
│   ├── service_queue.txt             # Task 2
│   ├── requests.txt                  # Task 2
│   ├── resources.txt                 # Task 3
│   └── activities.txt                # Task 4
│
├── globals.h                         # constants, file names, headers
├── parcel.h                          # Task 1
├── parcel_intake_queue.h             # Task 1
├── parcel_bst.h                      # Task 1 / 5
├── service_request.h                 # Task 2
├── priority_service_queue.h          # Task 2
├── resource.h                        # Task 3
├── resource_circular_queue.h         # Task 3
├── activity_entry.h                  # Task 4
├── activity_stack.h                  # Task 4
├── smart_campus_system.h             # integrated controller
├── main.cpp                          # entry point (only int main)
└── README.md                         # this file
```

### Mapping: Task → Member → Files

| Task | Member | Header file(s) | Data structure |
|------|--------|----------------|----------------|
| Task 1 | LIM JUN WEI | `parcel.h`, `parcel_intake_queue.h` | Queue + BST |
| Task 2 | TANG SHYE AN | `service_request.h`, `priority_service_queue.h` | Min-Heap |
| Task 3 | LIM FU YUNG | `resource.h`, `resource_circular_queue.h` | Circular Queue |
| Task 4 | DING DEXUAN | `activity_entry.h`, `activity_stack.h` | Stack |
| Task 5 | ONG JIA SOON | `parcel_bst.h` + logic in `smart_campus_system.h` | BST |
| Integrated | ALL | `smart_campus_system.h`, `main.cpp`, `globals.h` | All above |

---

## 5. How the System Works

### 5.1 High-level flow

The system follows the assignment's ten-step integration flow:

```
Parcel arrives
   │
   ▼
Registered (Task 1: BST + Queue)
   │
   ▼
Sorted / routed (Task 1: processNextIntake)
   │
   ▼
Service request created (Task 2: ServiceRequest + Min-Heap)
   │
   ▼
Next request selected (Task 2: priority rule)
   │
   ▼
Resource assigned (Task 3: type-based round-robin)
   │
   ▼
Service processed (Task 2 → 3 completion outcome)
   │
   ▼
Parcel + request status updated (Task 1 BST + Task 2 table)
   │
   ▼
Activity recorded (Task 4: ActivityEntry on Stack)
   │
   ▼
Final state: Collected / Delivered / Returned / Cancelled / Missing / On Hold
```

### 5.2 Module-by-module flow

**Task 1 — Intake & Registration (LIM JUN WEI)**
- Staff selects *Register New Parcel*.
- The system auto-generates a unique Parcel ID (max existing ID + 1).
- Parcel is inserted into the **BST** (master record) and the **FIFO Queue**
  (awaiting processing).
- Both `parcels.txt` and `intake_queue.txt` are rewritten.
- On demand, staff can process the next intake: the parcel is dequeued and
  routed to one of five next stages (`ReadyForCollection`, `OutForDelivery`,
  `SpecialHandling`, `Returned`, `OnHold`). A `ServiceRequest` is created
  for the first four; the fifth holds the parcel.

**Task 2 — Service Queue (TANG SHYE AN)**
- When a parcel is routed in Task 1, a **`ServiceRequest`** with a unique
  Request ID is created and inserted into the **Min-Heap** (keyed by
  urgency, tie-broken by Request ID).
- Serving the next request extracts the smallest urgency value first;
  ties are broken by the earlier Request ID (FIFO fairness).
- The heap is persisted to `service_queue.txt`; the request table to
  `requests.txt`.

**Task 3 — Resource Management (LIM FU YUNG)**
- On startup, counters (`Counter-A/B/C`) and riders (`Rider-Ali/Siti/Raju`)
  are seeded if the resource file is empty.
- When Task 2 serves a request, the resource pool picks the first AVAILABLE
  resource of the required type (Counter or Rider) in round-robin order.
- The resource is marked **Occupied** with the parcel/request attached,
  and remains occupied after the outcome is recorded until it is released
  through menu option 14.

**Task 4 — Activity Log (DING DEXUAN)**
- Every important action (register, sort, request create, assign, complete,
  cancel, update, remove) calls a `log()` helper that pushes a structured
  `ActivityEntry` onto the **Stack**.
- Menu options *Display Recent Activities* and *Display Parcel History*
  show the timeline; *Undo Recent Activity* reverses the latest reversible
  entry for a selected parcel, restoring parcel, request, and resource.

**Task 5 — Category Filtering (ONG JIA SOON)**
- Task 5 reuses the **BST** from Task 1 — no separate structure needed.
- Staff choose a category (Status, Parcel Type, Priority, Delivery Company),
  enter a value, and the BST performs an in-order traversal with a
  predicate, displaying only matching records.

### 5.3 Persistence model

All modules are **file-backed**. Each structure:

1. **Loads** its file in its constructor, skipping the first (header) line.
2. **Saves** the file after any modifying operation (`ios::trunc` → full
   rewrite with the header first).

So the system can be closed and reopened with no data loss.

### 5.4 File format

Every file uses a **pipe-delimited** format with a **header line 1**.

**Parcel** (`parcels.txt`, `intake_queue.txt`):
```
ParcelID|RecipientName|RecipientContact|DeliveryCompany|ParcelType|ArrivalDateTime|Priority(1=High,5=Low)|Status
```

**Service Request** (`service_queue.txt`, `requests.txt`):
```
RequestID|ParcelID|RecipientName|ServiceType|Urgency|RequestDateTime|Status|AssignedResource
```

**Resource** (`resources.txt`):
```
ResourceID|Type|Status|AssignedParcelID|AssignedRequestID
```

**Activity** (`activities.txt`):
```
Seq|Timestamp|ParcelID|ActionType|OldStatus|NewStatus|ResourceID|RequestID|Reversible|Reversed
```

Rules:
- **Line 1** is a human-readable header (skipped when loading).
- **One record per line.**
- **Pipe `|`** is the field separator (unlikely to appear in real data).
- **Timestamps** are `YYYY-MM-DD HH:MM:SS`.

### 5.5 Exception handling

The system handles:

- Empty data structures (queue, heap, stack, resource pool)
- Duplicate Parcel IDs (rejected by BST insert)
- Duplicate Resource IDs (rejected by circular queue)
- Searching for non-existent parcels / requests / resources
- Invalid IDs (validated on input)
- Invalid input (numbers, empty strings)
- File open failures (reported on `cerr`)
- Malformed file lines (skipped with a warning)
- Overflow beyond capacity (reported with a warning)
- Attempts to cancel completed requests (rejected)
- Attempts to assign a request twice (rejected)
- Attempts to remove an occupied resource (rejected)
- Attempts to undo a non-reversible or already-reversed activity (rejected)

---

## 6. Compilation and Running

### Requirements
- g++ (C++11 or later)
- Linux / macOS / Windows with MinGW or WSL

### Steps

```bash
# 1. Create the data folder if missing
mkdir -p files

# 2. Compile (main.cpp includes every other header)
g++ -std=c++11 -Wall -Wextra -o parcel main.cpp

# 3. Run
./parcel
```

Only `main.cpp` is compiled. It includes every other `.h` file. There are
no `.cpp` files to link separately.

---

## 7. Menu Overview

| Choice | Task | Action |
|--------|------|--------|
| 1  | T1 | Register New Parcel |
| 2  | T1 | Display All Parcels |
| 3  | T1 | Display Intake Queue |
| 4  | T1 | Search Parcel |
| 5  | T1 → T2 | Process Next Intake Parcel |
| 6  | T1 | Update Parcel |
| 7  | T1 | Remove Parcel |
| 8  | T2 | Display Priority Service Queue |
| 9  | T2 → T3 | Serve Next Priority Request |
| 10 | T2 | Display All Requests |
| 11 | T2 | Cancel a Request |
| 12 | T3 | Display Resource Pool |
| 13 | T3 | Add Resource |
| 14 | T3 | Release Resource |
| 15 | T3 | Update Resource Status |
| 16 | T4 | Display Recent Activities |
| 17 | T4 | Display Parcel History |
| 18 | T4 | Review Last Activity for Parcel |
| 19 | T4 | Undo Recent Activity |
| 20 | T5 | Display Parcels by Category |
| 0  | —  | Exit |

---

## 8. Design Decisions and Justification

| Choice | Reason |
|--------|--------|
| FIFO Queue for intake | Parcels are processed in arrival order (fair) |
| BST for master records | O(log n) search, insert, delete by Parcel ID |
| Min-Heap for service | Highest-priority request handled in O(log n) |
| Circular Queue for resources | Round-robin reuse, bounded memory, no shifting |
| Stack for activity log | LIFO matches "reverse most recent action" |
| Structured `ActivityEntry` | Enables real undo (restores parcel/request/resource) |
| `ServiceRequest` as separate entity | Satisfies "unique Request ID" requirement in Task 2 |
| Typed Resource (Counter/Rider) | Satisfies "type" and type-aware allocation in Task 3 |
| `traverse(predicate)` on BST | Satisfies category search using tree traversal in Task 5 |
| Header-skipping on load | Keeps text files human-readable and easy to edit |
| One `main.cpp` + header-only modules | Simple build, no link errors, easy to demo |

---

## 9. Limitations and Honest Notes

- The Task 5 category search uses a predicate-based in-order traversal.
  Because the BST is keyed by Parcel ID (not by the category field), the
  traversal visits every node — O(n). This is expected given the tree is
  keyed by ID; the requirement is satisfied by traversing the tree, not
  by scanning an external list.
- The undo mechanism reverses only the **latest reversible activity** of a
  parcel (strict LIFO). This matches the brief's wording ("most recent
  activity").
- The activity stack holds the last 200 entries; oldest entries are dropped
  when the stack is full.
- The request table is a fixed-size array of 500; this is more than enough
  for a demo but is not unbounded.

---

## 10. Author / Group

**Module:** CT077-3-2-DSTR
**Intake:** *(e.g. UC2F2504CS(DA))*
**Submission Date:** *(dd/mm/yyyy)*

| Member | Student ID | Role | Files |
|--------|-----------|------|-------|
| **LIM JUN WEI** | *(ID)* | Task 1 – Intake, Sorting & Processing | `parcel.h`, `parcel_intake_queue.h` |
| **TANG SHYE AN** | *(ID)* | Task 2 – Parcel Service & Collection | `service_request.h`, `priority_service_queue.h` |
| **LIM FU YUNG** | *(ID)* | Task 3 – Counter & Resource Management | `resource.h`, `resource_circular_queue.h` |
| **DING DEXUAN** | *(ID)* | Task 4 – Activity & Record Management | `activity_entry.h`, `activity_stack.h` |
| **ONG JIA SOON** | *(ID)* | Task 5 – Parcel Category Organization | `parcel_bst.h`, Task 5 logic in `smart_campus_system.h` |
| **ALL** | — | Integration & Master Menu | `smart_campus_system.h`, `main.cpp`, `globals.h` |

---

## 11. References

- APU CT077-3-2-DSTR Lab Evaluation Work #2 brief
- C++ Reference — `<fstream>`, `<sstream>`, `<ctime>`, `<iomanip>`
- Weiss, M. A. (2014). *Data Structures and Algorithm Analysis in C++*
