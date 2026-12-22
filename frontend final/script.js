/**
 * CityRush — Application Entry Point
 * ------------------------------------------------------------
 * Orchestrates modular components without embedding DSA logic:
 *  - CityRushAPI          (api.js)
 *  - CityRushDemoPreview  (demo-preview.js, strictly isolated & OFF by default)
 *  - CityMapRenderer      (map.js)
 *  - SimulationController (simulation.js)
 *  - OrdersPanel          (orders.js)
 *  - FleetPanel           (vehicles.js)
 *  - DashboardUI          (dashboard.js)
 */

(function () {
  'use strict';

  const state = {
    dataset: null,
    demoMode: false,
    pollTimer: null
  };

  let map = null;
  let sim = null;
  let ordersPanel = null;
  let fleetPanel = null;
  let ui = null;

  function clearLiveData() {
    ordersPanel.setOrders([]);
    fleetPanel.setVehicles([]);
    map.setRoutes([]);
    map.setVehicles([]);
    map.highlightMarkers([]);
    sim.setEvents([]);
    sim.setReadoutCounts({ active: 0, completed: 0 });
    ui.updateStats({ orders: [], vehicles: [], history: [], totalDistanceKm: null });
  }

  function applyDemoMode(enabled) {
    if (CityRushAPI.isConnected()) {
      ui.toast('Disconnect from live backend before enabling UI Preview.', 'info');
      return;
    }
    state.demoMode = Boolean(enabled);
    sim.setDemoMode(state.demoMode);

    if (state.demoMode && state.dataset) {
      const preview = CityRushDemoPreview.buildPreviewData(state.dataset);
      ui.setDataMode('demo');
      ordersPanel.setOrders(preview.orders);
      fleetPanel.setVehicles(preview.vehicles);
      sim.setEvents(preview.events);
      // Never inject fake routes or fake vehicle positions onto the map
      map.setRoutes([]);
      map.setVehicles([]);
      const counts = ui.updateStats({
        orders: preview.orders,
        vehicles: preview.vehicles,
        history: preview.history,
        totalDistanceKm: preview.totalDistanceKm
      });
      sim.setReadoutCounts({ active: counts.active, completed: counts.completed });
      ui.toast('UI Preview enabled — labeled DEMO PREVIEW (no C++ Dijkstra routes).', 'info');
    } else {
      ui.setDataMode('preview');
      clearLiveData();
      sim.addEvent({
        type: 'info',
        description: `Loaded real Islamabad F-6 / F-7 CSV dataset (${state.dataset.stats.nodeCount.toLocaleString()} nodes, ${state.dataset.stats.roadCount.toLocaleString()} directed roads).`,
        refId: 'CSV'
      });
    }
  }

  async function refreshFromBackend() {
    if (!CityRushAPI.isConnected()) return;
    try {
      const [orders, vehicles, positions, routes, history, events] = await Promise.all([
        CityRushAPI.getOrders(),
        CityRushAPI.getVehicles(),
        CityRushAPI.getVehiclePositions(),
        CityRushAPI.getRoutes(),
        CityRushAPI.getDeliveryHistory(),
        CityRushAPI.getSimulationEvents()
      ]);

      const mergedVehicles = (vehicles || []).map((v) => {
        const pos = (positions || []).find((p) => p.vehicle_id === v.id || p.id === v.id);
        if (!pos) return v;
        return {
          ...v,
          currentNodeId: pos.node_id ?? v.currentNodeId,
          lat: Number.isFinite(pos.lat) ? pos.lat : v.lat,
          lon: Number.isFinite(pos.lon) ? pos.lon : v.lon,
          status: pos.status || v.status,
          assignedOrderId: pos.active_order_id ?? v.assignedOrderId
        };
      });

      const totalDistanceKm = (history || []).reduce((sum, h) => {
        const d = Number(h.distanceKm ?? h.distance_km);
        return Number.isFinite(d) ? sum + d : sum;
      }, 0);

      ordersPanel.setOrders(orders || []);
      fleetPanel.setVehicles(mergedVehicles);
      map.setVehicles(mergedVehicles);
      map.setRoutes(routes || []);
      if (Array.isArray(events) && events.length > 0) sim.setEvents(events);

      const counts = ui.updateStats({
        orders: orders || [],
        vehicles: mergedVehicles,
        history: history || [],
        totalDistanceKm
      });
      sim.setReadoutCounts({ active: counts.active, completed: counts.completed });
    } catch (err) {
      stopPolling();
      ui.setDataMode('preview', err.message);
      ui.toast(`Lost connection to backend: ${err.message}`, 'warning');
    }
  }

  function startPolling() {
    stopPolling();
    state.pollTimer = setInterval(refreshFromBackend, 1500);
    CityRushAPI.subscribeEvents(
      (evt) => sim.addEvent(evt),
      () => {
        // Fallback silently to REST polling if SSE stream is not implemented yet
      }
    );
  }

  function stopPolling() {
    if (state.pollTimer) {
      clearInterval(state.pollTimer);
      state.pollTimer = null;
    }
    CityRushAPI.unsubscribeEvents();
  }

  async function tryConnectBackend(url, silent = false) {
    if (url) CityRushAPI.setBaseUrl(url);
    const probe = await CityRushAPI.pingBackend();
    if (probe.connected) {
      state.demoMode = false;
      ui.setDataMode('live', CityRushAPI.getBaseUrl());
      sim.addEvent({
        type: 'success',
        description: `Connected to C++ engine bridge at ${CityRushAPI.getBaseUrl()}.`,
        refId: 'API'
      });
      if (!silent) ui.toast('Connected to Node.js / C++ backend!', 'success');
      await refreshFromBackend();
      startPolling();
    } else {
      stopPolling();
      ui.setDataMode(state.demoMode ? 'demo' : 'preview', silent ? '' : probe.error);
      if (!silent) {
        ui.toast(`Backend unreachable (${CityRushAPI.getBaseUrl()}). Staying in CSV Dataset Preview.`, 'warning');
      }
    }
  }

  function bindMapControls() {
    const zoomIn = document.getElementById('mapZoomInBtn');
    const zoomOut = document.getElementById('mapZoomOutBtn');
    const resetBtn = document.getElementById('mapResetBtn');
    const coreBtn = document.getElementById('mapFitSectorBtn');
    const legendBtn = document.getElementById('legendToggleBtn');
    const legend = document.getElementById('mapLegend');

    if (zoomIn) zoomIn.addEventListener('click', () => map.zoomBy(1.28));
    if (zoomOut) zoomOut.addEventListener('click', () => map.zoomBy(1 / 1.28));
    if (resetBtn) resetBtn.addEventListener('click', () => map.resetView());
    if (coreBtn) coreBtn.addEventListener('click', () => map.focusCoreSector());
    if (legendBtn && legend) {
      legendBtn.addEventListener('click', () => {
        const collapsed = legend.classList.toggle('collapsed');
        legendBtn.textContent = collapsed ? '+' : '−';
      });
    }

    // Layer chips synchronized with settings checkboxes
    const syncLayer = (name, enabled) => {
      map.setLayer(name, enabled);
      document.querySelectorAll(`.chip-toggle[data-layer="${name}"]`).forEach((btn) => {
        btn.classList.toggle('active', enabled);
      });
      const settingIdMap = {
        places: 'settingShowPlaces',
        customers: 'settingShowCustomers',
        nodes: 'settingShowNodes',
        arrows: 'settingShowArrows',
        routes: 'settingShowRoutes'
      };
      const chk = settingIdMap[name] ? document.getElementById(settingIdMap[name]) : null;
      if (chk) chk.checked = enabled;
    };

    document.querySelectorAll('.chip-toggle[data-layer]').forEach((btn) => {
      btn.addEventListener('click', () => {
        const name = btn.getAttribute('data-layer');
        syncLayer(name, !map.layers[name]);
      });
    });

    const settingPairs = [
      ['settingShowPlaces', 'places'],
      ['settingShowCustomers', 'customers'],
      ['settingShowNodes', 'nodes'],
      ['settingShowArrows', 'arrows'],
      ['settingShowRoutes', 'routes']
    ];
    settingPairs.forEach(([id, layer]) => {
      const el = document.getElementById(id);
      if (el) el.addEventListener('change', (e) => syncLayer(layer, e.target.checked));
    });

    const labelsChk = document.getElementById('settingShowLabels');
    if (labelsChk) {
      labelsChk.addEventListener('change', (e) => map.setLayer('labels', e.target.checked));
    }
  }

  function bindMapSearch() {
    const input = document.getElementById('mapQuickSearch');
    const results = document.getElementById('mapSearchResults');
    if (!input || !results) return;

    const escapeHtml = (s) => String(s ?? '').replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');

    input.addEventListener('input', () => {
      if (!state.dataset) return;
      const q = input.value.trim().toLowerCase();
      if (q.length < 1) {
        results.classList.add('hidden');
        results.innerHTML = '';
        return;
      }

      const matches = [];
      for (const c of state.dataset.customers) {
        if (c.name.toLowerCase().includes(q) || c.id.includes(q)) {
          matches.push({ type: 'customer', id: c.id, title: c.name, meta: `Customer #${c.id}` });
        }
      }
      for (const p of state.dataset.places) {
        if (p.name.toLowerCase().includes(q) || p.type.includes(q) || p.id === q) {
          matches.push({ type: 'place', id: p.id, title: p.name, meta: p.type });
        }
        if (matches.length >= 16) break;
      }

      if (matches.length === 0) {
        results.innerHTML = '<div style="padding:8px 10px;color:#64748b;font-size:12px;">No matching places or customers</div>';
      } else {
        results.innerHTML = matches.map((m) => `
          <button type="button" class="search-result-item" data-type="${m.type}" data-id="${escapeHtml(m.id)}">
            <span>${escapeHtml(m.title)}</span>
            <span class="search-result-meta">${escapeHtml(m.meta)}</span>
          </button>`).join('');
        results.querySelectorAll('.search-result-item').forEach((btn) => {
          btn.addEventListener('click', () => {
            map.focusEntity(btn.getAttribute('data-type'), btn.getAttribute('data-id'));
            results.classList.add('hidden');
            input.value = '';
          });
        });
      }
      results.classList.remove('hidden');
    });

    document.addEventListener('click', (e) => {
      if (!results.contains(e.target) && e.target !== input) {
        results.classList.add('hidden');
      }
    });
  }

  async function init() {
    ui = new DashboardUI({
      onViewChange(view) {
        if (view === 'simulation' && map) {
          setTimeout(() => map.resize(), 40);
        }
      },
      onSettingsAction(action, payload) {
        if (action === 'connectBackend') tryConnectBackend(payload, false);
        else if (action === 'setDemo') applyDemoMode(payload);
        else if (action === 'toggleDemo') applyDemoMode(!state.demoMode);
        else if (action === 'clearMapSelection') map.clearSelection();
      }
    });

    sim = new SimulationController({
      api: CityRushAPI,
      onToast: (msg, type) => ui.toast(msg, type)
    });

    ordersPanel = new OrdersPanel({
      onSelectOrder(order) {
        if (!order) {
          map.highlightedOrderId = null;
          map.highlightMarkers([]);
          return;
        }
        map.highlightedOrderId = order.id;
        const markers = [];
        const pickupId = order.pickupId ?? order.pickup_id;
        const customerId = order.customerId ?? order.customer_id;
        if (pickupId != null) markers.push({ type: 'place', id: pickupId });
        if (customerId != null) markers.push({ type: 'customer', id: customerId });
        map.highlightMarkers(markers, ui.currentView === 'simulation');
        if (ui.currentView !== 'simulation') {
          ui.switchView('simulation');
          setTimeout(() => map.highlightMarkers(markers, true), 60);
        }
      }
    });

    fleetPanel = new FleetPanel({
      onSelectVehicle(vehicle) {
        map.highlightVehicle(vehicle ? vehicle.id : null);
        if (vehicle && !vehicle.currentNodeId && !Number.isFinite(vehicle.lat)) {
          ui.toast(`${vehicle.id} has no live C++ GPS/node position yet.`, 'info');
        }
      }
    });

    const canvas = document.getElementById('cityMapCanvas');
    const coordsReadout = document.getElementById('mapCursorCoords');
    const zoomReadout = document.getElementById('mapZoomReadout');

    map = new CityMapRenderer(canvas, {
      onCursorMove(lat, lon) {
        if (coordsReadout) {
          coordsReadout.textContent = `${lat.toFixed(4)}°N, ${lon.toFixed(4)}°E`;
        }
      },
      onZoomChange(pct) {
        if (zoomReadout) zoomReadout.textContent = `${pct}%`;
      },
      onSelect(item) {
        ui.showInspector(item);
      }
    });

    bindMapControls();
    bindMapSearch();

    // Load real Islamabad F-6 / F-7 CSV datasets
    const overlay = document.getElementById('mapLoadingOverlay');
    try {
      const dataset = await CityRushAPI.loadRoadNetwork();
      state.dataset = dataset;
      map.setDataset(dataset);
      ui.setDataset(dataset);
      ui.setDataMode('preview');

      sim.addEvent({
        type: 'success',
        description: `Loaded real Islamabad F-6 / F-7 network: ${dataset.stats.nodeCount.toLocaleString()} nodes, ${dataset.stats.roadCount.toLocaleString()} directed roads, ${dataset.stats.placeCount} places, ${dataset.stats.customerCount} customers.`,
        refId: 'REAL CSV'
      });
      sim.addEvent({
        type: 'info',
        description: 'Backend offline — awaiting Node.js/Express bridge to C++ Dijkstra engine.',
        refId: 'STATUS'
      });
    } catch (err) {
      if (overlay) {
        overlay.innerHTML = `
          <strong style="color:#f87171;">Failed to load local CSV datasets</strong>
          <p style="max-width:420px;text-align:center;color:#94a3b8;">
            ${err.message}<br/>
            Serve this folder via a local HTTP server (e.g., <code>py -m http.server 8080</code>) rather than opening <code>index.html</code> with <code>file://</code>.
          </p>`;
      }
      ui.toast('Could not load CSV files. Run via local HTTP server.', 'error');
      return;
    } finally {
      if (overlay && state.dataset) {
        overlay.classList.add('hidden');
      }
    }

    // Quietly probe placeholder backend once on startup without spamming errors
    tryConnectBackend(CityRushAPI.getBaseUrl(), true);
  }

  document.addEventListener('DOMContentLoaded', init);
})();
