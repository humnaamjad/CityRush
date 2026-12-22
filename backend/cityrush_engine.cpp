#include "../Graph.h"
#include "../RoadBlockStack.h"
#include "../OrderInternal.h"
#include "../Vehicle.h"
#include "../Place.h"
#include "../Customer.h"
#include "../DeliveryHistory.h"

#include <iostream>
#include <sstream>
#include <string>
#include <iomanip>
#include <cmath>
#include <vector>
#include <map>
#include <algorithm>
#include <cstdlib>

using namespace std;

// Access existing global data structures defined in the original C++ modules
// without modifying any of the original files.
extern Place places[];
extern int placeCount;

extern Customer customers[];
extern int customerCount;

extern Order orders[];
extern int front;
extern int rear;

extern Order heap[];
extern int heapSize;

extern Order hashTable[];
extern int status[];

// Lightweight metadata retained only for display after CompleteDelivery deletes
// an order from the hash table and records it in DeliveryHistory.
struct CompletedMeta {
    int orderID = -1;
    int pickupPlaceID = -1;
    int customerID = -1;
    long long pickupNode = -1;
    long long dropoffNode = -1;
    int priority = 0;
    int deadline = 0;
};

struct RouteSnapshot {
    string routeId;
    int orderID = -1;
    int vehicleID = -1;
    string status; // "active" or "completed"
    vector<long long> nodeIds;
    double distanceKm = 0.0;
    double travelTimeMin = 0.0;
};

// Track blocked roads added through API so we can report them and undo via RoadBlockStack.
struct BlockedRoadInfo {
    int from = -1;
    int to = -1;
};

// Helper: Escape a UTF-8 string safely for JSON output.
static string jsonEscape(const string& input) {
    ostringstream oss;
    for (unsigned char c : input) {
        switch (c) {
            case '"':  oss << "\\\""; break;
            case '\\': oss << "\\\\"; break;
            case '\b': oss << "\\b";  break;
            case '\f': oss << "\\f";  break;
            case '\n': oss << "\\n";  break;
            case '\r': oss << "\\r";  break;
            case '\t': oss << "\\t";  break;
            default:
                if (c < 0x20) {
                    oss << "\\u" << hex << setw(4) << setfill('0') << (int)c << dec;
                } else {
                    oss << (char)c;
                }
        }
    }
    return oss.str();
}

static string jsonStr(const string& s) {
    return "\"" + jsonEscape(s) + "\"";
}

static string jsonNum(double v, int precision = 6) {
    if (!isfinite(v)) return "null";
    ostringstream oss;
    oss << fixed << setprecision(precision) << v;
    return oss.str();
}

static string orderStatusToString(OrderStatus s) {
    if (s == WAITING) return "Waiting";
    if (s == ASSIGNED) return "Assigned";
    if (s == PICKED_UP) return "Picked Up";
    if (s == COMPLETED) return "Completed";
    return "Waiting";
}

static string priorityToLabel(int p) {
    if (p >= 3) return "High";
    if (p == 2) return "Medium";
    return "Low";
}

// Trim trailing \r from Windows line endings
static string trimCR(string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) {
        s.pop_back();
    }
    return s;
}

static vector<string> splitTab(const string& line) {
    vector<string> parts;
    string current;
    for (char ch : line) {
        if (ch == '\t') {
            parts.push_back(current);
            current.clear();
        } else {
            current.push_back(ch);
        }
    }
    parts.push_back(current);
    return parts;
}

static bool parseIntStrict(const string& s, int& out) {
    try {
        size_t idx = 0;
        int val = stoi(s, &idx);
        if (idx != s.size()) return false;
        out = val;
        return true;
    } catch (...) {
        return false;
    }
}

static bool parseLongLongStrict(const string& s, long long& out) {
    try {
        size_t idx = 0;
        long long val = stoll(s, &idx);
        if (idx != s.size()) return false;
        out = val;
        return true;
    } catch (...) {
        return false;
    }
}

static int queueCount() {
    if (isEmpty()) return 0;
    return (rear - front + ORDER_QUEUE_CAPACITY) % ORDER_QUEUE_CAPACITY + 1;
}

static double calculateRouteDistance(Graph& graph, const int* route, int length) {
    if (route == NULL || length < 2) return 0.0;
    double total = 0.0;
    for (int i = 0; i < length - 1; i++) {
        double d = graph.getRoadDistance(route[i], route[i + 1]);
        if (d >= 0) total += d;
    }
    return total;
}

static string buildOrdersJson(const map<int, CompletedMeta>& completedMeta,
                              const map<int, double>& orderRouteDistKm) {
    ostringstream oss;
    oss << "[";
    bool first = true;

    // Active orders stored in the C++ Hash Table
    for (int i = 0; i < ORDER_CAPACITY; i++) {
        if (status[i] != 1) continue;
        const Order& o = hashTable[i];
        Place* pl = findPlaceByID(o.pickupPlaceID);
        Customer* cu = findCustomerByID(o.customerID);

        if (!first) oss << ",";
        first = false;

        oss << "{"
            << "\"id\":" << jsonStr(to_string(o.orderID))
            << ",\"orderID\":" << o.orderID
            << ",\"customerId\":" << jsonStr(to_string(o.customerID))
            << ",\"customerID\":" << o.customerID
            << ",\"customerName\":" << jsonStr(cu ? cu->customerName : ("Customer " + to_string(o.customerID)))
            << ",\"pickupId\":" << jsonStr(to_string(o.pickupPlaceID))
            << ",\"pickupPlaceID\":" << o.pickupPlaceID
            << ",\"pickupName\":" << jsonStr(pl ? pl->placeName : ("Place " + to_string(o.pickupPlaceID)))
            << ",\"pickupNode\":" << jsonStr(to_string(o.pickupLocation))
            << ",\"dropoffNode\":" << jsonStr(to_string(o.dropoffLocation))
            << ",\"dropoffName\":" << jsonStr((cu ? cu->customerName : ("Customer " + to_string(o.customerID))) + " Home (" + to_string(o.dropoffLocation) + ")")
            << ",\"priority\":" << jsonStr(priorityToLabel(o.priority))
            << ",\"priorityValue\":" << o.priority
            << ",\"deadline\":" << o.deadline
            << ",\"weight\":" << o.weight
            << ",\"status\":" << jsonStr(orderStatusToString(o.status))
            << ",\"vehicleId\":" << (o.assignedVehicleID != -1 ? jsonStr(to_string(o.assignedVehicleID)) : "null")
            << ",\"assignedVehicleID\":" << o.assignedVehicleID;

        auto dIt = orderRouteDistKm.find(o.orderID);
        if (dIt != orderRouteDistKm.end()) {
            oss << ",\"distanceKm\":" << jsonNum(dIt->second, 4);
        } else {
            oss << ",\"distanceKm\":null";
        }
        oss << ",\"inQueue\":" << (hasPendingOrder(o.orderID) ? "true" : "false")
            << "}";
    }

    // Completed orders recorded in the C++ DeliveryHistory doubly linked list
    DeliveryRecord* rec = historyHead;
    while (rec != NULL) {
        if (!first) oss << ",";
        first = false;

        auto mIt = completedMeta.find(rec->orderID);
        int placeID = (mIt != completedMeta.end()) ? mIt->second.pickupPlaceID : -1;
        int custID = (mIt != completedMeta.end()) ? mIt->second.customerID : -1;
        long long pNode = (mIt != completedMeta.end()) ? mIt->second.pickupNode : -1;
        long long dNode = (mIt != completedMeta.end()) ? mIt->second.dropoffNode : -1;
        int prio = (mIt != completedMeta.end()) ? mIt->second.priority : 2;
        int deadline = (mIt != completedMeta.end()) ? mIt->second.deadline : 0;

        Place* pl = (placeID != -1) ? findPlaceByID(placeID) : NULL;
        Customer* cu = (custID != -1) ? findCustomerByID(custID) : NULL;

        string pickupName = pl ? pl->placeName : (placeID != -1 ? ("Place " + to_string(placeID)) : "Unknown");
        string custName = cu ? cu->customerName : (custID != -1 ? ("Customer " + to_string(custID)) : "Unknown");
        string dropoffName = (dNode != -1) ? (custName + " Home (" + to_string(dNode) + ")") : custName;

        oss << "{"
            << "\"id\":" << jsonStr(to_string(rec->orderID))
            << ",\"orderID\":" << rec->orderID
            << ",\"customerId\":" << jsonStr(custID != -1 ? to_string(custID) : "")
            << ",\"customerID\":" << custID
            << ",\"customerName\":" << jsonStr(custName)
            << ",\"pickupId\":" << jsonStr(placeID != -1 ? to_string(placeID) : "")
            << ",\"pickupPlaceID\":" << placeID
            << ",\"pickupName\":" << jsonStr(pickupName)
            << ",\"pickupNode\":" << jsonStr(pNode != -1 ? to_string(pNode) : "")
            << ",\"dropoffNode\":" << jsonStr(dNode != -1 ? to_string(dNode) : "")
            << ",\"dropoffName\":" << jsonStr(dropoffName)
            << ",\"priority\":" << jsonStr(priorityToLabel(prio))
            << ",\"priorityValue\":" << prio
            << ",\"deadline\":" << deadline
            << ",\"weight\":1"
            << ",\"status\":\"Completed\""
            << ",\"vehicleId\":" << jsonStr(to_string(rec->vehicleID))
            << ",\"assignedVehicleID\":" << rec->vehicleID
            << ",\"distanceKm\":" << jsonNum(rec->distanceTravelled, 4)
            << ",\"inQueue\":false"
            << "}";

        rec = rec->next;
    }

    oss << "]";
    return oss.str();
}

static string buildVehiclesJson(RoadNode* nodes, int totalNodes) {
    ostringstream oss;
    oss << "[";
    Vehicle* temp = vehicleHead;
    bool first = true;
    while (temp != NULL) {
        if (!first) oss << ",";
        first = false;

        long long osmNodeId = -1;
        double lat = NAN, lon = NAN;
        if (temp->currentNode >= 0 && temp->currentNode < totalNodes) {
            osmNodeId = nodes[temp->currentNode].id;
            lat = nodes[temp->currentNode].latitude;
            lon = nodes[temp->currentNode].longitude;
        }

        string statusStr = "Available";
        if (!temp->isAvailable) {
            const Order* o = findOrderByID(temp->assignedOrderID);
            if (o != NULL && o->status == PICKED_UP) {
                statusStr = "Completing";
            } else {
                statusStr = "Busy";
            }
        }

        oss << "{"
            << "\"id\":" << jsonStr(to_string(temp->vehicleID))
            << ",\"vehicleID\":" << temp->vehicleID
            << ",\"driverName\":" << jsonStr(temp->driverName)
            << ",\"type\":" << jsonStr(temp->vehicleType)
            << ",\"vehicleType\":" << jsonStr(temp->vehicleType)
            << ",\"currentNodeIndex\":" << temp->currentNode
            << ",\"currentNodeId\":" << (osmNodeId != -1 ? jsonStr(to_string(osmNodeId)) : "null")
            << ",\"currentLocation\":" << jsonStr("Node " + to_string(osmNodeId) + " (idx " + to_string(temp->currentNode) + ")")
            << ",\"lat\":" << jsonNum(lat, 7)
            << ",\"lon\":" << jsonNum(lon, 7)
            << ",\"isAvailable\":" << (temp->isAvailable ? "true" : "false")
            << ",\"status\":" << jsonStr(statusStr)
            << ",\"assignedOrderId\":" << (temp->assignedOrderID != -1 ? jsonStr(to_string(temp->assignedOrderID)) : "null")
            << ",\"assignedOrderID\":" << temp->assignedOrderID
            << ",\"distanceTravelledKm\":" << jsonNum(temp->distanceTravelled, 4)
            << ",\"routeLength\":" << temp->routeLength
            << ",\"routePosition\":" << temp->routePosition
            << "}";

        temp = temp->next;
    }
    oss << "]";
    return oss.str();
}

static string buildVehiclePositionsJson(RoadNode* nodes, int totalNodes) {
    ostringstream oss;
    oss << "[";
    Vehicle* temp = vehicleHead;
    bool first = true;
    while (temp != NULL) {
        if (!first) oss << ",";
        first = false;

        long long osmNodeId = -1;
        double lat = NAN, lon = NAN;
        if (temp->currentNode >= 0 && temp->currentNode < totalNodes) {
            osmNodeId = nodes[temp->currentNode].id;
            lat = nodes[temp->currentNode].latitude;
            lon = nodes[temp->currentNode].longitude;
        }

        string statusStr = "Available";
        if (!temp->isAvailable) {
            const Order* o = findOrderByID(temp->assignedOrderID);
            if (o != NULL && o->status == PICKED_UP) {
                statusStr = "Completing";
            } else {
                statusStr = "Busy";
            }
        }

        oss << "{"
            << "\"vehicle_id\":" << jsonStr(to_string(temp->vehicleID))
            << ",\"node_id\":" << (osmNodeId != -1 ? jsonStr(to_string(osmNodeId)) : "null")
            << ",\"node_index\":" << temp->currentNode
            << ",\"lat\":" << jsonNum(lat, 7)
            << ",\"lon\":" << jsonNum(lon, 7)
            << ",\"status\":" << jsonStr(statusStr)
            << ",\"active_order_id\":" << (temp->assignedOrderID != -1 ? jsonStr(to_string(temp->assignedOrderID)) : "null")
            << ",\"distance_travelled_km\":" << jsonNum(temp->distanceTravelled, 4)
            << "}";

        temp = temp->next;
    }
    oss << "]";
    return oss.str();
}

static string buildRoutesJson(Graph& graph, RoadNode* nodes, int totalNodes,
                              const vector<RouteSnapshot>& completedRoutes,
                              const RouteSnapshot* customRoute) {
    ostringstream oss;
    oss << "[";
    bool first = true;

    // Active routes currently assigned to vehicles in C++
    Vehicle* temp = vehicleHead;
    while (temp != NULL) {
        if (temp->route != NULL && temp->routeLength >= 2) {
            if (!first) oss << ",";
            first = false;

            double distKm = calculateRouteDistance(graph, temp->route, temp->routeLength);
            oss << "{"
                << "\"route_id\":" << jsonStr("active-" + to_string(temp->vehicleID) + "-" + to_string(temp->assignedOrderID))
                << ",\"order_id\":" << (temp->assignedOrderID != -1 ? jsonStr(to_string(temp->assignedOrderID)) : "null")
                << ",\"vehicle_id\":" << jsonStr(to_string(temp->vehicleID))
                << ",\"status\":\"active\""
                << ",\"distance_km\":" << jsonNum(distKm, 4)
                << ",\"node_ids\":[";
            for (int i = 0; i < temp->routeLength; i++) {
                if (i > 0) oss << ",";
                int idx = temp->route[i];
                if (idx >= 0 && idx < totalNodes) {
                    oss << jsonStr(to_string(nodes[idx].id));
                }
            }
            oss << "]}";
        }
        temp = temp->next;
    }

    // Completed delivery routes captured from C++ Dijkstra
    for (const auto& r : completedRoutes) {
        if (r.nodeIds.size() < 2) continue;
        if (!first) oss << ",";
        first = false;
        oss << "{"
            << "\"route_id\":" << jsonStr(r.routeId)
            << ",\"order_id\":" << (r.orderID != -1 ? jsonStr(to_string(r.orderID)) : "null")
            << ",\"vehicle_id\":" << (r.vehicleID != -1 ? jsonStr(to_string(r.vehicleID)) : "null")
            << ",\"status\":" << jsonStr(r.status)
            << ",\"distance_km\":" << jsonNum(r.distanceKm, 4)
            << ",\"travel_time_min\":" << jsonNum(r.travelTimeMin, 3)
            << ",\"node_ids\":[";
        for (size_t i = 0; i < r.nodeIds.size(); i++) {
            if (i > 0) oss << ",";
            oss << jsonStr(to_string(r.nodeIds[i]));
        }
        oss << "]}";
    }

    // Optional last ad-hoc Dijkstra route calculation requested by user
    if (customRoute != NULL && customRoute->nodeIds.size() >= 2) {
        if (!first) oss << ",";
        first = false;
        oss << "{"
            << "\"route_id\":" << jsonStr(customRoute->routeId)
            << ",\"order_id\":null"
            << ",\"vehicle_id\":null"
            << ",\"status\":\"active\""
            << ",\"distance_km\":" << jsonNum(customRoute->distanceKm, 4)
            << ",\"travel_time_min\":" << jsonNum(customRoute->travelTimeMin, 3)
            << ",\"node_ids\":[";
        for (size_t i = 0; i < customRoute->nodeIds.size(); i++) {
            if (i > 0) oss << ",";
            oss << jsonStr(to_string(customRoute->nodeIds[i]));
        }
        oss << "]}";
    }

    oss << "]";
    return oss.str();
}

static string buildHistoryJson(const map<int, CompletedMeta>& completedMeta) {
    ostringstream oss;
    oss << "[";
    // Return newest-first (traversing doubly linked list from historyTail backwards)
    DeliveryRecord* temp = historyTail;
    bool first = true;
    while (temp != NULL) {
        if (!first) oss << ",";
        first = false;

        auto mIt = completedMeta.find(temp->orderID);
        int placeID = (mIt != completedMeta.end()) ? mIt->second.pickupPlaceID : -1;
        int custID = (mIt != completedMeta.end()) ? mIt->second.customerID : -1;
        long long dNode = (mIt != completedMeta.end()) ? mIt->second.dropoffNode : -1;

        Place* pl = (placeID != -1) ? findPlaceByID(placeID) : NULL;
        Customer* cu = (custID != -1) ? findCustomerByID(custID) : NULL;

        string pickupName = pl ? pl->placeName : (placeID != -1 ? ("Place " + to_string(placeID)) : "Unknown");
        string custName = cu ? cu->customerName : (custID != -1 ? ("Customer " + to_string(custID)) : "Unknown");
        string dropoffName = (dNode != -1) ? (custName + " Home (" + to_string(dNode) + ")") : custName;

        oss << "{"
            << "\"orderId\":" << jsonStr(to_string(temp->orderID))
            << ",\"orderID\":" << temp->orderID
            << ",\"vehicleId\":" << jsonStr(to_string(temp->vehicleID))
            << ",\"vehicleID\":" << temp->vehicleID
            << ",\"pickupName\":" << jsonStr(pickupName)
            << ",\"dropoffName\":" << jsonStr(dropoffName)
            << ",\"distanceKm\":" << jsonNum(temp->distanceTravelled, 4)
            << ",\"distance_km\":" << jsonNum(temp->distanceTravelled, 4)
            << ",\"status\":" << jsonStr(temp->result)
            << ",\"dataSource\":\"C++ ENGINE\""
            << "}";

        temp = temp->prev;
    }
    oss << "]";
    return oss.str();
}

static string buildPlacesJson() {
    ostringstream oss;
    oss << "[";
    for (int i = 0; i < placeCount; i++) {
        if (i > 0) oss << ",";
        oss << "{"
            << "\"place_id\":" << places[i].placeID
            << ",\"place_name\":" << jsonStr(places[i].placeName)
            << ",\"latitude\":" << jsonNum(places[i].latitude, 7)
            << ",\"longitude\":" << jsonNum(places[i].longitude, 7)
            << ",\"node_id\":" << jsonStr(to_string(places[i].nodeID))
            << ",\"place_type\":" << jsonStr(places[i].placeType)
            << ",\"nearest_distance_km\":" << jsonNum(places[i].nearestDistance, 4)
            << "}";
    }
    oss << "]";
    return oss.str();
}

static string buildCustomersJson() {
    ostringstream oss;
    oss << "[";
    for (int i = 0; i < customerCount; i++) {
        if (i > 0) oss << ",";
        oss << "{"
            << "\"customer_id\":" << customers[i].customerID
            << ",\"customer_name\":" << jsonStr(customers[i].customerName)
            << ",\"home_node_id\":" << jsonStr(to_string(customers[i].homeNodeID))
            << ",\"home_latitude\":" << jsonNum(customers[i].homeLatitude, 7)
            << ",\"home_longitude\":" << jsonNum(customers[i].homeLongitude, 7)
            << "}";
    }
    oss << "]";
    return oss.str();
}

static void clearDeliveryHistory() {
    DeliveryRecord* curr = historyHead;
    while (curr != NULL) {
        DeliveryRecord* next = curr->next;
        delete curr;
        curr = next;
    }
    historyHead = NULL;
    historyTail = NULL;
}

static void clearOrderStructures() {
    front = -1;
    rear = -1;
    heapSize = 0;
    for (int i = 0; i < ORDER_CAPACITY; i++) {
        status[i] = 0;
        hashTable[i] = Order();
    }
}

static int countActiveOrders() {
    int count = 0;
    for (int i = 0; i < ORDER_CAPACITY; i++) {
        if (status[i] == 1) count++;
    }
    return count;
}

static int countVehicles() {
    int count = 0;
    Vehicle* temp = vehicleHead;
    while (temp != NULL) {
        count++;
        temp = temp->next;
    }
    return count;
}

// Helper to resolve either a graph array index or an OSM node_id string to graph index.
static int resolveNodeArg(RoadNode* nodes, int totalNodes, const string& arg) {
    long long val = -1;
    if (!parseLongLongStrict(arg, val)) return -1;
    int byOsm = findNodeIndex(nodes, totalNodes, val);
    if (byOsm != -1) return byOsm;
    if (val >= 0 && val < totalNodes) return (int)val;
    return -1;
}

// Redirect cout temporarily to capture output produced by existing C++ functions.
struct CoutCapture {
    streambuf* oldBuf;
    ostringstream buffer;
    CoutCapture() {
        oldBuf = cout.rdbuf(buffer.rdbuf());
    }
    string str() {
        string s = buffer.str();
        while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
        return s;
    }
    ~CoutCapture() {
        cout.rdbuf(oldBuf);
    }
};

static void emit(const string& jsonLine) {
    cout << jsonLine << "\n" << flush;
}

int main() {
    // Load city datasets using the exact existing C++ loaders
    RoadNode* nodes = NULL;
    int totalNodes = 0;
    string startupLog;
    {
        CoutCapture cap;
        totalNodes = loadNodes(nodes);
        startupLog += cap.str();
    }
    if (totalNodes == 0) {
        emit("{\"ok\":false,\"error\":\"Could not load road nodes from nodes.csv\",\"log\":" + jsonStr(startupLog) + "}");
        delete[] nodes;
        return 1;
    }

    Graph graph(totalNodes);
    bool roadsOk = false;
    {
        CoutCapture cap;
        roadsOk = loadRoads(graph, nodes, totalNodes);
        startupLog += "\n" + cap.str();
    }
    if (!roadsOk) {
        emit("{\"ok\":false,\"error\":\"Could not load road network from roads.csv\",\"log\":" + jsonStr(startupLog) + "}");
        delete[] nodes;
        return 1;
    }

    bool placesOk = false;
    {
        CoutCapture cap;
        placesOk = loadPlaces() && validatePlaceNodes(nodes, totalNodes);
        startupLog += "\n" + cap.str();
    }
    if (!placesOk) {
        emit("{\"ok\":false,\"error\":\"Could not load/validate places from places.csv\",\"log\":" + jsonStr(startupLog) + "}");
        delete[] nodes;
        return 1;
    }

    bool customersOk = false;
    {
        CoutCapture cap;
        customersOk = loadCustomers() && validateCustomerNodes(nodes, totalNodes);
        startupLog += "\n" + cap.str();
    }
    if (!customersOk) {
        emit("{\"ok\":false,\"error\":\"Could not load/validate customers from customers.csv\",\"log\":" + jsonStr(startupLog) + "}");
        delete[] nodes;
        return 1;
    }

    RoadBlockStack roadBlockStack;
    vector<BlockedRoadInfo> blockedRoads;
    map<int, CompletedMeta> completedMeta;
    map<int, double> orderRouteDistKm;
    vector<RouteSnapshot> completedRoutes;
    RouteSnapshot customRoute;
    bool hasCustomRoute = false;
    int routeSeq = 1;

    // Signal readiness to the Node.js bridge
    {
        ostringstream ready;
        ready << "{\"ok\":true,\"ready\":true,\"engine\":\"cpp\""
              << ",\"nodesLoaded\":" << totalNodes
              << ",\"placesLoaded\":" << placeCount
              << ",\"customersLoaded\":" << customerCount
              << ",\"log\":" << jsonStr(startupLog) << "}";
        emit(ready.str());
    }

    string line;
    while (getline(cin, line)) {
        line = trimCR(line);
        if (line.empty()) continue;

        vector<string> parts = splitTab(line);
        string cmd = parts[0];

        if (cmd == "PING") {
            ostringstream oss;
            oss << "{\"ok\":true,\"engine\":\"cpp\""
                << ",\"nodesLoaded\":" << totalNodes
                << ",\"placesLoaded\":" << placeCount
                << ",\"customersLoaded\":" << customerCount
                << ",\"activeOrders\":" << countActiveOrders()
                << ",\"completedDeliveries\":" << countDeliveries()
                << ",\"queueSize\":" << queueCount()
                << ",\"heapSize\":" << heapSize
                << ",\"vehicleCount\":" << countVehicles()
                << ",\"blockedRoads\":" << blockedRoads.size()
                << "}";
            emit(oss.str());
        }
        else if (cmd == "GET_ORDERS") {
            emit("{\"ok\":true,\"data\":" + buildOrdersJson(completedMeta, orderRouteDistKm) + "}");
        }
        else if (cmd == "GET_VEHICLES") {
            emit("{\"ok\":true,\"data\":" + buildVehiclesJson(nodes, totalNodes) + "}");
        }
        else if (cmd == "GET_POSITIONS") {
            emit("{\"ok\":true,\"data\":" + buildVehiclePositionsJson(nodes, totalNodes) + "}");
        }
        else if (cmd == "GET_ROUTES") {
            emit("{\"ok\":true,\"data\":" + buildRoutesJson(graph, nodes, totalNodes, completedRoutes, hasCustomRoute ? &customRoute : NULL) + "}");
        }
        else if (cmd == "GET_HISTORY") {
            emit("{\"ok\":true,\"data\":" + buildHistoryJson(completedMeta) + "}");
        }
        else if (cmd == "GET_PLACES") {
            emit("{\"ok\":true,\"data\":" + buildPlacesJson() + "}");
        }
        else if (cmd == "GET_CUSTOMERS") {
            emit("{\"ok\":true,\"data\":" + buildCustomersJson() + "}");
        }
        else if (cmd == "GET_BLOCKED") {
            ostringstream oss;
            oss << "{\"ok\":true,\"data\":[";
            for (size_t i = 0; i < blockedRoads.size(); i++) {
                if (i > 0) oss << ",";
                long long fromOsm = nodes[blockedRoads[i].from].id;
                long long toOsm = nodes[blockedRoads[i].to].id;
                oss << "{\"fromIndex\":" << blockedRoads[i].from
                    << ",\"toIndex\":" << blockedRoads[i].to
                    << ",\"fromNodeId\":" << jsonStr(to_string(fromOsm))
                    << ",\"toNodeId\":" << jsonStr(to_string(toOsm)) << "}";
            }
            oss << "]}";
            emit(oss.str());
        }
        else if (cmd == "GET_STATE") {
            ostringstream oss;
            oss << "{\"ok\":true"
                << ",\"queueSize\":" << queueCount()
                << ",\"heapSize\":" << heapSize
                << ",\"activeOrders\":" << countActiveOrders()
                << ",\"completedDeliveries\":" << countDeliveries()
                << ",\"vehicleCount\":" << countVehicles()
                << ",\"blockedRoadsCount\":" << blockedRoads.size()
                << ",\"orders\":" << buildOrdersJson(completedMeta, orderRouteDistKm)
                << ",\"vehicles\":" << buildVehiclesJson(nodes, totalNodes)
                << ",\"positions\":" << buildVehiclePositionsJson(nodes, totalNodes)
                << ",\"routes\":" << buildRoutesJson(graph, nodes, totalNodes, completedRoutes, hasCustomRoute ? &customRoute : NULL)
                << ",\"history\":" << buildHistoryJson(completedMeta)
                << "}";
            emit(oss.str());
        }
        else if (cmd == "ADD_VEHICLE") {
            if (parts.size() < 5) {
                emit("{\"ok\":false,\"error\":\"Usage: ADD_VEHICLE\\tvehicleID\\tdriverName\\tvehicleType\\tnode\"}");
                continue;
            }
            int vehicleID = 0;
            if (!parseIntStrict(parts[1], vehicleID) || vehicleID <= 0) {
                emit("{\"ok\":false,\"error\":\"Vehicle ID must be a positive integer.\"}");
                continue;
            }
            string driverName = parts[2];
            string vehicleType = parts[3];
            if (driverName.empty() || vehicleType.empty()) {
                emit("{\"ok\":false,\"error\":\"Driver name and vehicle type are required.\"}");
                continue;
            }
            int nodeIdx = resolveNodeArg(nodes, totalNodes, parts[4]);
            if (nodeIdx < 0 || nodeIdx >= totalNodes) {
                emit("{\"ok\":false,\"error\":\"Invalid starting node index or node ID.\"}");
                continue;
            }
            if (SearchVehicle(vehicleID) != NULL) {
                emit("{\"ok\":false,\"error\":\"Vehicle with ID " + to_string(vehicleID) + " already exists.\"}");
                continue;
            }
            string log;
            {
                CoutCapture cap;
                AddVehicle(vehicleID, driverName, vehicleType, nodeIdx);
                log = cap.str();
            }
            emit("{\"ok\":true,\"log\":" + jsonStr(log) + ",\"vehicleId\":" + jsonStr(to_string(vehicleID)) + ",\"nodeIndex\":" + to_string(nodeIdx) + ",\"nodeId\":" + jsonStr(to_string(nodes[nodeIdx].id)) + "}");
        }
        else if (cmd == "UPDATE_VEHICLE") {
            if (parts.size() < 4) {
                emit("{\"ok\":false,\"error\":\"Usage: UPDATE_VEHICLE\\tvehicleID\\tdriverName\\tvehicleType\"}");
                continue;
            }
            int vehicleID = 0;
            if (!parseIntStrict(parts[1], vehicleID) || vehicleID <= 0) {
                emit("{\"ok\":false,\"error\":\"Invalid vehicle ID.\"}");
                continue;
            }
            Vehicle* v = SearchVehicle(vehicleID);
            if (v == NULL) {
                emit("{\"ok\":false,\"error\":\"Vehicle not found.\"}");
                continue;
            }
            if (!parts[2].empty()) v->driverName = parts[2];
            if (!parts[3].empty()) v->vehicleType = parts[3];
            emit("{\"ok\":true,\"log\":" + jsonStr("Vehicle " + to_string(vehicleID) + " updated.") + "}");
        }
        else if (cmd == "REMOVE_VEHICLE") {
            if (parts.size() < 2) {
                emit("{\"ok\":false,\"error\":\"Usage: REMOVE_VEHICLE\\tvehicleID\"}");
                continue;
            }
            int vehicleID = 0;
            if (!parseIntStrict(parts[1], vehicleID) || vehicleID <= 0) {
                emit("{\"ok\":false,\"error\":\"Invalid vehicle ID.\"}");
                continue;
            }
            Vehicle* v = SearchVehicle(vehicleID);
            if (v == NULL) {
                emit("{\"ok\":false,\"error\":\"Vehicle not found.\"}");
                continue;
            }
            if (!v->isAvailable) {
                emit("{\"ok\":false,\"error\":\"Cannot remove a busy vehicle.\"}");
                continue;
            }
            bool removed = RemoveVehicle(vehicleID);
            if (!removed) {
                emit("{\"ok\":false,\"error\":\"Could not remove vehicle.\"}");
                continue;
            }
            emit("{\"ok\":true,\"log\":" + jsonStr("Vehicle " + to_string(vehicleID) + " removed.") + "}");
        }
        else if (cmd == "CREATE_ORDER") {
            if (parts.size() < 6) {
                emit("{\"ok\":false,\"error\":\"Usage: CREATE_ORDER\\torderID\\tplaceID\\tcustomerID\\tpriority\\tdeadline\"}");
                continue;
            }
            Order newOrder;
            int placeID = 0, customerID = 0;
            if (!parseIntStrict(parts[1], newOrder.orderID) || newOrder.orderID <= 0) {
                emit("{\"ok\":false,\"error\":\"Order ID must be a positive integer.\"}");
                continue;
            }
            if (!parseIntStrict(parts[2], placeID)) {
                emit("{\"ok\":false,\"error\":\"Invalid pickup place ID.\"}");
                continue;
            }
            if (!parseIntStrict(parts[3], customerID)) {
                emit("{\"ok\":false,\"error\":\"Invalid customer ID.\"}");
                continue;
            }
            if (!parseIntStrict(parts[4], newOrder.priority) || newOrder.priority <= 0) {
                emit("{\"ok\":false,\"error\":\"Order priority must be a positive integer.\"}");
                continue;
            }
            if (!parseIntStrict(parts[5], newOrder.deadline) || newOrder.deadline <= 0) {
                emit("{\"ok\":false,\"error\":\"Order deadline must be a positive integer.\"}");
                continue;
            }
            newOrder.status = WAITING;
            newOrder.assignedVehicleID = -1;

            string log;
            bool ok = false;
            {
                CoutCapture cap;
                if (!assignPlaceToOrder(newOrder, placeID)) {
                    log = cap.str();
                } else if (!assignCustomerToOrder(newOrder, customerID)) {
                    log = cap.str();
                } else if (isFull()) {
                    cout << "Order queue is full!" << endl;
                    log = cap.str();
                } else if (!insertHashTable(newOrder)) {
                    log = cap.str();
                } else {
                    enqueue(newOrder);
                    ok = true;
                    log = cap.str();
                }
            }
            if (!ok) {
                emit("{\"ok\":false,\"error\":" + jsonStr(log.empty() ? "Could not create order." : log) + "}");
                continue;
            }

            // Compute actual C++ Dijkstra pickup-to-dropoff reference distance
            int pIdx = findNodeIndex(nodes, totalNodes, newOrder.pickupLocation);
            int dIdx = findNodeIndex(nodes, totalNodes, newOrder.dropoffLocation);
            if (pIdx != -1 && dIdx != -1) {
                double dKm = graph.dijkstra(pIdx, dIdx, false, false);
                if (dKm < 1e18) orderRouteDistKm[newOrder.orderID] = dKm;
            }

            emit("{\"ok\":true,\"orderId\":" + jsonStr(to_string(newOrder.orderID)) + ",\"log\":" + jsonStr("Order " + to_string(newOrder.orderID) + " created and added to circular queue.") + "}");
        }
        else if (cmd == "PROCESS_QUEUE") {
            string log;
            {
                CoutCapture cap;
                processQueueToHeap();
                log = cap.str();
            }
            emit("{\"ok\":true,\"queueSize\":" + to_string(queueCount()) + ",\"heapSize\":" + to_string(heapSize) + ",\"log\":" + jsonStr(log) + "}");
        }
        else if (cmd == "DISPATCH") {
            string log;
            {
                CoutCapture cap;
                dispatchOrders(graph, nodes, totalNodes);
                log = cap.str();
            }
            // Immediately compute route to pickup for any newly assigned vehicle without a route
            Vehicle* v = vehicleHead;
            while (v != NULL) {
                if (!v->isAvailable && v->assignedOrderID != -1 && v->route == NULL) {
                    const Order* o = findOrderByID(v->assignedOrderID);
                    if (o != NULL && o->status == ASSIGNED) {
                        int pickupIdx = findNodeIndex(nodes, totalNodes, o->pickupLocation);
                        if (pickupIdx != -1) {
                            CoutCapture cap2;
                            setVehicleRoute(v, graph, pickupIdx);
                        }
                    }
                }
                v = v->next;
            }
            emit("{\"ok\":true,\"log\":" + jsonStr(log) + "}");
        }
        else if (cmd == "MOVE_PICKUP") {
            if (parts.size() < 2) {
                emit("{\"ok\":false,\"error\":\"Usage: MOVE_PICKUP\\torderID\"}");
                continue;
            }
            int orderID = 0;
            if (!parseIntStrict(parts[1], orderID)) {
                emit("{\"ok\":false,\"error\":\"Invalid order ID.\"}");
                continue;
            }
            const Order* order = findOrderByID(orderID);
            if (order == NULL) {
                emit("{\"ok\":false,\"error\":\"Order not found.\"}");
                continue;
            }
            Vehicle* vehicle = SearchVehicle(order->assignedVehicleID);
            if (vehicle == NULL) {
                emit("{\"ok\":false,\"error\":\"Assigned vehicle not found.\"}");
                continue;
            }
            string log;
            {
                CoutCapture cap;
                moveVehicleToPickup(vehicle, *order, graph, nodes, totalNodes);
                log = cap.str();
            }
            emit("{\"ok\":true,\"log\":" + jsonStr(log) + "}");
        }
        else if (cmd == "MOVE_DROPOFF") {
            if (parts.size() < 2) {
                emit("{\"ok\":false,\"error\":\"Usage: MOVE_DROPOFF\\torderID\"}");
                continue;
            }
            int orderID = 0;
            if (!parseIntStrict(parts[1], orderID)) {
                emit("{\"ok\":false,\"error\":\"Invalid order ID.\"}");
                continue;
            }
            const Order* order = findOrderByID(orderID);
            if (order == NULL) {
                emit("{\"ok\":false,\"error\":\"Order not found.\"}");
                continue;
            }
            Vehicle* vehicle = SearchVehicle(order->assignedVehicleID);
            if (vehicle == NULL) {
                emit("{\"ok\":false,\"error\":\"Assigned vehicle not found.\"}");
                continue;
            }
            // Capture metadata & route before CompleteDelivery removes order from hash table
            CompletedMeta meta;
            meta.orderID = order->orderID;
            meta.pickupPlaceID = order->pickupPlaceID;
            meta.customerID = order->customerID;
            meta.pickupNode = order->pickupLocation;
            meta.dropoffNode = order->dropoffLocation;
            meta.priority = order->priority;
            meta.deadline = order->deadline;

            RouteSnapshot snap;
            snap.routeId = "done-" + to_string(routeSeq++) + "-" + to_string(order->orderID);
            snap.orderID = order->orderID;
            snap.vehicleID = vehicle->vehicleID;
            snap.status = "completed";

            int dropoffIdx = findNodeIndex(nodes, totalNodes, order->dropoffLocation);
            int pLen = 0;
            int* rawPath = graph.getShortestPath(vehicle->currentNode, dropoffIdx, pLen);
            if (rawPath != NULL) {
                snap.distanceKm = calculateRouteDistance(graph, rawPath, pLen);
                for (int i = 0; i < pLen; i++) {
                    if (rawPath[i] >= 0 && rawPath[i] < totalNodes) {
                        snap.nodeIds.push_back(nodes[rawPath[i]].id);
                    }
                }
                delete[] rawPath;
            }

            string log;
            {
                CoutCapture cap;
                moveVehicleToDropoff(vehicle, *order, graph, nodes, totalNodes);
                log = cap.str();
            }
            if (searchHistory(meta.orderID) != NULL) {
                completedMeta[meta.orderID] = meta;
                if (snap.nodeIds.size() >= 2) completedRoutes.push_back(snap);
            }
            emit("{\"ok\":true,\"log\":" + jsonStr(log) + "}");
        }
        else if (cmd == "STEP_SIMULATION") {
            // Advance the automated simulation using the existing C++ functions.
            vector<string> events;
            bool anyChange = false;

            // 1. Move waiting orders from circular queue into MaxHeap
            if (!isEmpty()) {
                CoutCapture cap;
                processQueueToHeap();
                string msg = cap.str();
                if (!msg.empty()) {
                    events.push_back("{\"type\":\"info\",\"refId\":\"HEAP\",\"description\":" + jsonStr(msg) + "}");
                    anyChange = true;
                }
            }

            // 2. Dispatch highest-priority waiting order while an available vehicle exists
            bool hasAvailableVehicle = false;
            for (Vehicle* v = vehicleHead; v != NULL; v = v->next) {
                if (v->isAvailable) { hasAvailableVehicle = true; break; }
            }
            if (hasAvailableVehicle && (!isHeapEmpty() || !isEmpty())) {
                CoutCapture cap;
                dispatchOrders(graph, nodes, totalNodes);
                string msg = cap.str();
                if (!msg.empty()) {
                    // Replace newlines for compact event text
                    for (char& ch : msg) if (ch == '\n' || ch == '\r') ch = ' ';
                    events.push_back("{\"type\":\"route\",\"refId\":\"DISPATCH\",\"description\":" + jsonStr(msg) + "}");
                    anyChange = true;
                }
            }

            // 3. Advance each busy vehicle one step along its C++ Dijkstra route
            for (Vehicle* v = vehicleHead; v != NULL; v = v->next) {
                if (v->isAvailable || v->assignedOrderID == -1) continue;
                Order* o = findStoredOrder(v->assignedOrderID);
                if (o == NULL) continue;

                if (o->status == ASSIGNED) {
                    int pickupIdx = findNodeIndex(nodes, totalNodes, o->pickupLocation);
                    if (pickupIdx == -1) continue;

                    // Ensure vehicle has a route ending at pickupIdx
                    if (v->route == NULL || v->routeLength == 0 || v->route[v->routeLength - 1] != pickupIdx) {
                        CoutCapture cap;
                        setVehicleRoute(v, graph, pickupIdx);
                        if (v->route == NULL) {
                            events.push_back("{\"type\":\"warning\",\"refId\":\"ORD-" + to_string(o->orderID) + "\",\"description\":" + jsonStr("No route to pickup for Vehicle " + to_string(v->vehicleID) + ".") + "}");
                            continue;
                        }
                        anyChange = true;
                    }

                    if (v->currentNode != pickupIdx) {
                        CoutCapture cap;
                        bool moved = moveVehicleOneStep(v, graph);
                        if (!moved) {
                            // Road may have been blocked; recalculate via C++ Dijkstra
                            setVehicleRoute(v, graph, pickupIdx);
                            events.push_back("{\"type\":\"warning\",\"refId\":\"REROUTE\",\"description\":" + jsonStr("Road blocked; recalculated route for Vehicle " + to_string(v->vehicleID) + ".") + "}");
                            anyChange = true;
                            continue;
                        }
                        anyChange = true;
                    }

                    if (v->currentNode == pickupIdx) {
                        o->status = PICKED_UP;
                        syncOrderCopies(o->orderID);
                        int dropoffIdx = findNodeIndex(nodes, totalNodes, o->dropoffLocation);
                        if (dropoffIdx != -1) {
                            CoutCapture cap;
                            setVehicleRoute(v, graph, dropoffIdx);
                        }
                        events.push_back("{\"type\":\"info\",\"refId\":\"" + to_string(o->orderID) + "\",\"description\":" + jsonStr("Vehicle " + to_string(v->vehicleID) + " picked up Order #" + to_string(o->orderID) + " and routed to customer.") + "}");
                        anyChange = true;
                    }
                }
                else if (o->status == PICKED_UP) {
                    int dropoffIdx = findNodeIndex(nodes, totalNodes, o->dropoffLocation);
                    if (dropoffIdx == -1) continue;

                    if (v->route == NULL || v->routeLength == 0 || v->route[v->routeLength - 1] != dropoffIdx) {
                        CoutCapture cap;
                        setVehicleRoute(v, graph, dropoffIdx);
                        if (v->route == NULL) {
                            events.push_back("{\"type\":\"warning\",\"refId\":\"ORD-" + to_string(o->orderID) + "\",\"description\":" + jsonStr("No route to customer for Vehicle " + to_string(v->vehicleID) + ".") + "}");
                            continue;
                        }
                        anyChange = true;
                    }

                    if (v->currentNode != dropoffIdx) {
                        CoutCapture cap;
                        bool moved = moveVehicleOneStep(v, graph);
                        if (!moved) {
                            setVehicleRoute(v, graph, dropoffIdx);
                            events.push_back("{\"type\":\"warning\",\"refId\":\"REROUTE\",\"description\":" + jsonStr("Road blocked; recalculated drop-off route for Vehicle " + to_string(v->vehicleID) + ".") + "}");
                            anyChange = true;
                            continue;
                        }
                        anyChange = true;
                    }

                    if (v->currentNode == dropoffIdx) {
                        CompletedMeta meta;
                        meta.orderID = o->orderID;
                        meta.pickupPlaceID = o->pickupPlaceID;
                        meta.customerID = o->customerID;
                        meta.pickupNode = o->pickupLocation;
                        meta.dropoffNode = o->dropoffLocation;
                        meta.priority = o->priority;
                        meta.deadline = o->deadline;

                        RouteSnapshot snap;
                        snap.routeId = "done-" + to_string(routeSeq++) + "-" + to_string(o->orderID);
                        snap.orderID = o->orderID;
                        snap.vehicleID = v->vehicleID;
                        snap.status = "completed";
                        if (v->route != NULL && v->routeLength >= 2) {
                            snap.distanceKm = calculateRouteDistance(graph, v->route, v->routeLength);
                            for (int i = 0; i < v->routeLength; i++) {
                                if (v->route[i] >= 0 && v->route[i] < totalNodes) {
                                    snap.nodeIds.push_back(nodes[v->route[i]].id);
                                }
                            }
                        }

                        int ordId = o->orderID;
                        int vehId = v->vehicleID;
                        double distVal = v->distanceTravelled;
                        string log;
                        {
                            CoutCapture cap;
                            CompleteDelivery(*o, graph, nodes, totalNodes);
                            log = cap.str();
                        }
                        if (searchHistory(ordId) != NULL) {
                            completedMeta[ordId] = meta;
                            if (snap.nodeIds.size() >= 2) completedRoutes.push_back(snap);
                            ostringstream desc;
                            desc << "Order #" << ordId << " delivered by Vehicle " << vehId
                                 << " (" << fixed << setprecision(2) << distVal << " km).";
                            events.push_back("{\"type\":\"success\",\"refId\":\"" + to_string(ordId) + "\",\"description\":" + jsonStr(desc.str()) + "}");
                            anyChange = true;
                        }
                    }
                }
            }

            ostringstream oss;
            oss << "{\"ok\":true,\"changed\":" << (anyChange ? "true" : "false") << ",\"events\":[";
            for (size_t i = 0; i < events.size(); i++) {
                if (i > 0) oss << ",";
                oss << events[i];
            }
            oss << "]}";
            emit(oss.str());
        }
        else if (cmd == "CALC_ROUTE") {
            if (parts.size() < 3) {
                emit("{\"ok\":false,\"error\":\"Usage: CALC_ROUTE\\tsource\\tdestination\\t[distance|time]\"}");
                continue;
            }
            int srcIdx = resolveNodeArg(nodes, totalNodes, parts[1]);
            int dstIdx = resolveNodeArg(nodes, totalNodes, parts[2]);
            bool useTime = (parts.size() >= 4 && (parts[3] == "time" || parts[3] == "1" || parts[3] == "true"));

            if (srcIdx == -1 || dstIdx == -1) {
                emit("{\"ok\":false,\"error\":\"Source or destination node not found in road graph.\"}");
                continue;
            }

            double metricDist = 1e18;
            double metricTime = 1e18;
            string log;
            {
                CoutCapture cap;
                metricDist = graph.dijkstra(srcIdx, dstIdx, false, !useTime);
                metricTime = graph.dijkstra(srcIdx, dstIdx, true, useTime);
                log = cap.str();
            }

            if (metricDist >= 1e18) {
                emit("{\"ok\":false,\"error\":\"No path exists between those nodes (possibly disconnected or blocked).\"}");
                continue;
            }

            int pathLen = 0;
            int* path = graph.getShortestPath(srcIdx, dstIdx, pathLen);

            RouteSnapshot snap;
            snap.routeId = "dijkstra-" + to_string(routeSeq++);
            snap.status = "active";
            snap.distanceKm = metricDist;
            snap.travelTimeMin = metricTime;

            ostringstream oss;
            oss << "{\"ok\":true"
                << ",\"mode\":" << jsonStr(useTime ? "time" : "distance")
                << ",\"sourceIndex\":" << srcIdx
                << ",\"sourceNodeId\":" << jsonStr(to_string(nodes[srcIdx].id))
                << ",\"destinationIndex\":" << dstIdx
                << ",\"destinationNodeId\":" << jsonStr(to_string(nodes[dstIdx].id))
                << ",\"distance_km\":" << jsonNum(metricDist, 4)
                << ",\"travel_time_min\":" << jsonNum(metricTime, 3)
                << ",\"log\":" << jsonStr(log)
                << ",\"node_ids\":[";

            if (path != NULL) {
                for (int i = 0; i < pathLen; i++) {
                    if (i > 0) oss << ",";
                    long long osm = nodes[path[i]].id;
                    oss << jsonStr(to_string(osm));
                    snap.nodeIds.push_back(osm);
                }
                delete[] path;
            }
            oss << "]}";

            if (snap.nodeIds.size() >= 2) {
                customRoute = snap;
                hasCustomRoute = true;
            }
            emit(oss.str());
        }
        else if (cmd == "CLEAR_CUSTOM_ROUTE") {
            hasCustomRoute = false;
            emit("{\"ok\":true}");
        }
        else if (cmd == "BLOCK_ROAD") {
            if (parts.size() < 3) {
                emit("{\"ok\":false,\"error\":\"Usage: BLOCK_ROAD\\tfrom\\tto\"}");
                continue;
            }
            int fromIdx = resolveNodeArg(nodes, totalNodes, parts[1]);
            int toIdx = resolveNodeArg(nodes, totalNodes, parts[2]);
            if (fromIdx == -1 || toIdx == -1) {
                emit("{\"ok\":false,\"error\":\"Invalid road node index or node ID.\"}");
                continue;
            }
            if (!roadBlockStack.closeRoad(graph, fromIdx, toIdx)) {
                emit("{\"ok\":false,\"error\":\"Road segment not found or already blocked.\"}");
                continue;
            }
            blockedRoads.push_back({ fromIdx, toIdx });
            emit("{\"ok\":true,\"fromIndex\":" + to_string(fromIdx) + ",\"toIndex\":" + to_string(toIdx) + ",\"fromNodeId\":" + jsonStr(to_string(nodes[fromIdx].id)) + ",\"toNodeId\":" + jsonStr(to_string(nodes[toIdx].id)) + ",\"blockedCount\":" + to_string(blockedRoads.size()) + "}");
        }
        else if (cmd == "UNDO_ROAD") {
            int fromIdx = -1, toIdx = -1;
            if (!roadBlockStack.peek(fromIdx, toIdx) || !roadBlockStack.undoRoad(graph)) {
                emit("{\"ok\":false,\"error\":\"No blocked road to undo.\"}");
                continue;
            }
            if (!blockedRoads.empty()) blockedRoads.pop_back();
            emit("{\"ok\":true,\"fromIndex\":" + to_string(fromIdx) + ",\"toIndex\":" + to_string(toIdx) + ",\"fromNodeId\":" + jsonStr(to_string(nodes[fromIdx].id)) + ",\"toNodeId\":" + jsonStr(to_string(nodes[toIdx].id)) + ",\"blockedCount\":" + to_string(blockedRoads.size()) + "}");
        }
        else if (cmd == "RESET") {
            // Undo any blocked roads using RoadBlockStack
            while (!roadBlockStack.isEmpty()) {
                roadBlockStack.undoRoad(graph);
            }
            blockedRoads.clear();
            clearVehicles();
            clearOrderStructures();
            clearDeliveryHistory();
            completedMeta.clear();
            orderRouteDistKm.clear();
            completedRoutes.clear();
            hasCustomRoute = false;
            emit("{\"ok\":true,\"log\":\"All simulation state reset in C++ engine (vehicles, orders, queue, heap, history, blocked roads).\"}");
        }
        else if (cmd == "EXIT" || cmd == "QUIT") {
            emit("{\"ok\":true,\"bye\":true}");
            break;
        }
        else {
            emit("{\"ok\":false,\"error\":" + jsonStr("Unknown command: " + cmd) + "}");
        }
    }

    // Free memory cleanly
    while (!roadBlockStack.isEmpty()) {
        roadBlockStack.undoRoad(graph);
    }
    clearVehicles();
    clearDeliveryHistory();
    delete[] nodes;
    return 0;
}
