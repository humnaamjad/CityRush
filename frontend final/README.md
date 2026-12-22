# CityRush — Automated Delivery Simulation Dashboard

A modular dark-themed frontend for **CityRush**, a university Data Structures & Algorithms (DSA) project built around the **real OpenStreetMap road network of Islamabad, Pakistan (F-6 and F-7 sectors)**.

> **Scope:** Automated Delivery Simulation Mode only.  
> **Data Integrity:** No Dijkstra or routing algorithm is implemented in JavaScript. All shortest paths, vehicle assignments, and authoritative delivery results come exclusively from the C++ engine via the future Node.js / Express backend.

---

## Folder Structure

```text
frontend/
├── index.html          # Full-screen dashboard shell & views
├── style.css           # Dark control-room theme (no external CSS framework)
├── script.js           # Entry point wiring modules together
├── assets/
│   └── logo.svg        # CityRush vector mark
├── data/               # Real Islamabad F-6 / F-7 CSV datasets (UTF-8)
│   ├── nodes.csv       # 3,772 road-network vertices
│   ├── roads.csv       # 9,071 directed road connections
│   ├── places.csv      # 274 named pickup locations (English/Urdu/Chinese)
│   └── customers.csv   # 20 customer home locations
└── js/
    ├── api.js          # Backend REST/SSE placeholders + RFC-4180 CSV loader
    ├── demo-preview.js # Strictly isolated, OFF-by-default UI preview data
    ├── map.js          # Web Mercator HTML5 Canvas map & route/vehicle renderer
    ├── simulation.js   # Simulation lifecycle controls & live event log
    ├── orders.js       # Searchable/filterable orders panel & detail drawer
    ├── vehicles.js     # Fleet management panel & map selection highlighting
    └── dashboard.js    # Navigation, KPIs, history table, analytics charts & settings
```

---

## Running Locally on Windows

Because the browser `fetch()` API loads the CSV datasets from `frontend/data/`, serve the `frontend` folder over a local HTTP server instead of double-clicking `index.html` (`file://` blocks `fetch`).

### Option 1 — Using Python (Recommended, installed on this PC as `py`)

1. Open **PowerShell** inside the `frontend` directory:
   ```powershell
   cd "c:\Users\SC\Desktop\DSA Project\frontend"
   py -m http.server 8080
   ```
2. Open your browser to:
   ```text
   http://localhost:8080
   ```

### Option 2 — Using Node.js (`npx serve`)

```powershell
cd "c:\Users\SC\Desktop\DSA Project\frontend"
npx serve -l 8080
```

### Option 3 — VS Code Live Server

Open `frontend/index.html` in VS Code and click **Go Live** (Live Server extension).

---

## Data Modes (Academic Integrity)

1. **Dataset Preview · Backend Offline (Default):**
   - Loads the **real** Islamabad F-6 / F-7 CSV datasets (`nodes.csv`, `roads.csv`, `places.csv`, `customers.csv`).
   - Displays all 3,772 vertices, 9,071 directed edges (with road hierarchy styling and optional direction arrows), 274 pickup places, and 20 customer homes using a Web Mercator projection.
   - Leaves delivery KPIs, orders, fleet, history, and Dijkstra routes empty (`—`) because the C++ engine is not connected yet.
2. **Temporary UI Preview (Optional, OFF by default):**
   - Toggle in **Settings & API** (or click **Enable UI Preview** in the top banner).
   - Populates clearly labeled `DEMO PREVIEW` rows for orders, fleet, events, and history referencing real place/customer names so filters and UI layouts can be inspected.
   - **Does NOT** compute fake Dijkstra routes, distances, or vehicle movements.
3. **C++ Engine Connected (Live):**
   - Configure the Node.js / Express backend URL in **Settings & API** (default placeholder: `http://localhost:3000/api`) and click **Test & Connect**.

---

## Backend Integration Contract (Placeholders in `js/api.js`)

When integrating your Node.js / Express wrapper around the C++ engine, implement these endpoints:

| Method | Endpoint | Purpose |
| :--- | :--- | :--- |
| `GET` | `/api/health` | Returns `{ ok: true }` to mark engine online |
| `GET` | `/api/network` | Optional: returns `{ nodes, roads, places, customers }` |
| `GET` | `/api/orders` | Returns order list from C++ circular queue / heap / hash table |
| `GET` | `/api/vehicles` | Returns fleet list from C++ singly linked list |
| `GET` | `/api/vehicles/positions` | Returns `[{ vehicle_id, node_id, lat, lon, status, active_order_id }]` |
| `GET` | `/api/routes` | Returns Dijkstra routes: `[{ route_id, order_id, vehicle_id, status, node_ids: [], distance_km }]` |
| `GET` | `/api/history` | Returns completed delivery records |
| `GET` | `/api/events?since=<iso>` | Returns simulation event feed |
| `GET` | `/api/events/stream` | Optional Server-Sent Events stream for real-time events |
| `POST` | `/api/simulation/start` | Starts automated simulation |
| `POST` | `/api/simulation/pause` | Pauses automated simulation |
| `POST` | `/api/simulation/resume` | Resumes automated simulation |
| `POST` | `/api/simulation/reset` | Resets automated simulation |
