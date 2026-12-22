/**
 * CityRush — Node.js API Bridge (Zero External Dependencies)
 * ------------------------------------------------------------
 * Connects the existing HTML/CSS/JS frontend to the ACTUAL C++ backend
 * (backend/cityrush_engine.exe, compiled directly from the original C++ files).
 *
 * All DSA algorithms, Dijkstra routing, order queue/heap/hash table,
 * vehicle linked list, road blocking stack, and delivery history remain in C++.
 * This server only translates HTTP/JSON/SSE requests into C++ commands.
 */

'use strict';

const http = require('http');
const fs = require('fs');
const path = require('path');
const { spawn } = require('child_process');
const readline = require('readline');

const ROOT_DIR = path.resolve(__dirname, '..');
const FRONTEND_DIR = path.join(ROOT_DIR, 'frontend final');
const ENGINE_EXE = path.join(__dirname, process.platform === 'win32' ? 'cityrush_engine.exe' : 'cityrush_engine');
const PORT = Number(process.env.PORT) || 3000;
const SIM_TICK_MS = Number(process.env.SIM_TICK_MS) || 650;

// ============================================================
// 1. Minimal RFC-4180 CSV parser (reads root datasets untouched)
// ============================================================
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
    } else if (ch === '"') {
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
  if (field.length > 0 || row.length > 0) {
    row.push(field);
    rows.push(row);
  }
  if (rows.length === 0) return [];
  const headers = rows[0].map((h) => h.trim());
  const out = [];
  for (let r = 1; r < rows.length; r++) {
    const vals = rows[r];
    if (vals.length === 1 && vals[0].trim() === '') continue;
    const obj = {};
    for (let c = 0; c < headers.length; c++) {
      obj[headers[c]] = vals[c] !== undefined ? vals[c].trim() : '';
    }
    out.push(obj);
  }
  return out;
}

function loadNetworkFromRootCSVs() {
  const read = (file) => parseCSV(fs.readFileSync(path.join(ROOT_DIR, file), 'utf8'));
  return {
    nodes: read('nodes.csv'),
    roads: read('roads.csv'),
    places: read('places.csv'),
    customers: read('customers.csv')
  };
}

const networkCache = loadNetworkFromRootCSVs();

// ============================================================
// 2. Persistent C++ Engine Process Manager (Serialized Queue)
// ============================================================
let engineProc = null;
let engineReady = false;
let engineMeta = { nodesLoaded: 0, placesLoaded: 0, customersLoaded: 0 };
const commandQueue = [];
let inFlight = null;

function sanitizeArg(value) {
  return String(value ?? '').replace(/[\t\r\n]+/g, ' ').trim();
}

function startEngine() {
  return new Promise((resolve, reject) => {
    if (!fs.existsSync(ENGINE_EXE)) {
      return reject(new Error(`C++ engine binary not found at ${ENGINE_EXE}`));
    }

    engineProc = spawn(ENGINE_EXE, [], {
      cwd: ROOT_DIR,
      stdio: ['pipe', 'pipe', 'pipe']
    });

    const rl = readline.createInterface({ input: engineProc.stdout });
    let initialized = false;

    rl.on('line', (line) => {
      const trimmed = line.trim();
      if (!trimmed) return;

      let parsed;
      try {
        parsed = JSON.parse(trimmed);
      } catch (err) {
        if (inFlight) {
          const req = inFlight;
          inFlight = null;
          req.reject(new Error(`Invalid JSON from C++ engine: ${trimmed.slice(0, 120)}`));
          processNextCommand();
        }
        return;
      }

      if (!initialized) {
        initialized = true;
        if (parsed.ok) {
          engineReady = true;
          engineMeta = {
            nodesLoaded: parsed.nodesLoaded || 0,
            placesLoaded: parsed.placesLoaded || 0,
            customersLoaded: parsed.customersLoaded || 0
          };
          resolve(parsed);
        } else {
          reject(new Error(parsed.error || 'C++ engine failed to initialize'));
        }
        return;
      }

      if (inFlight) {
        const req = inFlight;
        inFlight = null;
        req.resolve(parsed);
        processNextCommand();
      }
    });

    engineProc.stderr.on('data', (chunk) => {
      process.stderr.write(`[C++ stderr] ${chunk}`);
    });

    engineProc.on('exit', (code, signal) => {
      engineReady = false;
      const err = new Error(`C++ engine exited (code=${code}, signal=${signal})`);
      if (!initialized) {
        initialized = true;
        reject(err);
      }
      if (inFlight) {
        inFlight.reject(err);
        inFlight = null;
      }
      while (commandQueue.length > 0) {
        commandQueue.shift().reject(err);
      }
    });

    engineProc.on('error', (err) => {
      engineReady = false;
      if (!initialized) {
        initialized = true;
        reject(err);
      }
    });
  });
}

function processNextCommand() {
  if (inFlight || commandQueue.length === 0 || !engineProc || !engineReady) return;
  const next = commandQueue.shift();
  inFlight = next;
  engineProc.stdin.write(next.line + '\n');
}

function sendCommand(cmd, args = []) {
  return new Promise((resolve, reject) => {
    if (!engineReady || !engineProc) {
      return reject(new Error('C++ engine is not running.'));
    }
    const line = [cmd, ...args.map(sanitizeArg)].join('\t');
    commandQueue.push({ line, resolve, reject });
    processNextCommand();
  });
}

// ============================================================
// 3. Events & SSE Broadcast + Simulation Lifecycle Controller
// ============================================================
const events = []; // newest first
const sseClients = new Set();

const simState = {
  status: 'Idle', // 'Idle' | 'Running' | 'Paused'
  elapsedMs: 0,
  lastTickTs: null,
  timer: null,
  stepping: false
};

function currentElapsedMs() {
  if (simState.status === 'Running' && simState.lastTickTs != null) {
    return simState.elapsedMs + (Date.now() - simState.lastTickTs);
  }
  return simState.elapsedMs;
}

function formatTime(date) {
  return date.toTimeString().slice(0, 8);
}

function pushEvent({ type = 'info', description = '', refId = '' } = {}) {
  const now = new Date();
  const evt = {
    iso: now.toISOString(),
    time: formatTime(now),
    type,
    description,
    refId
  };
  events.unshift(evt);
  if (events.length > 200) events.length = 200;

  const payload = `data: ${JSON.stringify(evt)}\n\n`;
  for (const res of sseClients) {
    try {
      res.write(payload);
    } catch (_) {
      sseClients.delete(res);
    }
  }
  return evt;
}

function stopSimLoop() {
  if (simState.timer) {
    clearInterval(simState.timer);
    simState.timer = null;
  }
}

function startSimLoop() {
  stopSimLoop();
  simState.lastTickTs = Date.now();
  simState.timer = setInterval(async () => {
    if (simState.status !== 'Running' || simState.stepping) return;
    simState.stepping = true;
    try {
      const res = await sendCommand('STEP_SIMULATION');
      if (res.ok && Array.isArray(res.events)) {
        for (const e of res.events) {
          pushEvent(e);
        }
      }
    } catch (err) {
      pushEvent({ type: 'error', description: `Simulation step error: ${err.message}`, refId: 'ENGINE' });
    } finally {
      simState.stepping = false;
    }
  }, SIM_TICK_MS);
}

// ============================================================
// 4. HTTP Helpers & Static File Serving
// ============================================================
const MIME_TYPES = {
  '.html': 'text/html; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.js': 'application/javascript; charset=utf-8',
  '.json': 'application/json; charset=utf-8',
  '.svg': 'image/svg+xml',
  '.png': 'image/png',
  '.jpg': 'image/jpeg',
  '.csv': 'text/csv; charset=utf-8',
  '.ico': 'image/x-icon'
};

function sendJSON(res, statusCode, data) {
  const body = JSON.stringify(data);
  res.writeHead(statusCode, {
    'Content-Type': 'application/json; charset=utf-8',
    'Access-Control-Allow-Origin': '*',
    'Access-Control-Allow-Methods': 'GET, POST, PUT, DELETE, OPTIONS',
    'Access-Control-Allow-Headers': 'Content-Type',
    'Cache-Control': 'no-store'
  });
  res.end(body);
}

function readBodyJSON(req) {
  return new Promise((resolve, reject) => {
    let raw = '';
    req.on('data', (chunk) => {
      raw += chunk;
      if (raw.length > 1024 * 1024) {
        reject(new Error('Request body too large'));
        req.destroy();
      }
    });
    req.on('end', () => {
      if (!raw.trim()) return resolve({});
      try {
        resolve(JSON.parse(raw));
      } catch (_) {
        reject(new Error('Invalid JSON request body'));
      }
    });
    req.on('error', reject);
  });
}

function serveStatic(req, res, pathname) {
  let relPath = pathname === '/' ? '/index.html' : pathname;
  try {
    relPath = decodeURIComponent(relPath);
  } catch (_) {
    res.writeHead(400);
    return res.end('Bad Request');
  }
  const safePath = path.normalize(path.join(FRONTEND_DIR, relPath));
  if (!safePath.startsWith(FRONTEND_DIR)) {
    res.writeHead(403);
    return res.end('Forbidden');
  }
  fs.stat(safePath, (err, stat) => {
    if (err || !stat.isFile()) {
      res.writeHead(404, { 'Content-Type': 'text/plain; charset=utf-8' });
      return res.end('Not Found');
    }
    const ext = path.extname(safePath).toLowerCase();
    res.writeHead(200, {
      'Content-Type': MIME_TYPES[ext] || 'application/octet-stream',
      'Cache-Control': 'no-store'
    });
    fs.createReadStream(safePath).pipe(res);
  });
}

// ============================================================
// 5. Request Router
// ============================================================
const server = http.createServer(async (req, res) => {
  // Handle CORS preflight
  if (req.method === 'OPTIONS') {
    res.writeHead(204, {
      'Access-Control-Allow-Origin': '*',
      'Access-Control-Allow-Methods': 'GET, POST, PUT, DELETE, OPTIONS',
      'Access-Control-Allow-Headers': 'Content-Type'
    });
    return res.end();
  }

  let parsedUrl;
  try {
    parsedUrl = new URL(req.url, `http://${req.headers.host || 'localhost'}`);
  } catch (_) {
    return sendJSON(res, 400, { ok: false, error: 'Malformed URL' });
  }
  const pathname = parsedUrl.pathname;
  const method = req.method;

  // Serve frontend static files for non-API requests
  if (!pathname.startsWith('/api/')) {
    return serveStatic(req, res, pathname);
  }

  try {
    // --- Health & Status ---
    if (method === 'GET' && pathname === '/api/health') {
      const ping = await sendCommand('PING');
      return sendJSON(res, 200, {
        ok: Boolean(ping.ok),
        engine: 'cpp',
        version: '1.0.0',
        simulation: {
          status: simState.status,
          elapsed_ms: Math.round(currentElapsedMs())
        },
        stats: {
          nodesLoaded: ping.nodesLoaded,
          roadsLoaded: networkCache.roads.length,
          placesLoaded: ping.placesLoaded,
          customersLoaded: ping.customersLoaded,
          activeOrders: ping.activeOrders,
          completedDeliveries: ping.completedDeliveries,
          queueSize: ping.queueSize,
          heapSize: ping.heapSize,
          vehicleCount: ping.vehicleCount,
          blockedRoads: ping.blockedRoads
        }
      });
    }

    if (method === 'GET' && pathname === '/api/simulation/status') {
      return sendJSON(res, 200, {
        ok: true,
        status: simState.status,
        elapsed_ms: Math.round(currentElapsedMs())
      });
    }

    // --- Network & Dataset ---
    if (method === 'GET' && pathname === '/api/network') {
      return sendJSON(res, 200, networkCache);
    }
    if (method === 'GET' && pathname === '/api/places') {
      const r = await sendCommand('GET_PLACES');
      return sendJSON(res, r.ok ? 200 : 500, r.ok ? r.data : r);
    }
    if (method === 'GET' && pathname === '/api/customers') {
      const r = await sendCommand('GET_CUSTOMERS');
      return sendJSON(res, r.ok ? 200 : 500, r.ok ? r.data : r);
    }

    // --- Orders ---
    if (method === 'GET' && pathname === '/api/orders') {
      const r = await sendCommand('GET_ORDERS');
      return sendJSON(res, r.ok ? 200 : 500, r.ok ? r.data : r);
    }
    if (method === 'POST' && pathname === '/api/orders') {
      const body = await readBodyJSON(req);
      const orderId = body.orderId ?? body.orderID ?? body.id;
      const placeId = body.pickupPlaceId ?? body.placeId ?? body.placeID ?? body.pickup_place_id;
      const customerId = body.customerId ?? body.customerID ?? body.customer_id;
      const priority = body.priority ?? 2;
      const deadline = body.deadline ?? 30;
      const r = await sendCommand('CREATE_ORDER', [orderId, placeId, customerId, priority, deadline]);
      if (!r.ok) return sendJSON(res, 400, r);
      pushEvent({ type: 'info', description: r.log || `Order #${orderId} created.`, refId: String(orderId) });
      return sendJSON(res, 201, r);
    }
    if (method === 'POST' && pathname === '/api/orders/process-queue') {
      const r = await sendCommand('PROCESS_QUEUE');
      if (!r.ok) return sendJSON(res, 400, r);
      pushEvent({ type: 'info', description: r.log || 'Processed queue into MaxHeap.', refId: 'HEAP' });
      return sendJSON(res, 200, r);
    }
    if (method === 'POST' && pathname === '/api/orders/dispatch') {
      const r = await sendCommand('DISPATCH');
      if (!r.ok) return sendJSON(res, 400, r);
      const msg = (r.log || 'Dispatched highest priority order.').replace(/\s+/g, ' ').trim();
      pushEvent({ type: 'route', description: msg, refId: 'DISPATCH' });
      return sendJSON(res, 200, r);
    }
    const pickupMatch = pathname.match(/^\/api\/orders\/(\d+)\/pickup$/);
    if (method === 'POST' && pickupMatch) {
      const orderId = pickupMatch[1];
      const r = await sendCommand('MOVE_PICKUP', [orderId]);
      if (!r.ok) return sendJSON(res, 400, r);
      pushEvent({ type: 'info', description: `Order #${orderId} moved to pickup.`, refId: orderId });
      return sendJSON(res, 200, r);
    }
    const dropoffMatch = pathname.match(/^\/api\/orders\/(\d+)\/dropoff$/);
    if (method === 'POST' && dropoffMatch) {
      const orderId = dropoffMatch[1];
      const r = await sendCommand('MOVE_DROPOFF', [orderId]);
      if (!r.ok) return sendJSON(res, 400, r);
      pushEvent({ type: 'success', description: `Order #${orderId} moved to drop-off.`, refId: orderId });
      return sendJSON(res, 200, r);
    }

    // --- Vehicles ---
    if (method === 'GET' && pathname === '/api/vehicles') {
      const r = await sendCommand('GET_VEHICLES');
      return sendJSON(res, r.ok ? 200 : 500, r.ok ? r.data : r);
    }
    if (method === 'GET' && pathname === '/api/vehicles/positions') {
      const r = await sendCommand('GET_POSITIONS');
      return sendJSON(res, r.ok ? 200 : 500, r.ok ? r.data : r);
    }
    if (method === 'POST' && pathname === '/api/vehicles') {
      const body = await readBodyJSON(req);
      const vehicleId = body.vehicleId ?? body.vehicleID ?? body.id;
      const driverName = body.driverName ?? body.driver_name ?? '';
      const vehicleType = body.vehicleType ?? body.type ?? body.vehicle_type ?? '';
      const currentNode = body.currentNode ?? body.nodeId ?? body.nodeIndex ?? 0;
      const r = await sendCommand('ADD_VEHICLE', [vehicleId, driverName, vehicleType, currentNode]);
      if (!r.ok) return sendJSON(res, 400, r);
      pushEvent({ type: 'success', description: `Vehicle #${vehicleId} (${driverName}, ${vehicleType}) added at node ${r.nodeId}.`, refId: String(vehicleId) });
      return sendJSON(res, 201, r);
    }
    const vehicleMatch = pathname.match(/^\/api\/vehicles\/(\d+)$/);
    if (method === 'PUT' && vehicleMatch) {
      const vehicleId = vehicleMatch[1];
      const body = await readBodyJSON(req);
      const r = await sendCommand('UPDATE_VEHICLE', [vehicleId, body.driverName || '', body.vehicleType || body.type || '']);
      if (!r.ok) return sendJSON(res, 400, r);
      pushEvent({ type: 'info', description: r.log || `Vehicle #${vehicleId} updated.`, refId: vehicleId });
      return sendJSON(res, 200, r);
    }
    if (method === 'DELETE' && vehicleMatch) {
      const vehicleId = vehicleMatch[1];
      const r = await sendCommand('REMOVE_VEHICLE', [vehicleId]);
      if (!r.ok) return sendJSON(res, 400, r);
      pushEvent({ type: 'warning', description: r.log || `Vehicle #${vehicleId} removed.`, refId: vehicleId });
      return sendJSON(res, 200, r);
    }

    // --- Routes (C++ Dijkstra) & Road Blocking (C++ RoadBlockStack) ---
    if (method === 'GET' && pathname === '/api/routes') {
      const r = await sendCommand('GET_ROUTES');
      return sendJSON(res, r.ok ? 200 : 500, r.ok ? r.data : r);
    }
    if (method === 'POST' && pathname === '/api/routes/calculate') {
      const body = await readBodyJSON(req);
      const source = body.source ?? body.from ?? body.sourceNodeId;
      const destination = body.destination ?? body.to ?? body.destinationNodeId;
      const mode = body.mode === 'time' ? 'time' : 'distance';
      const r = await sendCommand('CALC_ROUTE', [source, destination, mode]);
      if (!r.ok) return sendJSON(res, 400, r);
      pushEvent({
        type: 'route',
        description: `Dijkstra (${mode}): ${r.distance_km.toFixed(3)} km / ${r.travel_time_min.toFixed(2)} min (${r.node_ids.length} nodes).`,
        refId: 'DIJKSTRA'
      });
      return sendJSON(res, 200, r);
    }
    if (method === 'DELETE' && pathname === '/api/routes/custom') {
      const r = await sendCommand('CLEAR_CUSTOM_ROUTE');
      return sendJSON(res, 200, r);
    }
    if (method === 'GET' && pathname === '/api/roads/blocked') {
      const r = await sendCommand('GET_BLOCKED');
      return sendJSON(res, r.ok ? 200 : 500, r.ok ? r.data : r);
    }
    if (method === 'POST' && pathname === '/api/roads/block') {
      const body = await readBodyJSON(req);
      const r = await sendCommand('BLOCK_ROAD', [body.from, body.to]);
      if (!r.ok) return sendJSON(res, 400, r);
      pushEvent({ type: 'warning', description: `Blocked road ${r.fromNodeId} -> ${r.toNodeId}.`, refId: 'STACK' });
      return sendJSON(res, 200, r);
    }
    if (method === 'POST' && pathname === '/api/roads/undo') {
      const r = await sendCommand('UNDO_ROAD');
      if (!r.ok) return sendJSON(res, 400, r);
      pushEvent({ type: 'info', description: `Unblocked road ${r.fromNodeId} -> ${r.toNodeId}.`, refId: 'STACK' });
      return sendJSON(res, 200, r);
    }

    // --- Delivery History ---
    if (method === 'GET' && pathname === '/api/history') {
      const r = await sendCommand('GET_HISTORY');
      return sendJSON(res, r.ok ? 200 : 500, r.ok ? r.data : r);
    }

    // --- Events & SSE ---
    if (method === 'GET' && pathname === '/api/events') {
      const since = parsedUrl.searchParams.get('since') || '';
      if (since) {
        const filtered = events.filter((e) => e.iso > since);
        return sendJSON(res, 200, filtered);
      }
      return sendJSON(res, 200, events);
    }
    if (method === 'GET' && pathname === '/api/events/stream') {
      res.writeHead(200, {
        'Content-Type': 'text/event-stream; charset=utf-8',
        'Cache-Control': 'no-cache',
        'Connection': 'keep-alive',
        'Access-Control-Allow-Origin': '*'
      });
      res.write(': connected\n\n');
      sseClients.add(res);
      req.on('close', () => {
        sseClients.delete(res);
      });
      return;
    }

    // --- Simulation Controls ---
    if (method === 'POST' && pathname === '/api/simulation/start') {
      if (simState.status !== 'Running') {
        if (simState.status === 'Idle') {
          simState.elapsedMs = 0;
        }
        simState.status = 'Running';
        startSimLoop();
        pushEvent({ type: 'success', description: 'Automated C++ simulation started.', refId: 'ENGINE' });
      }
      return sendJSON(res, 200, {
        ok: true,
        status: simState.status,
        elapsed_ms: Math.round(currentElapsedMs())
      });
    }
    if (method === 'POST' && pathname === '/api/simulation/pause') {
      if (simState.status === 'Running') {
        simState.elapsedMs = currentElapsedMs();
        simState.lastTickTs = null;
        simState.status = 'Paused';
        stopSimLoop();
        pushEvent({ type: 'warning', description: 'Automated C++ simulation paused.', refId: 'ENGINE' });
      }
      return sendJSON(res, 200, {
        ok: true,
        status: simState.status,
        elapsed_ms: Math.round(currentElapsedMs())
      });
    }
    if (method === 'POST' && pathname === '/api/simulation/resume') {
      if (simState.status === 'Paused') {
        simState.status = 'Running';
        startSimLoop();
        pushEvent({ type: 'info', description: 'Automated C++ simulation resumed.', refId: 'ENGINE' });
      }
      return sendJSON(res, 200, {
        ok: true,
        status: simState.status,
        elapsed_ms: Math.round(currentElapsedMs())
      });
    }
    if (method === 'POST' && pathname === '/api/simulation/reset') {
      stopSimLoop();
      simState.status = 'Idle';
      simState.elapsedMs = 0;
      simState.lastTickTs = null;
      const r = await sendCommand('RESET');
      events.length = 0;
      pushEvent({ type: 'info', description: r.log || 'Simulation reset to Idle.', refId: 'RESET' });
      return sendJSON(res, 200, {
        ok: Boolean(r.ok),
        status: 'Idle',
        elapsed_ms: 0
      });
    }

    return sendJSON(res, 404, { ok: false, error: `Endpoint not found: ${method} ${pathname}` });
  } catch (err) {
    return sendJSON(res, 500, { ok: false, error: err.message || 'Internal server error' });
  }
});

async function main() {
  try {
    await startEngine();
    pushEvent({
      type: 'success',
      description: `C++ engine ready (${engineMeta.nodesLoaded} nodes, ${networkCache.roads.length} roads, ${engineMeta.placesLoaded} places, ${engineMeta.customersLoaded} customers).`,
      refId: 'CPP'
    });
    server.listen(PORT, '127.0.0.1', () => {
      console.log(`CityRush API bridge running at http://localhost:${PORT}`);
      console.log(`Frontend served at http://localhost:${PORT}/`);
      console.log(`API base URL: http://localhost:${PORT}/api`);
      console.log(`C++ engine loaded: ${engineMeta.nodesLoaded} nodes, ${networkCache.roads.length} roads, ${engineMeta.placesLoaded} places, ${engineMeta.customersLoaded} customers`);
    });
  } catch (err) {
    console.error('Failed to start CityRush API bridge:', err.message);
    process.exit(1);
  }
}

process.on('SIGINT', () => {
  stopSimLoop();
  if (engineProc) engineProc.kill();
  process.exit(0);
});
process.on('SIGTERM', () => {
  stopSimLoop();
  if (engineProc) engineProc.kill();
  process.exit(0);
});

main();
