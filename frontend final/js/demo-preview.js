/**
 * CityRush — Strictly Isolated Temporary UI Preview Data
 * ------------------------------------------------------------
 * ACADEMIC DATA INTEGRITY NOTICE:
 * This module is OFF by default and only used when the user explicitly
 * toggles "Temporary UI Preview Data" in Settings (or via the banner).
 *
 * It generates sample UI rows for Orders, Fleet, Delivery History, and
 * Event Log referencing REAL place names and REAL customer names loaded
 * from places.csv and customers.csv.
 *
 * It DOES NOT:
 *  - Run Dijkstra or any routing/shortest-path algorithm in JavaScript.
 *  - Invent fake road node sequences or fake vehicle routes.
 *  - Pretend to be output from the C++ engine.
 */

(function (global) {
  'use strict';

  function pick(arr, idx) {
    if (!arr || arr.length === 0) return null;
    return arr[idx % arr.length];
  }

  function buildPreviewData(dataset) {
    const places = (dataset && dataset.places) || [];
    const customers = (dataset && dataset.customers) || [];

    const p = (i) => pick(places, i) || { id: String(i + 1), name: `Pickup #${i + 1}`, nodeId: '—', lat: null, lon: null };
    const c = (i) => pick(customers, i) || { id: String(1001 + i), name: `Customer #${i + 1}`, homeNodeId: '—', lat: null, lon: null };

    const vehicles = [
      {
        id: 'VEH-01',
        driverName: 'Tariq Mahmood',
        type: 'Motorbike',
        currentLocation: 'F-6 Markaz (UI Preview)',
        currentNodeId: null,
        assignedOrderId: 'ORD-1042',
        status: 'Busy',
        isPreview: true
      },
      {
        id: 'VEH-02',
        driverName: 'Usman Raza',
        type: 'Motorbike',
        currentLocation: 'F-7 Jinnah Super (UI Preview)',
        currentNodeId: null,
        assignedOrderId: 'ORD-1043',
        status: 'Completing',
        isPreview: true
      },
      {
        id: 'VEH-03',
        driverName: 'Bilal Ahmed',
        type: 'Car',
        currentLocation: 'F-6/2 Stand (UI Preview)',
        currentNodeId: null,
        assignedOrderId: null,
        status: 'Available',
        isPreview: true
      },
      {
        id: 'VEH-04',
        driverName: 'Hamza Khan',
        type: 'Scooter',
        currentLocation: 'F-7/3 Stand (UI Preview)',
        currentNodeId: null,
        assignedOrderId: 'ORD-1044',
        status: 'Busy',
        isPreview: true
      },
      {
        id: 'VEH-05',
        driverName: 'Saeed Iqbal',
        type: 'Car',
        currentLocation: 'F-6/1 Depot (UI Preview)',
        currentNodeId: null,
        assignedOrderId: null,
        status: 'Available',
        isPreview: true
      }
    ];

    const orders = [
      {
        id: 'ORD-1041',
        customerId: c(0).id,
        customerName: c(0).name,
        pickupId: p(0).id,
        pickupName: p(0).name,
        dropoffName: `${c(0).name} Home (${c(0).homeNodeId})`,
        priority: 'High',
        vehicleId: 'VEH-02',
        status: 'Completed',
        distanceKm: null,
        routeNodes: [], // Never fabricate Dijkstra routes
        isPreview: true
      },
      {
        id: 'ORD-1042',
        customerId: c(1).id,
        customerName: c(1).name,
        pickupId: p(4).id,
        pickupName: p(4).name,
        dropoffName: `${c(1).name} Home (${c(1).homeNodeId})`,
        priority: 'High',
        vehicleId: 'VEH-01',
        status: 'Picked Up',
        distanceKm: null,
        routeNodes: [],
        isPreview: true
      },
      {
        id: 'ORD-1043',
        customerId: c(2).id,
        customerName: c(2).name,
        pickupId: p(9).id,
        pickupName: p(9).name,
        dropoffName: `${c(2).name} Home (${c(2).homeNodeId})`,
        priority: 'Medium',
        vehicleId: 'VEH-02',
        status: 'Assigned',
        distanceKm: null,
        routeNodes: [],
        isPreview: true
      },
      {
        id: 'ORD-1044',
        customerId: c(3).id,
        customerName: c(3).name,
        pickupId: p(15).id,
        pickupName: p(15).name,
        dropoffName: `${c(3).name} Home (${c(3).homeNodeId})`,
        priority: 'High',
        vehicleId: 'VEH-04',
        status: 'Assigned',
        distanceKm: null,
        routeNodes: [],
        isPreview: true
      },
      {
        id: 'ORD-1045',
        customerId: c(4).id,
        customerName: c(4).name,
        pickupId: p(22).id,
        pickupName: p(22).name,
        dropoffName: `${c(4).name} Home (${c(4).homeNodeId})`,
        priority: 'Medium',
        vehicleId: null,
        status: 'Waiting',
        distanceKm: null,
        routeNodes: [],
        isPreview: true
      },
      {
        id: 'ORD-1046',
        customerId: c(5).id,
        customerName: c(5).name,
        pickupId: p(30).id,
        pickupName: p(30).name,
        dropoffName: `${c(5).name} Home (${c(5).homeNodeId})`,
        priority: 'Low',
        vehicleId: null,
        status: 'Waiting',
        distanceKm: null,
        routeNodes: [],
        isPreview: true
      },
      {
        id: 'ORD-1040',
        customerId: c(6).id,
        customerName: c(6).name,
        pickupId: p(12).id,
        pickupName: p(12).name,
        dropoffName: `${c(6).name} Home (${c(6).homeNodeId})`,
        priority: 'Medium',
        vehicleId: 'VEH-03',
        status: 'Completed',
        distanceKm: null,
        routeNodes: [],
        isPreview: true
      }
    ];

    const history = orders
      .filter((o) => o.status === 'Completed')
      .map((o) => ({
        orderId: o.id,
        vehicleId: o.vehicleId || '—',
        pickupName: o.pickupName,
        dropoffName: o.dropoffName,
        distanceKm: null, // Unknown without C++ Dijkstra
        status: 'Completed',
        dataSource: 'DEMO PREVIEW'
      }));

    const now = new Date();
    const ts = (offsetSec) => {
      const d = new Date(now.getTime() - offsetSec * 1000);
      return d.toTimeString().slice(0, 8);
    };

    const events = [
      {
        time: ts(10),
        type: 'warning',
        description: 'Temporary UI Preview enabled. No C++ Dijkstra routes are simulated.',
        refId: 'PREVIEW'
      },
      {
        time: ts(42),
        type: 'info',
        description: `Order added to UI preview queue for ${c(4).name}.`,
        refId: 'ORD-1045'
      },
      {
        time: ts(78),
        type: 'route',
        description: 'Placeholder: waiting for C++ engine to return Dijkstra node sequence.',
        refId: 'ORD-1042'
      },
      {
        time: ts(120),
        type: 'info',
        description: `Preview vehicle VEH-01 shown assigned to ${p(4).name} pickup.`,
        refId: 'VEH-01'
      },
      {
        time: ts(185),
        type: 'success',
        description: `Sample completed order row shown for ${c(0).name}.`,
        refId: 'ORD-1041'
      }
    ];

    return {
      isPreview: true,
      orders,
      vehicles,
      history,
      events,
      totalDistanceKm: null // Honest: no distance computed without C++ engine
    };
  }

  global.CityRushDemoPreview = {
    buildPreviewData
  };
})(window);
