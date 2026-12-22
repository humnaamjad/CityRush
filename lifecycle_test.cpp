#include "Graph.h"
#include "Order.h"
#include "Vehicle.h"
#include "DeliveryHistory.h"
#include "RoadBlockStack.h"
#include <cassert>
#include <cmath>

Order makeOrder(int id, long long pickup, long long dropoff){
    Order order{};
    order.orderID = id;
    order.pickupLocation = pickup;
    order.dropoffLocation = dropoff;
    order.priority = 5;
    return order;
}

int main(){
    RoadNode nodes[4] = {{10, 0, 0}, {20, 0, 0}, {30, 0, 0}, {40, 0, 0}};
    Graph graph(4);
    graph.addDirectedEdge(0, 1, 1, 1);
    graph.addDirectedEdge(0, 1, 2, 2);
    graph.addDirectedEdge(1, 2, 1, 1);
    graph.addDirectedEdge(2, 0, 1, 1);
    RoadBlockStack roads;
    assert(roads.closeRoad(graph, 0, 1));
    Graph otherGraph(4);
    assert(!roads.undoRoad(otherGraph));
    assert(roads.closeRoad(graph, 1, 2));
    assert(!roads.closeRoad(graph, 0, 1));
    assert(roads.undoRoad(graph));
    assert(graph.getRoadDistance(0, 1) < 0);
    assert(roads.undoRoad(graph));
    assert(graph.getRoadDistance(0, 1) == 1);
    assert(!roads.undoRoad(graph));

    AddVehicle(7, "Driver", "Bike", 0);
    Vehicle* vehicle = SearchVehicle(7);
    for(int i = 1; i <= 100; i++){
        Order order = makeOrder(i, 40, 30);
        assert(insertHashTable(order));
        enqueue(order);
    }
    processQueueToHeap();
    Order valid = makeOrder(1001, 20, 30);
    assert(insertHashTable(valid));
    assert(!insertHashTable(valid));
    enqueue(valid);
    deleteHashTable(1001);
    assert(findOrderByID(1001) != NULL);
    dispatchOrders(graph, nodes, 4);
    assert(findOrderByID(1001)->status == ASSIGNED);
    for(int i = 1; i <= 100; i++)
        assert(findOrderByID(i)->status == WAITING);
    deleteHashTable(1);
    deleteHashTable(1001);
    assert(findOrderByID(1) && findOrderByID(1001));

    Order stale = makeOrder(1001, 40, 40);
    stale.status = COMPLETED;
    stale.assignedVehicleID = 99;
    CompleteDelivery(stale, graph, nodes, 4);
    assert(!searchHistory(1001) && !vehicle->isAvailable);
    Vehicle* wrongVehicle = NULL;
    moveVehicleToPickup(wrongVehicle, stale, graph, nodes, 4);
    assert(findOrderByID(1001)->status == ASSIGNED);
    moveVehicleToPickup(vehicle, stale, graph, nodes, 4);
    assert(findOrderByID(1001)->status == PICKED_UP);
    deleteHashTable(1001);
    assert(findOrderByID(1001)->status == PICKED_UP);
    setVehicleRoute(vehicle, graph, 2);
    assert(moveVehicleOneStep(vehicle, graph));
    CompleteDelivery(stale, graph, nodes, 4);
    assert(!findOrderByID(1001) && vehicle->isAvailable);
    assert(searchHistory(1001) && fabs(searchHistory(1001)->distanceTravelled - 2) < 0.000001);
    assert(!insertHashTable(valid));
    CompleteDelivery(stale, graph, nodes, 4);
    assert(countDeliveries() == 1);

    Order direct = makeOrder(1002, 20, 30);
    assert(insertHashTable(direct));
    enqueue(direct);
    Order wrong = makeOrder(1002, 40, 40);
    wrong.status = COMPLETED;
    assert(AssignVehicle(wrong, graph, nodes, 4));
    assert(findOrderByID(1002)->status == ASSIGNED);
    moveVehicleToPickup(vehicle, wrong, graph, nodes, 4);
    moveVehicleToDropoff(vehicle, wrong, graph, nodes, 4);
    assert(searchHistory(1002));

    // Completed orders release their hash slots while history keeps their IDs.
    for(int id = 2000; id < 2230; id++){
        Order order = makeOrder(id, 20, 30);
        assert(insertHashTable(order));
        assert(AssignVehicle(order, graph, nodes, 4));
        moveVehicleToPickup(vehicle, order, graph, nodes, 4);
        moveVehicleToDropoff(vehicle, order, graph, nodes, 4);
        assert(!findOrderByID(id) && searchHistory(id));
    }
    assert(!insertHashTable(makeOrder(2000, 20, 30)));
    clearVehicles();
    cout << "Lifecycle assertions passed" << endl;
}
