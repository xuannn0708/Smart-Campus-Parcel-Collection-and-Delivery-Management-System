#ifndef PARCEL_BST_H
#define PARCEL_BST_H

#include "globals.h"
#include "parcel.h"

// ============================================================
// TASK 5: BSTNode + ParcelBST
// Binary Search Tree keyed by ParcelID
//
// Supports:
//   - insert / search / remove         (Task 1 + 5)
//   - display in-order (sorted)        (Task 5)
//   - update existing record by key    (Task 5, returns bool)
//   - generic in-order traversal with  (Task 5, category search)
//     a predicate
//   - file persistence with header line skip
//   - full BST invariant maintenance on delete:
//       * leaf
//       * one child
//       * two children (in-order successor)
//       * removing the root of an otherwise empty tree
// ============================================================

// ============================================================
// BST node
// ============================================================
class BSTNode {
public:
    Parcel  data;
    BSTNode* left;
    BSTNode* right;

    BSTNode(const Parcel& p) : data(p), left(nullptr), right(nullptr) {}
};

// ============================================================
// ParcelBST
// ============================================================
class ParcelBST {
private:
    BSTNode* root;

    // ---------- Recursive insert ----------
    // Returns the (possibly new) subtree root.
    // `inserted` is set true on success, false on duplicate key.
    BSTNode* insertHelper(BSTNode* node, const Parcel& p, bool& inserted) {
        if (!node) {
            inserted = true;
            return new BSTNode(p);
        }
        if (p.parcelID < node->data.parcelID) {
            node->left  = insertHelper(node->left,  p, inserted);
        } else if (p.parcelID > node->data.parcelID) {
            node->right = insertHelper(node->right, p, inserted);
        } else {
            // Duplicate key — do not insert
            inserted = false;
        }
        return node;
    }

    // ---------- Recursive search ----------
    BSTNode* searchHelper(BSTNode* node, int id) const {
        if (!node) return nullptr;
        if (id < node->data.parcelID) return searchHelper(node->left,  id);
        if (id > node->data.parcelID) return searchHelper(node->right, id);
        return node;
    }

    // ---------- Find leftmost node in a subtree ----------
    BSTNode* findMin(BSTNode* node) const {
        while (node && node->left) node = node->left;
        return node;
    }

    // ---------- Recursive delete ----------
    // Handles: leaf, one child, two children, missing key.
    BSTNode* deleteHelper(BSTNode* node, int id, bool& deleted) {
        if (!node) { deleted = false; return nullptr; }

        if (id < node->data.parcelID) {
            node->left = deleteHelper(node->left, id, deleted);
        } else if (id > node->data.parcelID) {
            node->right = deleteHelper(node->right, id, deleted);
        } else {
            // Node found — remove it
            if (node->left == nullptr) {
                BSTNode* t = node->right;
                delete node;
                deleted = true;
                return t;
            }
            if (node->right == nullptr) {
                BSTNode* t = node->left;
                delete node;
                deleted = true;
                return t;
            }
            // Two children — replace with in-order successor
            BSTNode* succ = findMin(node->right);
            node->data = succ->data;
            bool dummy = false;   // isolate the recursive result
            node->right = deleteHelper(node->right,
                                       succ->data.parcelID,
                                       dummy);
            deleted = true;
        }
        return node;
    }

    // ---------- Recursive in-order display ----------
    void inorderHelper(BSTNode* node) const {
        if (!node) return;
        inorderHelper(node->left);
        node->data.display();
        inorderHelper(node->right);
    }

    // ---------- Recursive file save (pre-order) ----------
    void saveHelper(BSTNode* node, ofstream& f) const {
        if (!node) return;
        f << node->data.toFileLine() << "\n";
        saveHelper(node->left,  f);
        saveHelper(node->right, f);
    }

    // ---------- Recursive destroy ----------
    void destroy(BSTNode* node) {
        if (!node) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    // ---------- File I/O ----------
    void saveToFile() const {
        ofstream f(FILE_PARCELS, ios::trunc);
        if (!f.is_open()) {
            cerr << "Error: Cannot write " << FILE_PARCELS << "\n";
            return;
        }
        f << HEADER_PARCELS << "\n";
        saveHelper(root, f);
        f.close();
    }

    void loadFromFile() {
        ifstream f(FILE_PARCELS);
        if (!f.is_open()) return;   // first run: no file yet

        string line;
        bool firstLine = true;
        while (getline(f, line)) {
            if (firstLine) { firstLine = false; continue; }   // skip header
            if (line.empty()) continue;

            Parcel p;
            if (Parcel::fromFileLine(line, p)) {
                bool inserted = false;
                root = insertHelper(root, p, inserted);
            }
        }
        f.close();
    }

    // ---------- Recursive traversal helper (predicate-based) ----------
    template <typename Pred>
    void traverseHelper(BSTNode* node, Pred& pred, int& matches) const {
        if (!node) return;
        traverseHelper(node->left, pred, matches);

        if (pred(node->data)) {
            node->data.display();
            ++matches;
        }

        traverseHelper(node->right, pred, matches);
    }

public:
    // ---------- Constructor / Destructor ----------
    ParcelBST() : root(nullptr) { loadFromFile(); }
    ~ParcelBST() { destroy(root); }

    // ---------- Public insert ----------
    // Duplicate keys are rejected with an error message.
    bool insert(const Parcel& p) {
        bool inserted = false;
        root = insertHelper(root, p, inserted);
        if (!inserted) {
            cout << "Error: Duplicate key - Parcel ID " << p.parcelID
                 << " already exists in the tree.\n";
        } else {
            saveToFile();
        }
        return inserted;
    }

    // ---------- Public search ----------
    // Returns pointer to the Parcel, or nullptr if not found.
    Parcel* search(int id) const {
        BSTNode* n = searchHelper(root, id);
        return n ? &n->data : nullptr;
    }

    // ---------- Public remove ----------
    // Handles the root-of-empty-tree case explicitly and reports
    // removal of missing keys with a clear error.
    bool remove(int id) {
        if (!root) {
            cout << "Error: Cannot delete - tree is empty.\n";
            return false;
        }

        // Special case: removing the root of an otherwise single-node tree
        if (root-> data.parcelID == id &&
            root->left == nullptr && root->right == nullptr) {
            delete root;
            root = nullptr;
            saveToFile();
            cout << "Note: Root node removed; tree is now empty.\n";
            return true;
        }

        bool deleted = false;
        root = deleteHelper(root, id, deleted);
        if (deleted) {
            saveToFile();
        } else {
            cout << "Error: Parcel ID " << id
                 << " does not exist in the tree.\n";
        }
        return deleted;
    }

    // ---------- Update an existing record ----------
    // Returns false if the key is not present. Enforces non-empty values
    // only when a value is actually provided.
    bool updateRecord(int id, const string& newStatus,
                      int newPriority, const string& newContact) {
        Parcel* p = search(id);
        if (!p) {
            cout << "Error: Cannot update - Parcel ID " << id
                 << " does not exist in the tree.\n";
            return false;
        }
        if (!newStatus.empty())  p->status           = newStatus;
        if (newPriority != -1)   p->priority         = newPriority;
        if (!newContact.empty()) p->recipientContact = newContact;
        saveToFile();
        return true;
    }

    // ---------- Display all records in sorted order ----------
    void displayInOrder() const {
        if (!root) {
            cout << "Tree is empty - no parcel records exist.\n";
            return;
        }
        cout << "\n--- All Registered Parcels (Sorted by ID) ---\n";
        cout << left << setw(8)  << "ID"
                      << setw(18) << "Recipient"
                      << setw(14) << "Contact"
                      << setw(14) << "Company"
                      << setw(10) << "Type"
                      << setw(20) << "Date"
                      << setw(6)  << "Prio"
                      << "Status\n";
        inorderHelper(root);
    }

    // ---------- Generic in-order traversal with predicate ----------
    // Used by Task 5 for category search. The predicate returns true for
    // records that should be displayed. `matches` is set to the number of
    // records that matched.
    //
    // Example:
    //   int n = 0;
    //   parcelBST.traverse([&](const Parcel& p) {
    //       return p.status == "Registered";
    //   }, n);
    template <typename Pred>
    void traverse(Pred pred, int& matches) const {
        matches = 0;
        traverseHelper(root, pred, matches);
    }

    // ---------- Utility ----------
    bool empty() const { return root == nullptr; }
};

#endif