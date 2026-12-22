/* Presentation adapters for backend records. No dispatch or routing is performed here. */
(function (global) {
  'use strict';
  const escape = (v) => String(v ?? '').replace(/&/g, '&amp;').replace(/</g, '&lt;')
    .replace(/>/g, '&gt;').replace(/"/g, '&quot;');
  const id = (v) => v == null || v === '' || String(v) === '-1' ? null : String(v);
  const number = (v) => v == null || v === '' || !Number.isFinite(Number(v)) ? null : Number(v);
  const stages = ['Waiting', 'Assigned', 'Picked Up', 'Completed'];
  function status(value) {
    if (typeof value === 'number') return stages[value] || String(value);
    const key = String(value ?? '').replace(/[_\s-]/g, '').toLowerCase();
    return stages.find((s) => s.replace(/\s/g, '').toLowerCase() === key) || String(value || 'Unknown');
  }
  function order(o) {
    return { ...o, id: id(o.id ?? o.orderId ?? o.orderID ?? o.order_id),
      status: status(o.status), vehicleId: id(o.vehicleId ?? o.assignedVehicleId ?? o.assignedVehicleID ?? o.vehicle_id ?? o.assigned_vehicle_id),
      pickupId: id(o.pickupId ?? o.pickupPlaceID ?? o.pickup_id ?? o.pickup_place_id),
      customerId: id(o.customerId ?? o.customerID ?? o.customer_id),
      pickupName: o.pickupName ?? o.pickup_name, dropoffName: o.dropoffName ?? o.dropoff_name ?? o.destination,
      distanceKm: number(o.distanceKm ?? o.distance_km),
      travelledKm: number(o.travelledKm ?? o.traveledKm ?? o.distanceTravelledKm ?? o.distanceTraveledKm ?? o.distance_travelled_km ?? o.distance_traveled_km),
      remainingKm: number(o.remainingKm ?? o.remaining_distance_km) };
  }
  function vehicle(v) {
    return { ...v, id: id(v.id ?? v.vehicleId ?? v.vehicleID ?? v.vehicle_id),
      type: v.type ?? v.vehicleType ?? v.vehicle_type,
      driverName: v.driverName ?? v.driver_name,
      status: v.status ?? (typeof v.isAvailable === 'boolean' ? (v.isAvailable ? 'Available' : 'Busy') : undefined),
      currentNodeId: id(v.currentNodeId ?? v.current_node_id ?? v.node_id),
      assignedOrderId: id(v.assignedOrderId ?? v.assignedOrderID ?? v.active_order_id),
      lat: number(v.lat ?? v.latitude), lon: number(v.lon ?? v.longitude) };
  }
  function history(h) {
    return { ...h, orderId: id(h.orderId ?? h.orderID ?? h.order_id),
      vehicleId: id(h.vehicleId ?? h.vehicleID ?? h.vehicle_id),
      pickupName: h.pickupName ?? h.pickup_name, dropoffName: h.dropoffName ?? h.dropoff_name,
      distanceKm: number(h.distanceKm ?? h.distance_km), status: status(h.status ?? 'Completed') };
  }
  function active(o) { return o.status === 'Assigned' || o.status === 'Picked Up'; }
  function details(o, vehicles, dataset, routes = []) {
    const v = vehicles.find((x) => x.id === o.vehicleId);
    const place = dataset?.places.find((p) => p.id === o.pickupId);
    const customer = dataset?.customers.find((c) => c.id === o.customerId);
    const route = routes.find((r) => String(r.orderId ?? r.order_id) === o.id &&
      String(r.vehicleId ?? r.vehicle_id) === o.vehicleId && String(r.status || '').toLowerCase() === 'active');
    const nodes = route && (route.nodeIds || route.node_ids);
    let routeNode = null;
    if (Array.isArray(nodes) && nodes.length > 1 && v?.currentNodeId != null) {
      const matches = nodes.map(String).reduce((a, n, i) => n === v.currentNodeId ? [...a, i] : a, []);
      if (matches.length === 1) routeNode = { index: matches[0], last: nodes.length - 1 };
    }
    return { ...o, vehicle: v, pickupName: o.pickupName || place?.name || 'Not reported',
      dropoffName: o.dropoffName || customer?.name || 'Not reported', routeNode };
  }
  class LiveDeliveriesPanel {
    constructor(onSelect) {
      this.list = document.getElementById('liveDeliveriesList');
      this.count = document.getElementById('liveDeliveryCount');
      this.selectedId = null;
      this.records = [];
      this.lastHtml = null;
      this.onSelect = onSelect;
      this.list.addEventListener('click', (e) => {
        const card = e.target.closest('[data-live-id]');
        if (!card) return;
        this.selectedId = card.dataset.liveId;
        this.render();
        this.onSelect(this.records.find((o) => o.id === this.selectedId));
      });
      this.render();
    }
    update(orders, vehicles, dataset, connected, routes = []) {
      const previous = this.selectedId;
      this.connected = connected;
      this.records = connected ? orders.filter((o) => o.id && active(o)).map((o) => details(o, vehicles, dataset, routes)) : [];
      if (!this.records.some((o) => o.id === previous)) this.selectedId = null;
      this.render();
    }
    render() {
      this.count.textContent = String(this.records.length);
      let html;
      if (!this.records.length) {
        html = '<div class="empty-state"><strong>' + (this.connected ? 'No active deliveries' : 'Live tracking unavailable') +
          '</strong><p>' + (this.connected ? 'Assigned and picked-up orders will appear here.' : 'Connect the C++ backend to monitor real deliveries.') + '</p></div>';
      } else {
        html = this.records.map((o) => {
          const kind = CityMapIcons.vehicleKind(o.vehicle?.type);
          const stage = stages.indexOf(o.status);
          const distance = (label, value) => value == null ? '' : '<span>' + label + ' <b>' + value.toFixed(2) + ' km</b></span>';
          return '<button type="button" class="live-card' + (o.id === this.selectedId ? ' selected' : '') +
            '" data-live-id="' + escape(o.id) + '" aria-pressed="' + (o.id === this.selectedId) + '">' +
            '<span class="live-card-top"><span class="live-vehicle-icon">' + CityMapIcons.svg(kind) +
            '</span><span class="live-id">' + escape(o.id) + '</span><span class="status-badge ' +
            (stage === 2 ? 'picked-up' : 'assigned') + '">' + escape(o.status) + '</span></span>' +
            '<span class="live-meta">' + escape(o.vehicleId || 'Unreported vehicle') + ' · ' + escape(o.vehicle?.type || 'Unknown type') + '</span>' +
            '<span class="live-stops"><span><i>From</i> ' + escape(o.pickupName) + '</span><span><i>To</i> ' + escape(o.dropoffName) + '</span></span>' +
            '<span class="live-distances">' + distance('Travelled', o.travelledKm) + distance('Remaining', o.remainingKm) + '</span>' +
            (o.routeNode
              ? '<span class="route-progress"><span style="width:' + (100 * o.routeNode.index / o.routeNode.last) + '%"></span></span>' +
                '<span class="live-stage">Stage · ' + escape(o.status) + ' · Route node ' + (o.routeNode.index + 1) + ' of ' + (o.routeNode.last + 1) + '</span>'
              : '<span class="stage-track" aria-label="Stage: ' + escape(o.status) + '">' +
                stages.map((s, i) => '<span class="' + (i <= stage ? 'reached' : '') + '" title="' + s + '"></span>').join('') +
                '</span><span class="live-stage">Stage · ' + escape(o.status) + '</span>') + '</button>';
        }).join('');
      }
      if (this.lastHtml !== html) {
        const focused = document.activeElement?.closest('[data-live-id]');
        const focusedId = focused && this.list.contains(focused) ? focused.dataset.liveId : null;
        this.list.innerHTML = html;
        this.lastHtml = html;
        if (focusedId != null) {
          Array.from(this.list.querySelectorAll('[data-live-id]'))
            .find((el) => el.dataset.liveId === focusedId)?.focus({ preventScroll: true });
        }
      }
    }
  }
  global.DeliveryData = { order, vehicle, history, active, details };
  global.LiveDeliveriesPanel = LiveDeliveriesPanel;
})(window);
