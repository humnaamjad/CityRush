/**
 * CityRush — Backend API Service & Local CSV Dataset Loader
 * ------------------------------------------------------------
 * Keeps all network communication and CSV parsing strictly separate
 * from UI rendering and map logic.
 *
 * IMPORTANT:
 * The REST endpoints below are DOCUMENTED PLACEHOLDERS for the future
 * Node.js / Express backend that wraps the C++ DSA simulation engine.
 * They do NOT claim to already exist. When the backend is unreachable,
 * the frontend loads the real supplied Islamabad F-6 / F-7 CSV files
 * from ./data/ and operates honestly in "Dataset Preview (Offline)" mode.
 *
 * Expected Backend Contract (Placeholder):
 *   GET  /api/health                  -> { ok: true, engine: "cpp", version: "..." }
 *   GET  /api/network                 -> { nodes, roads, places, customers }
 *   GET  /api/orders                  -> Order[]
 *   GET  /api/vehicles                -> Vehicle[]
 *   GET  /api/vehicles/positions      -> [{ vehicle_id, node_id, lat, lon, status, active_order_id }]
 *   GET  /api/routes                  -> [{ route_id, order_id, vehicle_id, status, node_ids: number[], distance_km }]
 *   GET  /api/history                 -> DeliveryHistoryRecord[]
 *   GET  /api/events?since=<iso>      -> SimulationEvent[]
 *   GET  /api/events/stream           -> Server-Sent Events (SSE) stream of SimulationEvent JSON
 *   POST /api/simulation/start        -> { status: "Running", elapsed_ms }
 *   POST /api/simulation/pause        -> { status: "Paused", elapsed_ms }
 *   POST /api/simulation/resume       -> { status: "Running", elapsed_ms }
 *   POST /api/simulation/reset        -> { status: "Idle", elapsed_ms: 0 }
 */

(function (global) {
  'use strict';

  const DEFAULT_BASE_URL = 'http://localhost:3000/api';
  const DATA_DIR = 'data';

  let baseUrl = DEFAULT_BASE_URL;
  let backendConnected = false;
  let eventSource = null;

  /**
   * RFC-4180 compliant CSV parser that safely handles UTF-8 (including Urdu/Chinese
   * place names), BOM headers, quoted fields, escaped quotes, and CRLF/LF newlines.
   */
  function parseCSV(text) {
    const clean = text.charCodeAt(0) === 0xFEFF ? text.slice(1) : text;
    const rows = [];
    let row = [];
    let field = '';
    let inQuotes = false;

    for (let i = 0; i < clean.length; i++) {
      const ch = clean[i];
      const next = clean[i + 1];

      if (inQuotes) {
        if (ch === '"' && next === '"') {
          field += '"';
          i++;
        } else if (ch === '"') {
          inQuotes = false;
        } else {
          field += ch;
        }
      } else {
        if (ch === '"') {
          inQuotes = true;
        } else if (ch === ',') {
          row.push(field);
          field = '';
        } else if (ch === '\r' && next === '\n') {
          row.push(field);
          rows.push(row);
          row = [];
          field = '';
          i++;
        } else if (ch === '\n' || ch === '\r') {
          row.push(field);
          rows.push(row);
          row = [];
          field = '';
        } else {
          field += ch;
        }
      }
    }

    if (field.length > 0 || row.length > 0) {
      row.push(field);
      rows.push(row);
    }

    if (rows.length === 0) return [];
    const headers = rows[0].map((h) => h.trim());
    const result = [];

    for (let r = 1; r < rows.length; r++) {
      const vals = rows[r];
      if (vals.length === 1 && vals[0].trim() === '') continue;
      const obj = {};
      for (let c = 0; c < headers.length; c++) {
        obj[headers[c]] = vals[c] !== undefined ? vals[c].trim() : '';
      }
      result.push(obj);
    }
    return result;
  }

  async function fetchCSV(filename) {
    const res = await fetch(`${DATA_DIR}/${filename}`, { cache: 'no-store' });
    if (!res.ok) {
      throw new Error(`Failed to load ${DATA_DIR}/${filename} (HTTP ${res.status})`);
    }
    const text = await res.text();
    return parseCSV(text);
  }

  async function requestJSON(path, options = {}, timeoutMs = 8000) {
    const controller = new AbortController();
    const timer = setTimeout(() => controller.abort(), timeoutMs);
    try {
      const res = await fetch(`${baseUrl}${path}`, {
        headers: { 'Content-Type': 'application/json', ...(options.headers || {}) },
        signal: controller.signal,
        ...options
      });
      if (!res.ok) {
        let message = `Backend HTTP ${res.status} on ${path}`;
        try {
          const errData = await res.json();
          if (errData && errData.error) message = errData.error;
        } catch (_) {
          // keep default message
        }
        throw new Error(message);
      }
      return await res.json();
    } finally {
      clearTimeout(timer);
    }
  }

  function normalizeDataset(rawNodes, rawRoads, rawPlaces, rawCustomers, source) {
    const nodes = [];
    const nodeMap = new Map();
    const adjacencyCount = new Map();

    let minLat = Infinity, maxLat = -Infinity;
    let minLon = Infinity, maxLon = -Infinity;

    for (const r of rawNodes) {
      const id = String(r.node_id);
      const lat = Number(r.latitude);
      const lon = Number(r.longitude);
      if (!Number.isFinite(lat) || !Number.isFinite(lon)) continue;
      const node = { id, lat, lon, outDegree: 0, inDegree: 0 };
      nodes.push(node);
      nodeMap.set(id, node);
      if (lat < minLat) minLat = lat;
      if (lat > maxLat) maxLat = lat;
      if (lon < minLon) minLon = lon;
      if (lon > maxLon) maxLon = lon;
    }

    const roads = [];
    const roadTypeCounts = {};
    let totalRoadKm = 0;
    let selfLoops = 0;

    for (const r of rawRoads) {
      const from = String(r.from_node);
      const to = String(r.to_node);
      const distanceKm = Number(r.distance_km) || 0;
      const travelTimeMin = Number(r.travel_time_min) || 0;
      const roadType = (r.road_type || 'unclassified').toLowerCase();
      const fromNode = nodeMap.get(from);
      const toNode = nodeMap.get(to);
      if (!fromNode || !toNode) continue;

      fromNode.outDegree++;
      toNode.inDegree++;
      adjacencyCount.set(from, (adjacencyCount.get(from) || 0) + 1);
      roadTypeCounts[roadType] = (roadTypeCounts[roadType] || 0) + 1;
      totalRoadKm += distanceKm;
      if (from === to) selfLoops++;

      roads.push({
        id: String(r.road_id),
        from,
        to,
        distanceKm,
        travelTimeMin,
        roadType,
        isSelfLoop: from === to
      });
    }

    const places = [];
    const placeTypeCounts = {};
    for (const r of rawPlaces) {
      const lat = Number(r.latitude);
      const lon = Number(r.longitude);
      if (!Number.isFinite(lat) || !Number.isFinite(lon)) continue;
      const type = (r.place_type || 'other').toLowerCase();
      placeTypeCounts[type] = (placeTypeCounts[type] || 0) + 1;
      places.push({
        id: String(r.place_id),
        name: r.place_name || `Place ${r.place_id}`,
        lat,
        lon,
        nodeId: String(r.node_id),
        type,
        nearestDistanceKm: Number(r.nearest_distance_km) || 0
      });
    }

    const customers = [];
    for (const r of rawCustomers) {
      const lat = Number(r.home_latitude);
      const lon = Number(r.home_longitude);
      if (!Number.isFinite(lat) || !Number.isFinite(lon)) continue;
      customers.push({
        id: String(r.customer_id),
        name: r.customer_name || `Customer ${r.customer_id}`,
        homeNodeId: String(r.home_node_id),
        lat,
        lon,
        sourceBuildingId: String(r.source_building_id || ''),
        nearestDistanceKm: Number(r.nearest_distance_km) || 0
      });
    }

    return {
      source, // 'csv' | 'backend'
      nodes,
      nodeMap,
      roads,
      places,
      customers,
      bounds: { minLat, maxLat, minLon, maxLon },
      stats: {
        nodeCount: nodes.length,
        roadCount: roads.length,
        placeCount: places.length,
        customerCount: customers.length,
        totalRoadKm,
        selfLoops,
        roadTypeCounts,
        placeTypeCounts
      }
    };
  }

  const CityRushAPI = {
    DEFAULT_BASE_URL,

    setBaseUrl(url) {
      baseUrl = (url || DEFAULT_BASE_URL).replace(/\/+$/, '');
      return baseUrl;
    },

    getBaseUrl() {
      return baseUrl;
    },

    isConnected() {
      return backendConnected;
    },

    /** Probe the placeholder Node.js/Express backend health endpoint. */
    async pingBackend() {
      try {
        const data = await requestJSON('/health', {}, 5000);
        backendConnected = Boolean(data && (data.ok !== false));
        return { connected: backendConnected, info: data };
      } catch (err) {
        backendConnected = false;
        return { connected: false, error: err.message || 'Backend unreachable' };
      }
    },

    /**
     * Load the Islamabad F-6 / F-7 road network.
     * Prefers backend `/api/network` only when connected; otherwise loads the
     * real local CSV datasets from `frontend/data/`.
     */
    async loadRoadNetwork({ preferBackend = false } = {}) {
      if (preferBackend && backendConnected) {
        try {
          const payload = await requestJSON('/network', {}, 10000);
          return normalizeDataset(
            payload.nodes || [],
            payload.roads || [],
            payload.places || [],
            payload.customers || [],
            'backend'
          );
        } catch (err) {
          backendConnected = false;
        }
      }

      const [rawNodes, rawRoads, rawPlaces, rawCustomers] = await Promise.all([
        fetchCSV('nodes.csv'),
        fetchCSV('roads.csv'),
        fetchCSV('places.csv'),
        fetchCSV('customers.csv')
      ]);

      return normalizeDataset(rawNodes, rawRoads, rawPlaces, rawCustomers, 'csv');
    },

    /** Placeholder: GET /api/orders */
    async getOrders() {
      if (!backendConnected) return [];
      return requestJSON('/orders');
    },

    /** Placeholder: GET /api/vehicles */
    async getVehicles() {
      if (!backendConnected) return [];
      return requestJSON('/vehicles');
    },

    /** Placeholder: GET /api/vehicles/positions */
    async getVehiclePositions() {
      if (!backendConnected) return [];
      return requestJSON('/vehicles/positions');
    },

    /**
     * Placeholder: GET /api/routes
     * Expects routes containing actual C++ Dijkstra `node_ids: string[]|number[]`.
     */
    async getRoutes() {
      if (!backendConnected) return [];
      return requestJSON('/routes');
    },

    /** Placeholder: GET /api/history */
    async getDeliveryHistory() {
      if (!backendConnected) return [];
      return requestJSON('/history');
    },

    /** Placeholder: GET /api/events */
    async getSimulationEvents(sinceIso = '') {
      if (!backendConnected) return [];
      const query = sinceIso ? `?since=${encodeURIComponent(sinceIso)}` : '';
      return requestJSON(`/events${query}`);
    },

    /** Placeholder: POST /api/simulation/start */
    async startSimulation() {
      if (!backendConnected) {
        return { ok: false, offline: true, message: 'C++ engine backend not connected.' };
      }
      return requestJSON('/simulation/start', { method: 'POST' });
    },

    /** Placeholder: POST /api/simulation/pause */
    async pauseSimulation() {
      if (!backendConnected) {
        return { ok: false, offline: true, message: 'C++ engine backend not connected.' };
      }
      return requestJSON('/simulation/pause', { method: 'POST' });
    },

    /** Placeholder: POST /api/simulation/resume */
    async resumeSimulation() {
      if (!backendConnected) {
        return { ok: false, offline: true, message: 'C++ engine backend not connected.' };
      }
      return requestJSON('/simulation/resume', { method: 'POST' });
    },

    /** Placeholder: POST /api/simulation/reset */
    async resetSimulation() {
      if (!backendConnected) {
        return { ok: false, offline: true, message: 'C++ engine backend not connected.' };
      }
      return requestJSON('/simulation/reset', { method: 'POST' });
    },

    /** GET /api/simulation/status */
    async getSimulationStatus() {
      if (!backendConnected) return { ok: false, offline: true, status: 'Idle', elapsed_ms: 0 };
      return requestJSON('/simulation/status');
    },

    /** POST /api/orders */
    async createOrder(payload) {
      if (!backendConnected) throw new Error('C++ engine backend not connected.');
      return requestJSON('/orders', { method: 'POST', body: JSON.stringify(payload) });
    },

    /** POST /api/orders/process-queue */
    async processOrderQueue() {
      if (!backendConnected) throw new Error('C++ engine backend not connected.');
      return requestJSON('/orders/process-queue', { method: 'POST' });
    },

    /** POST /api/orders/dispatch */
    async dispatchOrders() {
      if (!backendConnected) throw new Error('C++ engine backend not connected.');
      return requestJSON('/orders/dispatch', { method: 'POST' });
    },

    /** POST /api/orders/:id/pickup */
    async moveOrderToPickup(orderId) {
      if (!backendConnected) throw new Error('C++ engine backend not connected.');
      return requestJSON(`/orders/${encodeURIComponent(orderId)}/pickup`, { method: 'POST' });
    },

    /** POST /api/orders/:id/dropoff */
    async moveOrderToDropoff(orderId) {
      if (!backendConnected) throw new Error('C++ engine backend not connected.');
      return requestJSON(`/orders/${encodeURIComponent(orderId)}/dropoff`, { method: 'POST' });
    },

    /** POST /api/vehicles */
    async addVehicle(payload) {
      if (!backendConnected) throw new Error('C++ engine backend not connected.');
      return requestJSON('/vehicles', { method: 'POST', body: JSON.stringify(payload) });
    },

    /** PUT /api/vehicles/:id */
    async updateVehicle(vehicleId, payload) {
      if (!backendConnected) throw new Error('C++ engine backend not connected.');
      return requestJSON(`/vehicles/${encodeURIComponent(vehicleId)}`, { method: 'PUT', body: JSON.stringify(payload) });
    },

    /** DELETE /api/vehicles/:id */
    async removeVehicle(vehicleId) {
      if (!backendConnected) throw new Error('C++ engine backend not connected.');
      return requestJSON(`/vehicles/${encodeURIComponent(vehicleId)}`, { method: 'DELETE' });
    },

    /** POST /api/routes/calculate */
    async calculateRoute(payload) {
      if (!backendConnected) throw new Error('C++ engine backend not connected.');
      return requestJSON('/routes/calculate', { method: 'POST', body: JSON.stringify(payload) }, 6000);
    },

    /** DELETE /api/routes/custom */
    async clearCustomRoute() {
      if (!backendConnected) return { ok: false, offline: true };
      return requestJSON('/routes/custom', { method: 'DELETE' });
    },

    /** GET /api/roads/blocked */
    async getBlockedRoads() {
      if (!backendConnected) return [];
      return requestJSON('/roads/blocked');
    },

    /** POST /api/roads/block */
    async blockRoad(from, to) {
      if (!backendConnected) throw new Error('C++ engine backend not connected.');
      return requestJSON('/roads/block', { method: 'POST', body: JSON.stringify({ from, to }) });
    },

    /** POST /api/roads/undo */
    async undoBlockedRoad() {
      if (!backendConnected) throw new Error('C++ engine backend not connected.');
      return requestJSON('/roads/undo', { method: 'POST' });
    },

    /**
     * Placeholder: Subscribe to Server-Sent Events at GET /api/events/stream
     * Returns an unsubscribe function.
     */
    subscribeEvents(onEvent, onError) {
      this.unsubscribeEvents();
      if (!backendConnected || typeof EventSource === 'undefined') {
        return () => {};
      }
      try {
        eventSource = new EventSource(`${baseUrl}/events/stream`);
        eventSource.onmessage = (evt) => {
          try {
            const parsed = JSON.parse(evt.data);
            if (onEvent) onEvent(parsed);
          } catch (_) {
            // ignore malformed heartbeat messages
          }
        };
        eventSource.onerror = (err) => {
          if (onError) onError(err);
        };
      } catch (err) {
        if (onError) onError(err);
      }
      return () => this.unsubscribeEvents();
    },

    unsubscribeEvents() {
      if (eventSource) {
        eventSource.close();
        eventSource = null;
      }
    }
  };

  global.CityRushAPI = CityRushAPI;
})(window);
