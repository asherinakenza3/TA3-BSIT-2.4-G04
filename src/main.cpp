#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>
#include <list>
#include <memory>
#include <queue>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

struct Asset {
    int id;
    string name;
    char location;
    string status;
};

struct Request {
    int requestId;
    int assetId;
    int urgency;
    int arrivalOrder;
};

class AssetBST {
private:
    struct Node {
        Asset* asset;
        unique_ptr<Node> left;
        unique_ptr<Node> right;
        explicit Node(Asset* value) : asset(value) {}
    };
    unique_ptr<Node> root;

    bool insertNode(unique_ptr<Node>& node, Asset* asset) {
        if (!node) {
            node = make_unique<Node>(asset);
            return true;
        }
        if (asset->id == node->asset->id) return false;
        if (asset->id < node->asset->id) return insertNode(node->left, asset);
        return insertNode(node->right, asset);
    }

    Asset* findNode(Node* node, int id) const {
        if (!node) return nullptr;
        if (id == node->asset->id) return node->asset;
        return id < node->asset->id
            ? findNode(node->left.get(), id)
            : findNode(node->right.get(), id);
    }

    void inorderNode(const Node* node, vector<int>& ids) const {
        if (!node) return;
        inorderNode(node->left.get(), ids);
        ids.push_back(node->asset->id);
        inorderNode(node->right.get(), ids);
    }

public:
    bool insert(Asset* asset) { return insertNode(root, asset); }
    Asset* find(int id) const { return findNode(root.get(), id); }
    vector<int> inorder() const {
        vector<int> ids;
        inorderNode(root.get(), ids);
        return ids;
    }
};

class AssetHashTable {
private:
    static constexpr size_t TABLE_SIZE = 10;
    vector<vector<Asset*>> buckets;
public:
    AssetHashTable() : buckets(TABLE_SIZE) {}
    size_t bucketFor(int id) const { return static_cast<size_t>(id) % TABLE_SIZE; }
    void insert(Asset* asset) {
        auto& bucket = buckets[bucketFor(asset->id)];
        if (find(asset->id)) return;
        bucket.push_back(asset);
    }
    Asset* find(int id) const {
        const auto& bucket = buckets[bucketFor(id)];
        for (Asset* asset : bucket) {
            if (asset->id == id) return asset;
        }
        return nullptr;
    }
    void showBucket(size_t index) const {
        if (index >= TABLE_SIZE) return;
        cout << "Bucket " << index << ": ";
        for (const Asset* asset : buckets[index]) cout << asset->id << ' ';
        cout << '\n';
    }
};

class RequestHeap {
private:
    vector<Request> heap;
    static bool higherPriority(const Request& a, const Request& b) {
        if (a.urgency != b.urgency) return a.urgency > b.urgency;
        return a.arrivalOrder < b.arrivalOrder;
    }
    void siftUp(size_t index) {
        while (index > 0) {
            size_t parent = (index - 1) / 2;
            if (!higherPriority(heap[index], heap[parent])) break;
            swap(heap[index], heap[parent]);
            index = parent;
        }
    }
    void siftDown(size_t index) {
        while (true) {
            size_t best = index;
            size_t left = index * 2 + 1;
            size_t right = index * 2 + 2;
            if (left < heap.size() && higherPriority(heap[left], heap[best])) best = left;
            if (right < heap.size() && higherPriority(heap[right], heap[best])) best = right;
            if (best == index) break;
            swap(heap[index], heap[best]);
            index = best;
        }
    }
public:
    bool empty() const { return heap.empty(); }
    void push(const Request& request) {
        heap.push_back(request);
        siftUp(heap.size() - 1);
    }
    const Request* top() const { return heap.empty() ? nullptr : &heap.front(); }
    Request pop() {
        Request result = heap.front();
        heap.front() = heap.back();
        heap.pop_back();
        if (!heap.empty()) siftDown(0);
        return result;
    }
    void display() const {
        if (heap.empty()) {
            cout << "No pending requests.\n";
            return;
        }
        vector<Request> copy = heap;
        sort(copy.begin(), copy.end(), higherPriority);
        cout << "Pending requests (dispatch order):\n";
        for (const auto& request : copy) {
            cout << "Request " << request.requestId << " | Asset " << request.assetId
                 << " | Urgency " << request.urgency
                 << " | Arrival " << request.arrivalOrder << '\n';
        }
    }
};

class RoadGraph {
private:
    unordered_map<char, vector<char>> adjacency;
public:
    void addLocation(char id) { adjacency[id]; }
    void addRoad(char a, char b) {
        if (!adjacency.count(a) || !adjacency.count(b)) return;
        adjacency[a].push_back(b);
        adjacency[b].push_back(a);
    }
    bool hasLocation(char id) const { return adjacency.count(id) != 0; }
    bool shortestRoute(char start, char destination, vector<char>& path) const {
        path.clear();
        if (!hasLocation(start) || !hasLocation(destination)) return false;
        queue<char> pending;
        unordered_map<char, char> previous;
        unordered_map<char, bool> visited;
        pending.push(start);
        visited[start] = true;
        while (!pending.empty()) {
            char current = pending.front();
            pending.pop();
            if (current == destination) break;
            for (char neighbor : adjacency.at(current)) {
                if (!visited[neighbor]) {
                    visited[neighbor] = true;
                    previous[neighbor] = current;
                    pending.push(neighbor);
                }
            }
        }
        if (!visited[destination]) return false;
        for (char at = destination; at != start; at = previous.at(at)) path.push_back(at);
        path.push_back(start);
        reverse(path.begin(), path.end());
        return true;
    }
};

class SmartCitySystem {
private:
    list<Asset> assets;
    AssetBST bst;
    AssetHashTable hashTable;
    RequestHeap requests;
    RoadGraph graph;
    int nextRequestId = 5001;
    int nextArrival = 1;

    Asset* findAssetMutable(int id) {
        for (auto& asset : assets) if (asset.id == id) return &asset;
        return nullptr;
    }
    void addInitialAsset(const Asset& asset) {
        assets.push_back(asset);
        bst.insert(&assets.back());
        hashTable.insert(&assets.back());
    }
    void loadSampleData(bool unreachableOnly = false, bool routeOnly = false, bool emptyQueue = false) {
        const vector<pair<char, string>> locations = {
            {'A', "Motor Pool"}, {'B', "Market Bay"}, {'C', "Transfer Station"},
            {'D', "East Collection Point"}, {'E', "Neighborhood Hub"},
            {'F', "Materials Recovery Site"}, {'G', "Closed Disposal Bay"}
        };
        for (const auto& location : locations) graph.addLocation(location.first);
        graph.addRoad('A', 'B'); graph.addRoad('B', 'C'); graph.addRoad('C', 'D');
        graph.addRoad('A', 'D'); graph.addRoad('D', 'E'); graph.addRoad('E', 'F');

        addInitialAsset({104, "Market Bin 1", 'B', "Needs Service"});
        addInitialAsset({114, "Market Bin 2", 'B', "Needs Service"});
        addInitialAsset({205, "Compactor 1", 'A', "Operational"});
        addInitialAsset({216, "Compactor 2", 'C', "Operational"});
        addInitialAsset({327, "Transfer Scale 1", 'C', "Operational"});
        addInitialAsset({438, "Collection Bin 3", 'D', "Needs Service"});
        addInitialAsset({549, "Collection Bin 4", 'E', "Needs Service"});
        addInitialAsset({650, "Transfer Scale 2", 'F', "Operational"});
        addInitialAsset({761, "Compactor 3", 'D', "Operational"});
        addInitialAsset({872, "Closed Bay Bin", 'G', "Needs Service"});

        if (unreachableOnly) {
            requests.push({2999, 872, 5, nextArrival++});
        } else if (routeOnly) {
            requests.push({2998, 650, 5, nextArrival++});
        } else if (!emptyQueue) {
            requests.push({2001, 104, 5, nextArrival++});
            requests.push({2002, 114, 5, nextArrival++});
            requests.push({2003, 205, 2, nextArrival++});
            requests.push({2004, 216, 2, nextArrival++});
            requests.push({2005, 438, 3, nextArrival++});
            requests.push({2006, 872, 5, nextArrival++});
        }
    }
    void showAsset(const Asset& asset) const {
        cout << "ID: " << asset.id << " | Name: " << asset.name
             << " | Location: " << asset.location << " | Status: " << asset.status << '\n';
    }
    bool getInteger(const string& prompt, int& value) const {
        cout << prompt;
        if (cin >> value) return true;
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter a whole number.\n";
        return false;
    }
    bool routeFor(const Request& request, vector<char>& path) const {
        const Asset* asset = bst.find(request.assetId);
        return asset && graph.shortestRoute('A', asset->location, path);
    }
    void addAsset() {
        int id;
        if (!getInteger("Asset ID: ", id)) return;
        if (bst.find(id)) { cout << "Duplicate asset ID. No changes made.\n"; return; }
        string name;
        char location;
        cout << "Asset name: ";
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        getline(cin, name);
        cout << "Location ID (A-G): "; cin >> location;
        location = static_cast<char>(toupper(static_cast<unsigned char>(location)));
        if (!graph.hasLocation(location) || name.empty()) {
            cout << "Invalid name or location. Asset not added.\n"; return;
        }
        Asset asset{id, name, location, "Needs Service"};
        assets.push_back(asset); bst.insert(&assets.back()); hashTable.insert(&assets.back());
        cout << "Asset added to the collection and both indexes.\n";
    }
    void lookupAsset() const {
        int id;
        if (!getInteger("Asset ID: ", id)) return;
        const Asset* treeResult = bst.find(id);
        Asset* hashResult = hashTable.find(id);
        cout << "BST: " << (treeResult ? "Found" : "Not found") << '\n';
        cout << "Hash table: " << (hashResult ? "Found" : "Not found") << '\n';
        if (treeResult && hashResult && treeResult == hashResult) {
            cout << "Both indexes return the same asset record.\n";
            showAsset(*treeResult);
        }
        if (treeResult != hashResult)
            cout << "Index mismatch detected.\n";
    }
    void orderedListing() const {
        cout << "Asset IDs in ascending order: ";
        for (int id : bst.inorder()) cout << id << ' ';
        cout << '\n';
    }
    void addRequest() {
        int assetId, urgency;
        if (!getInteger("Existing asset ID: ", assetId)) return;
        if (!bst.find(assetId)) { cout << "Asset does not exist. Request rejected.\n"; return; }
        if (!getInteger("Urgency (1-5): ", urgency)) return;
        if (urgency < 1 || urgency > 5) { cout << "Urgency must be from 1 to 5.\n"; return; }
        requests.push({nextRequestId++, assetId, urgency, nextArrival++});
        cout << "Request added. Request ID: " << nextRequestId - 1 << '\n';
    }
    void routePreview() const {
        const Request* next = requests.top();
        if (!next) { cout << "No pending requests.\n"; return; }
        vector<char> path;
        cout << "Next request: " << next->requestId << " for asset " << next->assetId << '\n';
        if (!routeFor(*next, path)) {
            cout << "No route from depot A to the asset location. Request remains pending.\n";
            return;
        }
        cout << "Shortest route: ";
        for (size_t i = 0; i < path.size(); ++i) {
            if (i) cout << " -> ";
            cout << path[i];
        }
        cout << " | Road links: " << path.size() - 1 << '\n';
    }
    void dispatch() {
        const Request* next = requests.top();
        if (!next) { cout << "No pending requests to dispatch.\n"; return; }
        vector<char> path;
        if (!routeFor(*next, path)) {
            cout << "Dispatch blocked: destination is unreachable. Request remains pending.\n";
            return;
        }
        Request served = requests.pop();
        Asset* asset = findAssetMutable(served.assetId);
        if (asset) asset->status = "Service Dispatched";
        cout << "Dispatched request " << served.requestId << " via ";
        for (size_t i = 0; i < path.size(); ++i) {
            if (i) cout << " -> ";
            cout << path[i];
        }
        cout << ". Asset status updated to Service Dispatched.\n";
    }
    void sortedReport() const {
        vector<Asset> report(assets.begin(), assets.end());
        sort(report.begin(), report.end(), [](const Asset& a, const Asset& b) {
            if (a.name != b.name) return a.name < b.name;
            return a.id < b.id;
        });
        cout << "\nASSET REPORT (name, then ID)\n";
        for (const auto& asset : report) showAsset(asset);
    }
    void showCollisionDemo() const {
        cout << "Collision demonstration using table size 10:\n";
        cout << "Asset 104 -> bucket " << hashTable.bucketFor(104) << '\n';
        cout << "Asset 114 -> bucket " << hashTable.bucketFor(114) << '\n';
        hashTable.showBucket(hashTable.bucketFor(104));
        cout << "Both IDs remain retrievable through separate chaining.\n";
    }
public:
    SmartCitySystem(bool unreachableOnly = false, bool routeOnly = false, bool emptyQueue = false) { loadSampleData(unreachableOnly, routeOnly, emptyQueue); }
    void run() {
        int choice = 0;
        do {
            cout << "\n=== SMART CITY: WASTE COLLECTION EQUIPMENT ===\n"
                 << "1. Asset entry\n2. Lookup\n3. Ordered listing\n4. Request entry\n"
                 << "5. Queue preview\n6. Route preview\n7. Dispatch\n8. Sorted report\n"
                 << "9. Hash collision demo\n10. Exit\n";
            if (!getInteger("Select: ", choice)) continue;
            switch (choice) {
                case 1: addAsset(); break;
                case 2: lookupAsset(); break;
                case 3: orderedListing(); break;
                case 4: addRequest(); break;
                case 5: requests.display(); break;
                case 6: routePreview(); break;
                case 7: dispatch(); break;
                case 8: sortedReport(); break;
                case 9: showCollisionDemo(); break;
                case 10: cout << "Program closed.\n"; break;
                default: cout << "Choose a menu option from 1 to 10.\n";
            }
        } while (choice != 10);
    }
};

int main(int argc, char* argv[]) {
    const string mode = argc > 1 ? argv[1] : "";
    const bool unreachableOnly = mode == "--test-unreachable";
    const bool routeOnly = mode == "--test-route";
    const bool emptyQueue = mode == "--test-empty";
    SmartCitySystem system(unreachableOnly, routeOnly, emptyQueue);
    system.run();
    return 0;
}
