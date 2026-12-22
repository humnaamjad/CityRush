/**
 * CityRush — Real Islamabad F-6 / F-7 Interactive Canvas Map
 * ------------------------------------------------------------
 * Renders the ACTUAL OpenStreetMap road graph loaded from:
 *  - nodes.csv     (3,772 vertices)
 *  - roads.csv     (9,071 directed edges)
 *  - places.csv    (274 named pickup locations)
 *  - customers.csv (20 customer home locations)
 *
 * Uses a proper Web Mercator geographic projection so spatial
 * relationships and road bearings are preserved accurately.
 *
 * Supports:
 *  - Smooth zoom (wheel toward cursor & buttons) and drag pan
 *  - Reset view & Focus F-6 / F-7 core
 *  - Road hierarchy styling & optional directed edge arrows
 *  - Layer toggles (places, customers, nodes, arrows, labels, routes)
 *  - Hit-testing & click/hover selection with snapped road-node link
 *  - Rendering real C++ Dijkstra routes from node_id[] arrays
 *  - Smooth vehicle marker interpolation along assigned C++ routes
 *
 * DOES NOT implement Dijkstra or any routing algorithm in JS.
 */

(function (global) {
  'use strict';

  const ROAD_STYLES = {
    trunk:         { color: '#45446a', width: 2.7, tier: 4 },
    primary:       { color: '#35344f', width: 2.3, tier: 4 },
    secondary:     { color: '#302e49', width: 1.8, tier: 3 },
    tertiary:      { color: '#29283f', width: 1.5, tier: 3 },
    unclassified:  { color: '#25243b', width: 1.1, tier: 2 },
    residential:   { color: '#25243b', width: 1.0, tier: 2 },
    living_street: { color: '#202139', width: 0.9, tier: 1 },
    service:       { color: '#1c2035', width: 0.8, tier: 1 }
  };

  const PLACE_COLORS = {
    cafe:        '#a855f7',
    default:     '#a855f7'
  };

  // Web Mercator projection helpers (in normalized radians-scaled units)
  function lonToMercX(lon) {
    return (lon * Math.PI) / 180;
  }

  function latToMercY(lat) {
    const clamped = Math.max(-85.0511, Math.min(85.0511, lat));
    const rad = (clamped * Math.PI) / 180;
    return Math.log(Math.tan(Math.PI / 4 + rad / 2));
  }

  function mercXToLon(x) {
    return (x * 180) / Math.PI;
  }

  function mercYToLat(y) {
    return ((2 * Math.atan(Math.exp(y)) - Math.PI / 2) * 180) / Math.PI;
  }

  class CityMapRenderer {
    constructor(canvas, callbacks = {}) {
      this.canvas = canvas;
      this.ctx = canvas.getContext('2d');
      this.callbacks = callbacks;

      this.dataset = null;
      this.projectedNodes = new Map();
      this.projectedPlaces = [];
      this.projectedCustomers = [];
      this.roadsByTier = { 1: [], 2: [], 3: [], 4: [] };

      this.boundsMerc = null;
      this.coreBoundsMerc = null;

      // Camera state in world Mercator units -> screen px
      this.width = 800;
      this.height = 500;
      this.dpr = Math.min(window.devicePixelRatio || 1, 2);
      this.scale = 1;
      this.baseScale = 1;
      this.centerX = 0;
      this.centerY = 0;

      // Interaction state
      this.isDragging = false;
      this.dragMoved = false;
      this.lastMouseX = 0;
      this.lastMouseY = 0;
      this.hovered = null;
      this.selected = null;

      // Layer visibility
      this.layers = {
        places: true,
        customers: true,
        nodes: false,
        arrows: false,
        labels: true,
        routes: true
      };

      // Live engine overlays (populated ONLY from backend C++ engine)
      this.routes = [];        // [{ routeId, orderId, vehicleId, status, nodeIds: string[] }]
      this.vehicles = [];      // [{ id, nodeId, lat, lon, status, activeOrderId, routeProgress? }]
      this.highlightedVehicleId = null;
      this.highlightedOrderId = null;
      this.highlightedMarkers = []; // [{ type: 'place'|'customer', id }]

      this.rafId = null;
      this.needsRender = true;
      this.lastAnimTs = 0;

      this._bindEvents();
      this.resize();
      this._startLoop();
    }

    setDataset(dataset) {
      this.dataset = dataset;
      this.projectedNodes.clear();
      this.projectedPlaces = [];
      this.projectedCustomers = [];
      this.roadsByTier = { 1: [], 2: [], 3: [], 4: [] };

      let minX = Infinity, maxX = -Infinity, minY = Infinity, maxY = -Infinity;
      for (const n of dataset.nodes) {
        const mx = lonToMercX(n.lon);
        const my = latToMercY(n.lat);
        this.projectedNodes.set(n.id, { x: mx, y: my, ref: n });
        if (mx < minX) minX = mx;
        if (mx > maxX) maxX = mx;
        if (my < minY) minY = my;
        if (my > maxY) maxY = my;
      }
      this.boundsMerc = { minX, maxX, minY, maxY };

      // Core F-6 / F-7 bounds derived from real places + customers
      let cMinX = Infinity, cMaxX = -Infinity, cMinY = Infinity, cMaxY = -Infinity;
      for (const p of dataset.places) {
        const mx = lonToMercX(p.lon);
        const my = latToMercY(p.lat);
        this.projectedPlaces.push({ x: mx, y: my, ref: p, type: 'place' });
        if (mx < cMinX) cMinX = mx;
        if (mx > cMaxX) cMaxX = mx;
        if (my < cMinY) cMinY = my;
        if (my > cMaxY) cMaxY = my;
      }
      for (const c of dataset.customers) {
        const mx = lonToMercX(c.lon);
        const my = latToMercY(c.lat);
        this.projectedCustomers.push({ x: mx, y: my, ref: c, type: 'customer' });
        if (mx < cMinX) cMinX = mx;
        if (mx > cMaxX) cMaxX = mx;
        if (my < cMinY) cMinY = my;
        if (my > cMaxY) cMaxY = my;
      }
      this.coreBoundsMerc = Number.isFinite(cMinX)
        ? { minX: cMinX, maxX: cMaxX, minY: cMinY, maxY: cMaxY }
        : this.boundsMerc;

      // Group real directed edges by visual hierarchy tier (painter's order)
      for (const road of dataset.roads) {
        if (road.isSelfLoop) continue;
        const fromP = this.projectedNodes.get(road.from);
        const toP = this.projectedNodes.get(road.to);
        if (!fromP || !toP) continue;
        const style = ROAD_STYLES[road.roadType] || ROAD_STYLES.unclassified;
        this.roadsByTier[style.tier].push({
          x1: fromP.x,
          y1: fromP.y,
          x2: toP.x,
          y2: toP.y,
          style,
          road
        });
      }

      this.fitBounds(this.boundsMerc, 0.06, true);
      this.requestRender();
    }

    resize() {
      const rect = this.canvas.parentElement.getBoundingClientRect();
      this.width = Math.max(200, Math.floor(rect.width));
      this.height = Math.max(200, Math.floor(rect.height));
      this.dpr = Math.min(window.devicePixelRatio || 1, 2);
      this.canvas.width = Math.floor(this.width * this.dpr);
      this.canvas.height = Math.floor(this.height * this.dpr);
      this.canvas.style.width = `${this.width}px`;
      this.canvas.style.height = `${this.height}px`;
      if (this.boundsMerc && this.baseScale === 1) {
        this.fitBounds(this.boundsMerc, 0.06, true);
      }
      this.requestRender();
    }

    fitBounds(bounds, padRatio = 0.08, setAsBase = false) {
      if (!bounds) return;
      const spanX = Math.max(1e-7, bounds.maxX - bounds.minX);
      const spanY = Math.max(1e-7, bounds.maxY - bounds.minY);
      const availW = this.width * (1 - padRatio * 2);
      const availH = this.height * (1 - padRatio * 2);
      this.scale = Math.min(availW / spanX, availH / spanY);
      if (setAsBase) this.baseScale = this.scale;
      this.centerX = (bounds.minX + bounds.maxX) / 2;
      this.centerY = (bounds.minY + bounds.maxY) / 2;
      this._emitZoom();
      this.requestRender();
    }

    resetView() {
      if (!this.boundsMerc) return;
      this.fitBounds(this.boundsMerc, 0.06, true);
    }

    focusCoreSector() {
      if (!this.coreBoundsMerc) return;
      this.fitBounds(this.coreBoundsMerc, 0.12);
    }

    zoomBy(factor, anchorX = this.width / 2, anchorY = this.height / 2) {
      const before = this.screenToWorld(anchorX, anchorY);
      const minScale = this.baseScale * 0.55;
      const maxScale = this.baseScale * 24;
      this.scale = Math.max(minScale, Math.min(maxScale, this.scale * factor));
      const after = this.worldToScreen(before.x, before.y);
      this.centerX -= (anchorX - after.x) / this.scale;
      this.centerY += (anchorY - after.y) / this.scale;
      this._emitZoom();
      this.requestRender();
    }

    worldToScreen(mx, my) {
      return {
        x: (mx - this.centerX) * this.scale + this.width / 2,
        y: (this.centerY - my) * this.scale + this.height / 2
      };
    }

    screenToWorld(sx, sy) {
      return {
        x: (sx - this.width / 2) / this.scale + this.centerX,
        y: this.centerY - (sy - this.height / 2) / this.scale
      };
    }

    setLayer(name, enabled) {
      if (!(name in this.layers)) return;
      this.layers[name] = Boolean(enabled);
      this.requestRender();
    }

    /**
     * Set real C++ Dijkstra routes.
     * Each route: { routeId, orderId, vehicleId, status: 'active'|'completed'|'pending', nodeIds: string[] }
     */
    setRoutes(routes) {
      this.routes = (Array.isArray(routes) ? routes : []).map((route) => ({
        ...route,
        orderId: route.orderId ?? route.order_id,
        vehicleId: route.vehicleId ?? route.vehicle_id
      }));
      this.requestRender();
    }

    /**
     * Set real vehicle states from C++ engine.
     * Smoothly animates vehicles that have lat/lon targets or a nodeId position.
     */
    setVehicles(vehicles) {
      const prevMap = new Map(this.vehicles.map((v) => [v.id, v]));
      this.vehicles = (Array.isArray(vehicles) ? vehicles : []).map((v) => {
        let targetX = null;
        let targetY = null;
        if (Number.isFinite(v.lon) && Number.isFinite(v.lat)) {
          targetX = lonToMercX(v.lon);
          targetY = latToMercY(v.lat);
        } else if (v.currentNodeId && this.projectedNodes.has(String(v.currentNodeId))) {
          const pn = this.projectedNodes.get(String(v.currentNodeId));
          targetX = pn.x;
          targetY = pn.y;
        }
        const prev = prevMap.get(v.id);
        return {
          ...v,
          _x: prev && prev._x !== null ? prev._x : targetX,
          _y: prev && prev._y !== null ? prev._y : targetY,
          _targetX: targetX,
          _targetY: targetY
        };
      });
      this.requestRender();
    }

    highlightVehicle(vehicleId) {
      this.highlightedVehicleId = vehicleId || null;
      const veh = this.vehicles.find((v) => v.id === vehicleId);
      if (veh && veh._targetX !== null && veh._targetY !== null) {
        this.centerX = veh._targetX;
        this.centerY = veh._targetY;
      }
      this.requestRender();
    }

    highlightMarkers(markers = [], centerOnFirst = false) {
      this.highlightedMarkers = markers.map((marker) => ({ ...marker, id: String(marker.id) }));
      if (centerOnFirst && markers.length > 0) {
        const first = markers[0];
        const pt = this._findEntityPoint(first.type, first.id);
        if (pt) {
          this.centerX = pt.x;
          this.centerY = pt.y;
          this.scale = Math.max(this.scale, this.baseScale * 2.6);
          this._emitZoom();
        }
      }
      this.requestRender();
    }

    focusEntity(type, id) {
      const pt = this._findEntityPoint(type, id);
      if (!pt) return false;
      this.selected = pt;
      this.centerX = pt.x;
      this.centerY = pt.y;
      this.scale = Math.max(this.scale, this.baseScale * 3.2);
      this._emitZoom();
      this.requestRender();
      if (this.callbacks.onSelect) this.callbacks.onSelect(pt);
      return true;
    }

    clearSelection() {
      this.selected = null;
      this.requestRender();
    }

    _findEntityPoint(type, id) {
      const key = String(id);
      if (type === 'place') {
        return this.projectedPlaces.find((p) => p.ref.id === key) || null;
      }
      if (type === 'customer') {
        return this.projectedCustomers.find((c) => c.ref.id === key) || null;
      }
      if (type === 'node') {
        const n = this.projectedNodes.get(key);
        return n ? { x: n.x, y: n.y, ref: n.ref, type: 'node' } : null;
      }
      return null;
    }

    requestRender() {
      this.needsRender = true;
    }

    _emitZoom() {
      if (this.callbacks.onZoomChange) {
        const pct = Math.round((this.scale / Math.max(this.baseScale, 1e-9)) * 100);
        this.callbacks.onZoomChange(pct);
      }
    }

    _bindEvents() {
      const c = this.canvas;

      c.addEventListener('mousedown', (e) => {
        if (e.button !== 0) return;
        this.isDragging = true;
        this.dragMoved = false;
        this.lastMouseX = e.clientX;
        this.lastMouseY = e.clientY;
        c.classList.add('dragging');
      });

      window.addEventListener('mousemove', (e) => {
        const rect = c.getBoundingClientRect();
        const mx = e.clientX - rect.left;
        const my = e.clientY - rect.top;

        if (this.isDragging) {
          const dx = e.clientX - this.lastMouseX;
          const dy = e.clientY - this.lastMouseY;
          if (Math.abs(dx) > 2 || Math.abs(dy) > 2) this.dragMoved = true;
          this.centerX -= dx / this.scale;
          this.centerY += dy / this.scale;
          this.lastMouseX = e.clientX;
          this.lastMouseY = e.clientY;
          this.requestRender();
          return;
        }

        if (mx >= 0 && my >= 0 && mx <= this.width && my <= this.height) {
          const world = this.screenToWorld(mx, my);
          if (this.callbacks.onCursorMove) {
            this.callbacks.onCursorMove(mercYToLat(world.y), mercXToLon(world.x));
          }
          const hit = this._hitTest(mx, my);
          const prevKey = this.hovered ? `${this.hovered.type}:${this.hovered.ref.id}` : '';
          const nextKey = hit ? `${hit.type}:${hit.ref.id}` : '';
          if (prevKey !== nextKey) {
            this.hovered = hit;
            c.classList.toggle('hovering-marker', Boolean(hit));
            this.requestRender();
          }
        }
      });

      window.addEventListener('mouseup', (e) => {
        if (!this.isDragging) return;
        this.isDragging = false;
        c.classList.remove('dragging');
        if (!this.dragMoved) {
          const rect = c.getBoundingClientRect();
          const mx = e.clientX - rect.left;
          const my = e.clientY - rect.top;
          const hit = this._hitTest(mx, my);
          this.selected = hit;
          this.requestRender();
          if (this.callbacks.onSelect) this.callbacks.onSelect(hit);
        }
      });

      c.addEventListener('wheel', (e) => {
        e.preventDefault();
        const rect = c.getBoundingClientRect();
        const mx = e.clientX - rect.left;
        const my = e.clientY - rect.top;
        const factor = e.deltaY < 0 ? 1.18 : 1 / 1.18;
        this.zoomBy(factor, mx, my);
      }, { passive: false });

      if (typeof ResizeObserver !== 'undefined') {
        const ro = new ResizeObserver(() => this.resize());
        ro.observe(c.parentElement);
      } else {
        window.addEventListener('resize', () => this.resize());
      }
    }

    _hitTest(sx, sy) {
      if (!this.dataset) return null;

      // 1. Vehicles (highest priority)
      for (const v of this.vehicles) {
        if (v._x === null || v._y === null) continue;
        const p = this.worldToScreen(v._x, v._y);
        if (Math.hypot(p.x - sx, p.y - sy) <= 11) {
          return { type: 'vehicle', ref: v, x: v._x, y: v._y };
        }
      }

      // 2. Customers
      if (this.layers.customers) {
        let best = null, bestD = 10;
        for (const c of this.projectedCustomers) {
          const p = this.worldToScreen(c.x, c.y);
          const d = Math.hypot(p.x - sx, p.y - sy);
          if (d < bestD) { bestD = d; best = c; }
        }
        if (best) return best;
      }

      // 3. Places
      if (this.layers.places) {
        let best = null, bestD = 8.5;
        for (const pl of this.projectedPlaces) {
          const p = this.worldToScreen(pl.x, pl.y);
          const d = Math.hypot(p.x - sx, p.y - sy);
          if (d < bestD) { bestD = d; best = pl; }
        }
        if (best) return best;
      }

      // 4. Road network vertices (when visible)
      if (this.layers.nodes) {
        let best = null, bestD = 7;
        for (const pn of this.projectedNodes.values()) {
          const p = this.worldToScreen(pn.x, pn.y);
          const d = Math.hypot(p.x - sx, p.y - sy);
          if (d < bestD) { bestD = d; best = { type: 'node', x: pn.x, y: pn.y, ref: pn.ref }; }
        }
        if (best) return best;
      }

      return null;
    }

    _startLoop() {
      const tick = (ts) => {
        const dt = this.lastAnimTs ? Math.min(0.1, (ts - this.lastAnimTs) / 1000) : 0.016;
        this.lastAnimTs = ts;

        // Smooth vehicle position interpolation when live engine positions arrive
        let animating = false;
        for (const v of this.vehicles) {
          if (v._targetX === null || v._targetY === null) continue;
          const dx = v._targetX - v._x;
          const dy = v._targetY - v._y;
          if (Math.hypot(dx, dy) * this.scale > 0.25) {
            const alpha = Math.min(1, dt * 6);
            v._x += dx * alpha;
            v._y += dy * alpha;
            animating = true;
          } else {
            v._x = v._targetX;
            v._y = v._targetY;
          }
        }

        const reducedMotion = window.matchMedia('(prefers-reduced-motion: reduce)').matches;
        const routeMotion = !reducedMotion && this.routes.some((route) =>
          route.status !== 'completed' && (this.layers.routes || this._isRouteHighlighted(route)));
        const routeFrame = routeMotion && ts - (this.lastRouteFrame || 0) >= 100;
        if (routeFrame) {
          this.lastRouteFrame = ts;
          this.routeDashOffset = -(ts / 90) % 18;
        }
        if (this.needsRender || animating || routeFrame) {
          this.render();
          this.needsRender = false;
        }
        this.rafId = requestAnimationFrame(tick);
      };
      this.rafId = requestAnimationFrame(tick);
    }

    render() {
      const ctx = this.ctx;
      ctx.save();
      ctx.scale(this.dpr, this.dpr);

      // Background
      ctx.fillStyle = '#0b1020';
      ctx.fillRect(0, 0, this.width, this.height);
      const light = ctx.createRadialGradient(this.width * .72, 0, 0, this.width * .72, 0, Math.max(this.width, this.height) * .75);
      light.addColorStop(0, 'rgba(91, 124, 255, 0.15)');
      light.addColorStop(.45, 'rgba(168, 85, 247, 0.07)');
      light.addColorStop(1, 'rgba(11, 16, 32, 0)');
      ctx.fillStyle = light;
      ctx.fillRect(0, 0, this.width, this.height);

      // Subtle geographic graticule grid
      this._drawGraticule(ctx);

      if (!this.dataset) {
        ctx.restore();
        return;
      }

      const zoomRatio = this.scale / Math.max(this.baseScale, 1e-9);
      const lineBoost = Math.min(2.1, Math.max(0.85, Math.pow(zoomRatio, 0.35)));

      // Draw directed roads in hierarchy tier order (painter's algorithm)
      const drawArrows = this.layers.arrows && zoomRatio >= 1.6;
      for (const tier of [1, 2, 3, 4]) {
        const list = this.roadsByTier[tier];
        if (!list.length) continue;

        ctx.beginPath();
        let lastColor = null;
        let lastWidth = 0;

        for (let i = 0; i < list.length; i++) {
          const seg = list[i];
          const p1 = this.worldToScreen(seg.x1, seg.y1);
          const p2 = this.worldToScreen(seg.x2, seg.y2);

          // Fast viewport culling
          if (
            (p1.x < -30 && p2.x < -30) ||
            (p1.x > this.width + 30 && p2.x > this.width + 30) ||
            (p1.y < -30 && p2.y < -30) ||
            (p1.y > this.height + 30 && p2.y > this.height + 30)
          ) continue;

          const width = seg.style.width * lineBoost;
          if (seg.style.color !== lastColor || Math.abs(width - lastWidth) > 0.15) {
            if (lastColor !== null) ctx.stroke();
            ctx.beginPath();
            ctx.strokeStyle = seg.style.color;
            ctx.lineWidth = width;
            ctx.lineCap = 'round';
            lastColor = seg.style.color;
            lastWidth = width;
          }
          ctx.moveTo(p1.x, p1.y);
          ctx.lineTo(p2.x, p2.y);
        }
        if (lastColor !== null) ctx.stroke();

        // Small junction lights follow the real primary road endpoints.
        if (tier === 4) {
          ctx.fillStyle = 'rgba(91, 124, 255, 0.55)';
          for (const seg of list) {
            const p = this.worldToScreen(seg.x1, seg.y1);
            if (p.x < 0 || p.x > this.width || p.y < 0 || p.y > this.height) continue;
            ctx.fillRect(p.x - 1, p.y - 1, 2, 2);
          }
        }

        // Directed arrows (culled by screen segment length)
        if (drawArrows && tier >= 2) {
          ctx.fillStyle = tier >= 4 ? 'rgba(96, 165, 250, 0.72)' : 'rgba(148, 163, 184, 0.42)';
          for (let i = 0; i < list.length; i++) {
            const seg = list[i];
            const p1 = this.worldToScreen(seg.x1, seg.y1);
            const p2 = this.worldToScreen(seg.x2, seg.y2);
            const len = Math.hypot(p2.x - p1.x, p2.y - p1.y);
            if (len < 28) continue;
            const midX = (p1.x + p2.x) * 0.5;
            const midY = (p1.y + p2.y) * 0.5;
            if (midX < 0 || midX > this.width || midY < 0 || midY > this.height) continue;
            const angle = Math.atan2(p2.y - p1.y, p2.x - p1.x);
            const sz = tier >= 4 ? 4.2 : 3.2;
            ctx.beginPath();
            ctx.moveTo(midX + Math.cos(angle) * sz, midY + Math.sin(angle) * sz);
            ctx.lineTo(midX + Math.cos(angle + 2.4) * sz, midY + Math.sin(angle + 2.4) * sz);
            ctx.lineTo(midX + Math.cos(angle - 2.4) * sz, midY + Math.sin(angle - 2.4) * sz);
            ctx.closePath();
            ctx.fill();
          }
        }
      }

      // Draw optional road vertices layer
      if (this.layers.nodes) {
        ctx.fillStyle = zoomRatio >= 2.2 ? 'rgba(148, 163, 184, 0.6)' : 'rgba(100, 116, 139, 0.35)';
        const r = zoomRatio >= 2.5 ? 2.1 : 1.3;
        for (const pn of this.projectedNodes.values()) {
          const p = this.worldToScreen(pn.x, pn.y);
          if (p.x < -5 || p.x > this.width + 5 || p.y < -5 || p.y > this.height + 5) continue;
          ctx.fillRect(p.x - r * 0.5, p.y - r * 0.5, r, r);
        }
      }

      // Draw real C++ Dijkstra routes
      if ((this.layers.routes || this.highlightedOrderId != null || this.highlightedVehicleId != null) && this.routes.length > 0) {
        this._drawRoutes(ctx, lineBoost);
      }

      // Draw snapped-node connector for hovered or selected place/customer
      const focusItem = this.selected || this.hovered;
      if (focusItem && (focusItem.type === 'place' || focusItem.type === 'customer')) {
        const snapId = focusItem.type === 'place' ? focusItem.ref.nodeId : focusItem.ref.homeNodeId;
        const snapNode = this.projectedNodes.get(String(snapId));
        if (snapNode) {
          const p1 = this.worldToScreen(focusItem.x, focusItem.y);
          const p2 = this.worldToScreen(snapNode.x, snapNode.y);
          ctx.save();
          ctx.setLineDash([4, 3]);
          ctx.strokeStyle = focusItem.type === 'customer' ? 'rgba(52, 211, 153, 0.85)' : 'rgba(245, 158, 11, 0.85)';
          ctx.lineWidth = 1.4;
          ctx.beginPath();
          ctx.moveTo(p1.x, p1.y);
          ctx.lineTo(p2.x, p2.y);
          ctx.stroke();
          ctx.setLineDash([]);
          ctx.fillStyle = '#f8fafc';
          ctx.beginPath();
          ctx.arc(p2.x, p2.y, 3.2, 0, Math.PI * 2);
          ctx.fill();
          ctx.restore();
        }
      }

      // Draw Pickup Places (274 real places from places.csv)
      if (this.layers.places || this.highlightedMarkers.some((marker) => marker.type === 'place')) {
        const pr = Math.min(5.2, Math.max(2.6, 2.2 + zoomRatio * 0.55));
        for (const pl of this.projectedPlaces) {
          const p = this.worldToScreen(pl.x, pl.y);
          if (p.x < -12 || p.x > this.width + 12 || p.y < -12 || p.y > this.height + 12) continue;
          const isHighlighted = this.highlightedMarkers.some((m) => m.type === 'place' && m.id === pl.ref.id);
          if (!this.layers.places && !isHighlighted) continue;
          const isSelected = this.selected && this.selected.type === 'place' && this.selected.ref.id === pl.ref.id;
          const isHovered = this.hovered && this.hovered.type === 'place' && this.hovered.ref.id === pl.ref.id;

          if (isHighlighted || isSelected) {
            ctx.beginPath();
            ctx.arc(p.x, p.y, pr + 6, 0, Math.PI * 2);
            ctx.fillStyle = 'rgba(175, 160, 255, 0.25)';
            ctx.fill();
            ctx.strokeStyle = '#afa0ff';
            ctx.lineWidth = 1.4;
            ctx.stroke();
          }

          ctx.beginPath();
          ctx.arc(p.x, p.y, pr + 2, 0, Math.PI * 2);
          ctx.fillStyle = 'rgba(168, 85, 247, 0.16)';
          ctx.fill();
          ctx.beginPath();
          const radius = isHovered || isSelected ? pr + 1.5 : pr;
          ctx.moveTo(p.x, p.y - radius);
          ctx.lineTo(p.x + radius, p.y);
          ctx.lineTo(p.x, p.y + radius);
          ctx.lineTo(p.x - radius, p.y);
          ctx.closePath();
          ctx.fillStyle = PLACE_COLORS[pl.ref.type] || PLACE_COLORS.default;
          ctx.fill();
          ctx.strokeStyle = '#070d18';
          ctx.lineWidth = 1;
          ctx.stroke();
        }
      }

      // Draw Customer Homes (20 real customers from customers.csv)
      if (this.layers.customers || this.highlightedMarkers.some((marker) => marker.type === 'customer')) {
        const sz = Math.min(10, Math.max(6, 5.5 + zoomRatio * 0.9));
        for (const c of this.projectedCustomers) {
          const p = this.worldToScreen(c.x, c.y);
          if (p.x < -16 || p.x > this.width + 16 || p.y < -16 || p.y > this.height + 16) continue;
          const isHighlighted = this.highlightedMarkers.some((m) => m.type === 'customer' && m.id === c.ref.id);
          if (!this.layers.customers && !isHighlighted) continue;
          const isSelected = this.selected && this.selected.type === 'customer' && this.selected.ref.id === c.ref.id;
          const isHovered = this.hovered && this.hovered.type === 'customer' && this.hovered.ref.id === c.ref.id;

          if (isHighlighted || isSelected) {
            ctx.beginPath();
            ctx.arc(p.x, p.y, sz + 5, 0, Math.PI * 2);
            ctx.fillStyle = 'rgba(255, 92, 200, 0.22)';
            ctx.fill();
            ctx.strokeStyle = '#ff5cc8';
            ctx.lineWidth = 1.5;
            ctx.stroke();
          }

          const s = isHovered || isSelected ? sz + 2 : sz;
          ctx.beginPath();
          ctx.arc(p.x, p.y, s + 2, 0, Math.PI * 2);
          ctx.fillStyle = 'rgba(255, 92, 200, 0.12)';
          ctx.fill();
          ctx.fillStyle = '#ff5cc8';
          ctx.strokeStyle = '#070d18';
          ctx.lineWidth = 1.4;
          ctx.beginPath();
          ctx.roundRect(p.x - s / 2, p.y - s / 2, s, s, 2.2);
          ctx.fill();
          ctx.stroke();

          if (this.layers.labels && zoomRatio >= 1.25) {
            ctx.font = '500 10.5px Inter, system-ui, sans-serif';
            ctx.fillStyle = '#ff9fdf';
            ctx.textAlign = 'left';
            ctx.textBaseline = 'middle';
            ctx.fillText(c.ref.name, p.x + s * 0.72 + 2, p.y);
          }
        }
      }

      // Draw Place labels only when zoomed in closely, with screen-space collision avoidance
      if (this.layers.places && this.layers.labels && zoomRatio >= 3.2) {
        ctx.font = '500 10.5px Inter, system-ui, sans-serif';
        ctx.textAlign = 'left';
        ctx.textBaseline = 'middle';
        const placedBoxes = [];
        let drawn = 0;
        for (const pl of this.projectedPlaces) {
          if (drawn > 45) break;
          const p = this.worldToScreen(pl.x, pl.y);
          if (p.x < 10 || p.x > this.width - 70 || p.y < 14 || p.y > this.height - 14) continue;
          const lx = p.x + 7;
          const ly = p.y;
          const lw = Math.min(135, ctx.measureText(pl.ref.name).width);
          const box = { x1: lx - 3, y1: ly - 7, x2: lx + lw + 3, y2: ly + 7 };
          const overlaps = placedBoxes.some(
            (b) => box.x1 < b.x2 && box.x2 > b.x1 && box.y1 < b.y2 && box.y2 > b.y1
          );
          if (overlaps) continue;
          placedBoxes.push(box);
          ctx.fillStyle = 'rgba(254, 243, 199, 0.88)';
          ctx.fillText(pl.ref.name, lx, ly);
          drawn++;
        }
      }

      // Draw Vehicles (strictly from live C++ engine)
      this._drawVehicles(ctx);

      // Draw crisp hover tooltip near cursor
      if (this.hovered && (!this.selected || this.selected.ref.id !== this.hovered.ref.id)) {
        this._drawHoverLabel(ctx, this.hovered);
      }

      // Draw scale bar in bottom-right above inspector if space
      this._drawScaleBar(ctx);

      ctx.restore();
    }

    _drawGraticule(ctx) {
      const stepDeg = 0.01;
      const topLeft = this.screenToWorld(0, 0);
      const bottomRight = this.screenToWorld(this.width, this.height);
      const minLon = Math.floor(mercXToLon(topLeft.x) / stepDeg) * stepDeg;
      const maxLon = Math.ceil(mercXToLon(bottomRight.x) / stepDeg) * stepDeg;
      const minLat = Math.floor(mercYToLat(bottomRight.y) / stepDeg) * stepDeg;
      const maxLat = Math.ceil(mercYToLat(topLeft.y) / stepDeg) * stepDeg;

      ctx.save();
      ctx.strokeStyle = 'rgba(91, 124, 255, 0.10)';
      ctx.lineWidth = 1;
      ctx.beginPath();
      for (let lon = minLon; lon <= maxLon; lon += stepDeg) {
        const p = this.worldToScreen(lonToMercX(lon), 0);
        ctx.moveTo(p.x, 0);
        ctx.lineTo(p.x, this.height);
      }
      for (let lat = minLat; lat <= maxLat; lat += stepDeg) {
        const p = this.worldToScreen(0, latToMercY(lat));
        ctx.moveTo(0, p.y);
        ctx.lineTo(this.width, p.y);
      }
      ctx.stroke();
      ctx.restore();
    }

    _isRouteHighlighted(route) {
      return (this.highlightedVehicleId != null && route.vehicleId != null && String(route.vehicleId) === String(this.highlightedVehicleId)) ||
        (this.highlightedOrderId != null && route.orderId != null && String(route.orderId) === String(this.highlightedOrderId));
    }

    _drawRoutes(ctx, lineBoost) {
      const routes = this.routes.slice().sort((a, b) => Number(this._isRouteHighlighted(a)) - Number(this._isRouteHighlighted(b)));
      for (const route of routes) {
        const ids = route.nodeIds || route.node_ids || [];
        if (ids.length < 2) continue;

        const isHighlighted = this._isRouteHighlighted(route);
        if (!this.layers.routes && !isHighlighted) continue;
        const isCompleted = route.status === 'completed';

        ctx.save();
        ctx.beginPath();
        let started = false;
        for (const rawId of ids) {
          const pn = this.projectedNodes.get(String(rawId));
          if (!pn) continue;
          const p = this.worldToScreen(pn.x, pn.y);
          if (!started) {
            ctx.moveTo(p.x, p.y);
            started = true;
          } else {
            ctx.lineTo(p.x, p.y);
          }
        }
        if (started) {
          ctx.lineCap = 'round';
          ctx.lineJoin = 'round';
          if (isCompleted) {
            ctx.strokeStyle = '#75ff9b';
            ctx.lineWidth = (isHighlighted ? 4.2 : 2.8) * lineBoost;
          } else {
            // Soft outer glow for active Dijkstra path
            ctx.shadowColor = isHighlighted ? '#a855f7' : '#35f2c0';
            ctx.shadowBlur = isHighlighted ? 10 : 6;
            if (isHighlighted) {
              const gradient = ctx.createLinearGradient(0, 0, this.width, this.height);
              gradient.addColorStop(0, '#22e6ff');
              gradient.addColorStop(1, '#a855f7');
              ctx.strokeStyle = gradient;
            } else {
              ctx.strokeStyle = '#35f2c0';
            }
            ctx.lineWidth = (isHighlighted ? 4.5 : 3.2) * lineBoost;
          }
          ctx.stroke();
          if (!isCompleted) {
            ctx.shadowBlur = 0;
            ctx.setLineDash([3, 15]);
            ctx.lineDashOffset = this.routeDashOffset || 0;
            ctx.strokeStyle = 'rgba(245, 238, 255, 0.75)';
            ctx.lineWidth = 1.4 * lineBoost;
            ctx.stroke();
          }
        }
        ctx.restore();
      }
    }

    _drawVehicles(ctx) {
      for (const v of this.vehicles) {
        if (v._x === null || v._y === null) continue;
        const p = this.worldToScreen(v._x, v._y);
        const isHl = v.id === this.highlightedVehicleId;

        ctx.save();
        if (isHl) {
          ctx.beginPath();
          ctx.arc(p.x, p.y, 15, 0, Math.PI * 2);
          ctx.fillStyle = 'rgba(34, 230, 255, 0.22)';
          ctx.fill();
        }

        ctx.beginPath();
        ctx.arc(p.x, p.y, isHl ? 8.5 : 7, 0, Math.PI * 2);
        ctx.shadowColor = '#22e6ff';
        ctx.shadowBlur = 8;
        ctx.fillStyle = '#22e6ff';
        ctx.fill();
        ctx.shadowBlur = 0;
        ctx.strokeStyle = '#070d18';
        ctx.lineWidth = 2;
        ctx.stroke();

        // A small vehicle silhouette remains legible at the default zoom.
        ctx.fillStyle = '#102033';
        ctx.fillRect(p.x - 3.5, p.y - 2.5, 5, 4);
        ctx.fillRect(p.x + 1.5, p.y - 1, 2.5, 2.5);

        ctx.font = '600 9.5px JetBrains Mono, monospace';
        ctx.fillStyle = '#f8fafc';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'bottom';
        ctx.fillText(v.id, p.x, p.y - 10);
        ctx.restore();
      }
    }

    _drawHoverLabel(ctx, item) {
      const p = this.worldToScreen(item.x, item.y);
      let label = '';
      if (item.type === 'place') label = `${item.ref.name} · ${item.ref.type}`;
      else if (item.type === 'customer') label = `${item.ref.name} (Customer #${item.ref.id})`;
      else if (item.type === 'node') label = `Node ${item.ref.id}`;
      else if (item.type === 'vehicle') label = `${item.ref.id} · ${item.ref.status}`;

      ctx.save();
      ctx.font = '500 11.5px Inter, system-ui, sans-serif';
      const tw = ctx.measureText(label).width;
      const padX = 8;
      const boxW = tw + padX * 2;
      const boxH = 24;
      let bx = p.x + 12;
      let by = p.y - 30;
      if (bx + boxW > this.width - 8) bx = p.x - boxW - 12;
      if (by < 8) by = p.y + 12;

      ctx.fillStyle = 'rgba(15, 23, 42, 0.94)';
      ctx.strokeStyle = 'rgba(148, 163, 184, 0.35)';
      ctx.lineWidth = 1;
      ctx.beginPath();
      ctx.roundRect(bx, by, boxW, boxH, 5);
      ctx.fill();
      ctx.stroke();

      ctx.fillStyle = '#f1f5f9';
      ctx.textAlign = 'left';
      ctx.textBaseline = 'middle';
      ctx.fillText(label, bx + padX, by + boxH / 2);
      ctx.restore();
    }

    _drawScaleBar(ctx) {
      const centerWorld = this.screenToWorld(this.width / 2, this.height / 2);
      const latRad = (mercYToLat(centerWorld.y) * Math.PI) / 180;
      const metersPerMercUnit = 6378137 * Math.cos(latRad);
      const metersPerPx = metersPerMercUnit / Math.max(this.scale, 1e-9);
      const targetMeters = metersPerPx * 90;

      const niceSteps = [50, 100, 200, 500, 1000, 2000, 5000];
      let chosen = niceSteps[0];
      for (const s of niceSteps) {
        if (s <= targetMeters * 1.3) chosen = s;
      }
      const pxLen = chosen / metersPerPx;
      const label = chosen >= 1000 ? `${(chosen / 1000).toFixed(chosen % 1000 === 0 ? 0 : 1)} km` : `${chosen} m`;

      const x = 12;
      const y = 52;
      ctx.save();
      ctx.strokeStyle = 'rgba(203, 213, 225, 0.7)';
      ctx.lineWidth = 1.6;
      ctx.beginPath();
      ctx.moveTo(x, y - 4);
      ctx.lineTo(x, y);
      ctx.lineTo(x + pxLen, y);
      ctx.lineTo(x + pxLen, y - 4);
      ctx.stroke();

      ctx.font = '500 10px JetBrains Mono, monospace';
      ctx.fillStyle = 'rgba(203, 213, 225, 0.85)';
      ctx.textAlign = 'left';
      ctx.textBaseline = 'middle';
      ctx.fillText(label, x + pxLen + 7, y - 1);
      ctx.restore();
    }
  }

  global.CityMapRenderer = CityMapRenderer;
})(window);
