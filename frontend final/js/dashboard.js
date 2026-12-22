/**
 * CityRush — Dashboard Views, KPIs, Charts & UI Shell Controller
 * ------------------------------------------------------------
 * Handles sidebar navigation, right-column tabs, top KPI stat cards,
 * map inspector popover, real-dataset Overview breakdowns, Delivery
 * History table, Analytics Canvas charts, Settings modal, and toasts.
 */

(function (global) {
  'use strict';

  const VIEW_TITLES = {
    overview: 'Dataset & System Overview',
    simulation: 'Live Delivery Simulation',
    orders: 'Order Management',
    fleet: 'Fleet Management',
    history: 'Delivery History',
    analytics: 'Simulation Analytics'
  };

  function escapeHtml(str) {
    return String(str ?? '')
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;');
  }

  class DashboardUI {
    constructor({ onViewChange, onSettingsAction } = {}) {
      this.onViewChange = onViewChange || (() => {});
      this.onSettingsAction = onSettingsAction || (() => {});
      this.currentView = 'simulation';
      this.dataset = null;
      this.history = [];
      this.lastOrders = [];
      this.lastVehicles = [];
      this.totalDistanceKm = null;
      this.dataMode = 'preview'; // 'preview' | 'demo' | 'live'

      this._cacheElements();
      this._bindNavigation();
      this._bindSettingsModal();
    }

    _cacheElements() {
      this.sidebar = document.getElementById('sidebar');
      this.mobileMenuBtn = document.getElementById('mobileMenuBtn');
      this.pageTitle = document.getElementById('pageTitle');
      this.navItems = document.querySelectorAll('.nav-item[data-view]');
      this.viewPanels = document.querySelectorAll('.view-panel');
      this.sideTabs = document.querySelectorAll('.side-tab[data-side-tab]');
      this.sidePanes = document.querySelectorAll('.side-tab-pane');

      this.statTotalOrders = document.getElementById('statTotalOrders');
      this.statPendingOrders = document.getElementById('statPendingOrders');
      this.statActiveDeliveries = document.getElementById('statActiveDeliveries');
      this.statCompletedDeliveries = document.getElementById('statCompletedDeliveries');
      this.statAvailableVehicles = document.getElementById('statAvailableVehicles');
      this.statTotalDistance = document.getElementById('statTotalDistance');

      this.dataModeBadge = document.getElementById('dataModeBadge');
      this.dataModeLabel = document.getElementById('dataModeLabel');
      this.sidebarDot = document.getElementById('sidebarBackendDot');
      this.sidebarTitle = document.getElementById('sidebarBackendTitle');
      this.sidebarMeta = document.getElementById('sidebarDatasetMeta');
      this.integrityBanner = document.getElementById('integrityBanner');
      this.integrityBannerText = document.getElementById('integrityBannerText');
      this.bannerPill = this.integrityBanner ? this.integrityBanner.querySelector('.banner-pill') : null;
      this.bannerToggleDemoBtn = document.getElementById('bannerToggleDemoBtn');
      this.bannerConfigApiBtn = document.getElementById('bannerConfigApiBtn');

      this.mapInspector = document.getElementById('mapInspector');
      this.inspectorKind = document.getElementById('inspectorKind');
      this.inspectorTitle = document.getElementById('inspectorTitle');
      this.inspectorBody = document.getElementById('inspectorBody');
      this.inspectorFooter = document.getElementById('inspectorFooter');
      this.inspectorCloseBtn = document.getElementById('inspectorCloseBtn');

      this.historySearch = document.getElementById('historySearch');
      this.historyBody = document.getElementById('historyTableBody');
      this.historyEmpty = document.getElementById('historyEmptyState');

      this.settingsModal = document.getElementById('settingsModal');
      this.openSettingsBtn = document.getElementById('openSettingsBtn');
      this.sidebarSettingsBtn = document.getElementById('sidebarSettingsBtn');
      this.closeSettingsBtn = document.getElementById('closeSettingsBtn');
      this.saveSettingsBtn = document.getElementById('saveSettingsBtn');
      this.backendUrlInput = document.getElementById('backendUrlInput');
      this.testConnectionBtn = document.getElementById('testConnectionBtn');
      this.modalConnStatus = document.getElementById('modalConnectionStatus');
      this.toggleDemoMode = document.getElementById('toggleDemoMode');

      this.toastContainer = document.getElementById('toastContainer');
    }

    _bindNavigation() {
      this.navItems.forEach((btn) => {
        btn.addEventListener('click', () => {
          const view = btn.getAttribute('data-view');
          this.switchView(view);
          if (this.sidebar) this.sidebar.classList.remove('open');
        });
      });

      this.sideTabs.forEach((tab) => {
        tab.addEventListener('click', () => {
          const target = tab.getAttribute('data-side-tab');
          this.sideTabs.forEach((t) => t.classList.toggle('active', t === tab));
          this.sidePanes.forEach((p) => p.classList.toggle('active', p.id === `side-pane-${target}`));
        });
      });

      if (this.mobileMenuBtn && this.sidebar) {
        this.mobileMenuBtn.addEventListener('click', () => this.sidebar.classList.toggle('open'));
      }

      if (this.historySearch) {
        this.historySearch.addEventListener('input', () => this.renderHistory());
      }

      if (this.inspectorCloseBtn && this.mapInspector) {
        this.inspectorCloseBtn.addEventListener('click', () => {
          this.mapInspector.classList.add('hidden');
          this.onSettingsAction('clearMapSelection');
        });
      }

      if (this.bannerToggleDemoBtn) {
        this.bannerToggleDemoBtn.addEventListener('click', () => {
          this.onSettingsAction('toggleDemo');
        });
      }
      if (this.bannerConfigApiBtn) {
        this.bannerConfigApiBtn.addEventListener('click', () => this.openSettings());
      }
    }

    _bindSettingsModal() {
      const open = () => this.openSettings();
      const close = () => this.closeSettings();
      if (this.openSettingsBtn) this.openSettingsBtn.addEventListener('click', open);
      if (this.sidebarSettingsBtn) this.sidebarSettingsBtn.addEventListener('click', open);
      if (this.closeSettingsBtn) this.closeSettingsBtn.addEventListener('click', close);
      if (this.saveSettingsBtn) this.saveSettingsBtn.addEventListener('click', close);
      if (this.settingsModal) {
        this.settingsModal.addEventListener('click', (e) => {
          if (e.target === this.settingsModal) close();
        });
      }
      if (this.testConnectionBtn) {
        this.testConnectionBtn.addEventListener('click', () => {
          this.onSettingsAction('connectBackend', this.backendUrlInput.value.trim());
        });
      }
      if (this.toggleDemoMode) {
        this.toggleDemoMode.addEventListener('change', (e) => {
          this.onSettingsAction('setDemo', e.target.checked);
        });
      }
    }

    openSettings() {
      if (this.settingsModal) this.settingsModal.classList.remove('hidden');
    }

    closeSettings() {
      if (this.settingsModal) this.settingsModal.classList.add('hidden');
    }

    switchView(view) {
      if (!VIEW_TITLES[view]) return;
      this.currentView = view;
      this.navItems.forEach((b) => b.classList.toggle('active', b.getAttribute('data-view') === view));
      this.viewPanels.forEach((p) => p.classList.toggle('active', p.id === `view-${view}`));
      if (this.pageTitle) this.pageTitle.textContent = VIEW_TITLES[view];
      if (view === 'analytics') this.renderAnalytics();
      if (view === 'overview') this.renderOverview();
      this.onViewChange(view);
    }

    setDataMode(mode, detailsText = '') {
      this.dataMode = mode;
      if (this.toggleDemoMode) this.toggleDemoMode.checked = mode === 'demo';

      if (this.dataModeBadge) {
        this.dataModeBadge.className = `data-mode-badge ${mode}`;
      }
      if (this.integrityBanner) {
        this.integrityBanner.className = `integrity-banner${mode === 'demo' ? ' demo-active' : mode === 'live' ? ' live-active' : ''}`;
      }

      if (mode === 'live') {
        if (this.dataModeLabel) this.dataModeLabel.textContent = 'C++ Engine Connected';
        if (this.sidebarDot) this.sidebarDot.className = 'source-dot online';
        if (this.sidebarTitle) this.sidebarTitle.textContent = 'C++ Engine Connected';
        if (this.bannerPill) { this.bannerPill.className = 'banner-pill live'; this.bannerPill.textContent = 'LIVE ENGINE'; }
        if (this.integrityBannerText) {
          this.integrityBannerText.textContent = 'Receiving live orders, fleet positions, and Dijkstra shortest-path routes from the C++ engine via Node.js/Express.';
        }
        if (this.bannerToggleDemoBtn) this.bannerToggleDemoBtn.classList.add('hidden');
        if (this.modalConnStatus) this.modalConnStatus.textContent = `Status: Connected to ${detailsText || 'backend'}`;
      } else if (mode === 'demo') {
        if (this.dataModeLabel) this.dataModeLabel.textContent = 'DEMO PREVIEW · No C++ Routes';
        if (this.sidebarDot) this.sidebarDot.className = 'source-dot demo';
        if (this.sidebarTitle) this.sidebarTitle.textContent = 'UI Preview Mode';
        if (this.bannerPill) { this.bannerPill.className = 'banner-pill demo'; this.bannerPill.textContent = 'DEMO PREVIEW'; }
        if (this.integrityBannerText) {
          this.integrityBannerText.textContent = 'Map uses real Islamabad CSVs. Order/fleet rows are temporary UI preview data — NO C++ Dijkstra routes or fake distances are generated.';
        }
        if (this.bannerToggleDemoBtn) {
          this.bannerToggleDemoBtn.classList.remove('hidden');
          this.bannerToggleDemoBtn.textContent = 'Disable UI Preview';
        }
        if (this.modalConnStatus) this.modalConnStatus.textContent = 'Status: Backend offline · Temporary UI Preview enabled';
      } else {
        if (this.dataModeLabel) this.dataModeLabel.textContent = 'Dataset Preview · Backend Offline';
        if (this.sidebarDot) this.sidebarDot.className = 'source-dot offline';
        if (this.sidebarTitle) this.sidebarTitle.textContent = 'C++ Engine Offline';
        if (this.bannerPill) { this.bannerPill.className = 'banner-pill real'; this.bannerPill.textContent = 'REAL CSV'; }
        if (this.integrityBannerText) {
          this.integrityBannerText.textContent = 'Displaying real Islamabad F-6 / F-7 road network from local CSV datasets. Live dispatch, Dijkstra routing & vehicle telemetry await the C++ engine.';
        }
        if (this.bannerToggleDemoBtn) {
          this.bannerToggleDemoBtn.classList.remove('hidden');
          this.bannerToggleDemoBtn.textContent = 'Enable UI Preview';
        }
        if (this.modalConnStatus) {
          this.modalConnStatus.textContent = detailsText
            ? `Status: Offline (${detailsText})`
            : 'Status: Offline — serving real local CSV dataset preview';
        }
      }

      const enginePill = document.getElementById('overviewEnginePill');
      if (enginePill) {
        enginePill.textContent = mode === 'live' ? 'Engine Connected' : mode === 'demo' ? 'UI Preview Active' : 'Awaiting Engine';
        enginePill.className = `banner-pill ${mode === 'live' ? 'live' : mode === 'demo' ? 'demo' : 'neutral'}`;
      }
    }

    setDataset(dataset) {
      this.dataset = dataset;
      const s = dataset.stats;
      if (this.sidebarMeta) {
        this.sidebarMeta.textContent = `${s.nodeCount.toLocaleString()} nodes · ${s.roadCount.toLocaleString()} roads · ${s.placeCount} places · ${s.customerCount} customers`;
      }
      const mapSummary = document.getElementById('mapDatasetSummary');
      if (mapSummary) {
        mapSummary.textContent = `${s.nodeCount.toLocaleString()} vertices · ${s.roadCount.toLocaleString()} directed edges · ${s.placeCount} places · ${s.customerCount} customers (${dataset.source === 'backend' ? 'Backend' : 'Real CSV'})`;
      }
      this.renderOverview();
      this.renderAnalytics();
    }

    updateStats({ orders = [], vehicles = [], history = [], totalDistanceKm = null } = {}) {
      this.lastOrders = orders;
      this.lastVehicles = vehicles;
      this.history = history;
      this.totalDistanceKm = totalDistanceKm;

      const hasData = orders.length > 0 || vehicles.length > 0 || this.dataMode === 'live';

      const pending = orders.filter((o) => o.status === 'Waiting').length;
      const active = orders.filter((o) => o.status === 'Assigned' || o.status === 'Picked Up').length;
      const completed = orders.filter((o) => o.status === 'Completed').length;
      const availVeh = vehicles.filter((v) => v.status === 'Available').length;

      if (this.statTotalOrders) this.statTotalOrders.textContent = hasData ? String(orders.length) : '—';
      if (this.statPendingOrders) this.statPendingOrders.textContent = hasData ? String(pending) : '—';
      if (this.statActiveDeliveries) this.statActiveDeliveries.textContent = hasData ? String(active) : '—';
      if (this.statCompletedDeliveries) this.statCompletedDeliveries.textContent = hasData ? String(completed) : '—';
      if (this.statAvailableVehicles) this.statAvailableVehicles.textContent = hasData ? String(availVeh) : '—';
      if (this.statTotalDistance) {
        this.statTotalDistance.textContent = Number.isFinite(totalDistanceKm)
          ? `${totalDistanceKm.toFixed(1)} km`
          : '—';
      }

      this.renderHistory();
      if (this.currentView === 'analytics') this.renderAnalytics();

      return { pending, active, completed, availVeh };
    }

    showInspector(item) {
      if (!this.mapInspector) return;
      if (!item) {
        this.mapInspector.classList.add('hidden');
        return;
      }
      this.mapInspector.classList.remove('hidden');

      if (item.type === 'place') {
        const p = item.ref;
        this.inspectorKind.textContent = `Pickup · ${p.type}`;
        this.inspectorKind.className = 'inspector-kind pickup';
        this.inspectorTitle.textContent = p.name;
        this.inspectorBody.innerHTML = `
          <span class="inspector-key">Place ID</span><span class="inspector-val">${escapeHtml(p.id)}</span>
          <span class="inspector-key">Road Node</span><span class="inspector-val">${escapeHtml(p.nodeId)}</span>
          <span class="inspector-key">Latitude</span><span class="inspector-val">${p.lat.toFixed(6)}</span>
          <span class="inspector-key">Longitude</span><span class="inspector-val">${p.lon.toFixed(6)}</span>
          <span class="inspector-key">Snap Dist</span><span class="inspector-val">${(p.nearestDistanceKm * 1000).toFixed(1)} m</span>
        `;
        this.inspectorFooter.textContent = 'Source: real places.csv (Islamabad F-6 / F-7)';
      } else if (item.type === 'customer') {
        const c = item.ref;
        this.inspectorKind.textContent = 'Customer Home';
        this.inspectorKind.className = 'inspector-kind customer';
        this.inspectorTitle.textContent = c.name;
        this.inspectorBody.innerHTML = `
          <span class="inspector-key">Customer ID</span><span class="inspector-val">${escapeHtml(c.id)}</span>
          <span class="inspector-key">Home Node</span><span class="inspector-val">${escapeHtml(c.homeNodeId)}</span>
          <span class="inspector-key">Building ID</span><span class="inspector-val">${escapeHtml(c.sourceBuildingId || '—')}</span>
          <span class="inspector-key">Latitude</span><span class="inspector-val">${c.lat.toFixed(6)}</span>
          <span class="inspector-key">Longitude</span><span class="inspector-val">${c.lon.toFixed(6)}</span>
          <span class="inspector-key">Snap Dist</span><span class="inspector-val">${(c.nearestDistanceKm * 1000).toFixed(1)} m</span>
        `;
        this.inspectorFooter.textContent = 'Source: real customers.csv (Islamabad F-6 / F-7)';
      } else if (item.type === 'node') {
        const n = item.ref;
        this.inspectorKind.textContent = 'Road Vertex';
        this.inspectorKind.className = 'inspector-kind';
        this.inspectorTitle.textContent = `Node ${n.id}`;
        this.inspectorBody.innerHTML = `
          <span class="inspector-key">Latitude</span><span class="inspector-val">${n.lat.toFixed(6)}</span>
          <span class="inspector-key">Longitude</span><span class="inspector-val">${n.lon.toFixed(6)}</span>
          <span class="inspector-key">Out-Degree</span><span class="inspector-val">${n.outDegree}</span>
          <span class="inspector-key">In-Degree</span><span class="inspector-val">${n.inDegree}</span>
        `;
        this.inspectorFooter.textContent = 'Source: real nodes.csv / roads.csv';
      } else if (item.type === 'vehicle') {
        const v = item.ref;
        this.inspectorKind.textContent = 'Vehicle (C++ Engine)';
        this.inspectorKind.className = 'inspector-kind vehicle';
        this.inspectorTitle.textContent = `${v.id} — ${v.driverName || 'Driver'}`;
        this.inspectorBody.innerHTML = `
          <span class="inspector-key">Status</span><span class="inspector-val">${escapeHtml(v.status)}</span>
          <span class="inspector-key">Type</span><span class="inspector-val">${escapeHtml(v.type || '—')}</span>
          <span class="inspector-key">Node ID</span><span class="inspector-val">${escapeHtml(v.currentNodeId || '—')}</span>
          <span class="inspector-key">Order</span><span class="inspector-val">${escapeHtml(v.assignedOrderId || 'None')}</span>
        `;
        this.inspectorFooter.textContent = 'Source: live C++ engine vehicle telemetry';
      }
    }

    renderOverview() {
      if (!this.dataset) return;
      const s = this.dataset.stats;
      const grid = document.getElementById('overviewDatasetGrid');
      if (grid) {
        grid.innerHTML = `
          <div class="mini-kpi">
            <div class="val">${s.nodeCount.toLocaleString()}</div>
            <div class="lbl">Road Vertices</div>
            <div class="sub">nodes.csv</div>
          </div>
          <div class="mini-kpi">
            <div class="val">${s.roadCount.toLocaleString()}</div>
            <div class="lbl">Directed Road Edges</div>
            <div class="sub">roads.csv · ${s.selfLoops} self-loops</div>
          </div>
          <div class="mini-kpi">
            <div class="val">${s.placeCount}</div>
            <div class="lbl">Named Pickup Places</div>
            <div class="sub">places.csv (UTF-8)</div>
          </div>
          <div class="mini-kpi">
            <div class="val">${s.customerCount}</div>
            <div class="lbl">Registered Customers</div>
            <div class="sub">customers.csv</div>
          </div>
          <div class="mini-kpi" style="grid-column: span 2;">
            <div class="val">${s.totalRoadKm.toFixed(2)} km</div>
            <div class="lbl">Total Directed Road Network Length</div>
            <div class="sub">Lat ${this.dataset.bounds.minLat.toFixed(4)}–${this.dataset.bounds.maxLat.toFixed(4)} · Lon ${this.dataset.bounds.minLon.toFixed(4)}–${this.dataset.bounds.maxLon.toFixed(4)}</div>
          </div>
        `;
      }

      this._renderBarBreakdown('overviewRoadBreakdown', s.roadTypeCounts, s.roadCount, '#22e6ff');
      this._renderBarBreakdown('overviewPlaceBreakdown', s.placeTypeCounts, s.placeCount, '#a855f7');
    }

    _renderBarBreakdown(containerId, counts, total, color) {
      const el = document.getElementById(containerId);
      if (!el || !counts) return;
      const sorted = Object.entries(counts).sort((a, b) => b[1] - a[1]);
      const maxVal = sorted.length ? sorted[0][1] : 1;
      el.innerHTML = sorted.map(([key, count]) => {
        const pct = Math.max(2, (count / maxVal) * 100);
        return `
          <div class="bar-row">
            <span class="bar-label">${escapeHtml(key.replace(/_/g, ' '))}</span>
            <div class="bar-track"><div class="bar-fill" style="width:${pct.toFixed(1)}%;background:${color};"></div></div>
            <span class="bar-val">${count.toLocaleString()}</span>
          </div>`;
      }).join('');
    }

    renderHistory() {
      if (!this.historyBody || !this.historyEmpty) return;
      const q = (this.historySearch ? this.historySearch.value : '').trim().toLowerCase();
      const filtered = this.history.filter((h) => {
        if (!q) return true;
        return `${h.orderId} ${h.vehicleId} ${h.pickupName} ${h.dropoffName}`.toLowerCase().includes(q);
      });

      if (filtered.length === 0) {
        this.historyBody.innerHTML = '';
        this.historyEmpty.classList.remove('hidden');
        this.historyEmpty.innerHTML = `
          <div class="empty-state-icon">
            <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M3 12a9 9 0 1 0 3-6.7L3 8"/><path d="M3 3v5h5"/><path d="M12 7v5l3 2"/></svg>
          </div>
          <strong>${this.history.length > 0 ? 'No matching delivery records' : 'No completed deliveries recorded yet'}</strong>
          <p>${this.history.length > 0 ? 'Try another search query.' : 'Delivery history populates exclusively from completed C++ engine deliveries (or toggle UI Preview in Settings to inspect the table layout).'}</p>
        `;
        return;
      }

      this.historyEmpty.classList.add('hidden');
      this.historyBody.innerHTML = filtered.map((h) => `
        <tr>
          <td class="mono">${escapeHtml(h.orderId)}</td>
          <td class="mono">${escapeHtml(h.vehicleId)}</td>
          <td>${escapeHtml(h.pickupName)}</td>
          <td>${escapeHtml(h.dropoffName)}</td>
          <td class="mono">${Number.isFinite(h.distanceKm) ? `${h.distanceKm.toFixed(2)} km` : 'Awaiting C++'}</td>
          <td><span class="status-badge completed">${escapeHtml(h.status)}</span></td>
          <td><span class="banner-pill ${h.dataSource === 'DEMO PREVIEW' ? 'demo' : 'live'}">${escapeHtml(h.dataSource || 'C++ ENGINE')}</span></td>
        </tr>
      `).join('');
    }

    renderAnalytics() {
      const badge = document.getElementById('analyticsSourceBadge');
      if (badge) {
        badge.textContent = this.dataMode === 'live' ? 'C++ Engine Data' : this.dataMode === 'demo' ? 'DEMO PREVIEW' : 'No Engine Data';
        badge.className = `banner-pill ${this.dataMode === 'live' ? 'live' : this.dataMode === 'demo' ? 'demo' : 'neutral'}`;
      }

      // 1. Orders Status Donut
      const ordersEmpty = document.getElementById('chartOrdersEmpty');
      if (ordersEmpty) ordersEmpty.classList.toggle('hidden', this.lastOrders.length > 0);
      this._drawDonutChart('chartOrdersDonut', [
        { label: 'Completed', value: this.lastOrders.filter((o) => o.status === 'Completed').length, color: '#75ff9b' },
        { label: 'Picked Up', value: this.lastOrders.filter((o) => o.status === 'Picked Up').length, color: '#22e6ff' },
        { label: 'Assigned', value: this.lastOrders.filter((o) => o.status === 'Assigned').length, color: '#a855f7' },
        { label: 'Waiting', value: this.lastOrders.filter((o) => o.status === 'Waiting').length, color: '#ff5cc8' }
      ]);

      // 2. Fleet Utilization Bars
      const fleetEmpty = document.getElementById('chartFleetEmpty');
      if (fleetEmpty) fleetEmpty.classList.toggle('hidden', this.lastVehicles.length > 0);
      this._drawVerticalBars('chartFleetBars', [
        { label: 'Available', value: this.lastVehicles.filter((v) => v.status === 'Available').length, color: '#75ff9b' },
        { label: 'Busy', value: this.lastVehicles.filter((v) => v.status === 'Busy').length, color: '#22e6ff' },
        { label: 'Completing', value: this.lastVehicles.filter((v) => v.status === 'Completing').length, color: '#35f2c0' }
      ]);

      // 3. Throughput Metrics
      const tp = document.getElementById('analyticsThroughputMetrics');
      if (tp) {
        const hasOrders = this.lastOrders.length > 0;
        const completed = this.lastOrders.filter((o) => o.status === 'Completed').length;
        const utilPct = this.lastVehicles.length > 0
          ? `${Math.round((this.lastVehicles.filter((v) => v.status !== 'Available').length / this.lastVehicles.length) * 100)}%`
          : '—';
        tp.innerHTML = `
          <div class="mini-kpi">
            <div class="val">${hasOrders ? completed : '—'}</div>
            <div class="lbl">Total Deliveries</div>
            <div class="sub">${this.dataMode === 'demo' ? 'DEMO PREVIEW' : 'Requires C++ engine'}</div>
          </div>
          <div class="mini-kpi">
            <div class="val">${utilPct}</div>
            <div class="lbl">Vehicle Utilization</div>
            <div class="sub">Busy + Completing share</div>
          </div>
          <div class="mini-kpi" style="grid-column: span 2;">
            <div class="val">${Number.isFinite(this.totalDistanceKm) ? `${this.totalDistanceKm.toFixed(2)} km` : '—'}</div>
            <div class="lbl">Cumulative Distance Travelled</div>
            <div class="sub">Computed strictly from C++ Dijkstra path distances (never fabricated in JS)</div>
          </div>
        `;
      }

      // 4. Real CSV Road Types Chart
      if (this.dataset) {
        const entries = Object.entries(this.dataset.stats.roadTypeCounts)
          .sort((a, b) => b[1] - a[1])
          .slice(0, 6)
          .map(([k, v], i) => ({
            label: k.replace(/_/g, ' '),
            value: v,
            color: ['#22e6ff', '#a855f7', '#5b7cff', '#ff5cc8', '#75ff9b', '#35f2c0'][i % 6]
          }));
        this._drawVerticalBars('chartRoadTypes', entries);
      }
    }

    _drawDonutChart(canvasId, segments) {
      const canvas = document.getElementById(canvasId);
      if (!canvas) return;
      const ctx = canvas.getContext('2d');
      const w = canvas.width, h = canvas.height;
      ctx.clearRect(0, 0, w, h);

      const total = segments.reduce((sum, s) => sum + s.value, 0);
      const cx = 125, cy = h / 2, rOuter = 74, rInner = 48;

      if (total === 0) {
        ctx.beginPath();
        ctx.arc(cx, cy, rOuter, 0, Math.PI * 2);
        ctx.arc(cx, cy, rInner, 0, Math.PI * 2, true);
        ctx.fillStyle = 'rgba(148, 163, 184, 0.14)';
        ctx.fill();
      } else {
        let angle = -Math.PI / 2;
        for (const seg of segments) {
          if (seg.value <= 0) continue;
          const slice = (seg.value / total) * Math.PI * 2;
          ctx.beginPath();
          ctx.arc(cx, cy, rOuter, angle, angle + slice);
          ctx.arc(cx, cy, rInner, angle + slice, angle, true);
          ctx.closePath();
          ctx.fillStyle = seg.color;
          ctx.fill();
          angle += slice;
        }
      }

      ctx.fillStyle = '#f1f5f9';
      ctx.font = '700 22px JetBrains Mono, monospace';
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.fillText(String(total), cx, cy - 6);
      ctx.fillStyle = '#94a3b8';
      ctx.font = '500 11px Inter, sans-serif';
      ctx.fillText('Orders', cx, cy + 14);

      // Legend on right
      let ly = 56;
      for (const seg of segments) {
        ctx.fillStyle = seg.color;
        ctx.beginPath();
        ctx.roundRect(236, ly - 5, 10, 10, 3);
        ctx.fill();
        ctx.fillStyle = '#cbd5e1';
        ctx.font = '500 12px Inter, sans-serif';
        ctx.textAlign = 'left';
        ctx.fillText(seg.label, 254, ly + 1);
        ctx.fillStyle = '#f1f5f9';
        ctx.font = '600 12px JetBrains Mono, monospace';
        ctx.textAlign = 'right';
        ctx.fillText(String(seg.value), w - 24, ly + 1);
        ly += 30;
      }
    }

    _drawVerticalBars(canvasId, items) {
      const canvas = document.getElementById(canvasId);
      if (!canvas) return;
      const ctx = canvas.getContext('2d');
      const w = canvas.width, h = canvas.height;
      ctx.clearRect(0, 0, w, h);
      if (!items.length) return;

      const padL = 36, padR = 16, padT = 24, padB = 42;
      const chartW = w - padL - padR;
      const chartH = h - padT - padB;
      const maxVal = Math.max(1, ...items.map((i) => i.value));

      // Grid lines
      ctx.strokeStyle = 'rgba(148, 163, 184, 0.12)';
      ctx.lineWidth = 1;
      for (let g = 0; g <= 3; g++) {
        const y = padT + (chartH * g) / 3;
        ctx.beginPath();
        ctx.moveTo(padL, y);
        ctx.lineTo(w - padR, y);
        ctx.stroke();
      }

      const slotW = chartW / items.length;
      const barW = Math.min(48, slotW * 0.56);

      items.forEach((item, idx) => {
        const x = padL + slotW * idx + (slotW - barW) / 2;
        const bh = (item.value / maxVal) * chartH;
        const y = padT + chartH - bh;

        const gradient = ctx.createLinearGradient(0, y, 0, y + Math.max(2, bh));
        gradient.addColorStop(0, item.color);
        gradient.addColorStop(1, item.color + '88');
        ctx.fillStyle = gradient;
        ctx.beginPath();
        ctx.roundRect(x, y, barW, Math.max(2, bh), [5, 5, 0, 0]);
        ctx.fill();

        ctx.fillStyle = '#e2e8f0';
        ctx.font = '600 11px JetBrains Mono, monospace';
        ctx.textAlign = 'center';
        ctx.fillText(item.value.toLocaleString(), x + barW / 2, y - 6);

        ctx.fillStyle = '#94a3b8';
        ctx.font = '500 10.5px Inter, sans-serif';
        const shortLbl = item.label.length > 13 ? `${item.label.slice(0, 12)}…` : item.label;
        ctx.fillText(shortLbl, x + barW / 2, h - 18);
      });
    }

    toast(message, type = 'info') {
      if (!this.toastContainer) return;
      const el = document.createElement('div');
      el.className = `toast ${type}`;
      el.textContent = message;
      this.toastContainer.appendChild(el);
      setTimeout(() => {
        el.style.opacity = '0';
        el.style.transition = 'opacity 220ms ease';
        setTimeout(() => el.remove(), 240);
      }, 3600);
    }
  }

  global.DashboardUI = DashboardUI;
})(window);
