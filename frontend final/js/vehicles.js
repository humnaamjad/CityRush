/**
 * CityRush — Fleet Management Module
 * ------------------------------------------------------------
 * Visualizes vehicles tracked by the C++ engine's singly linked
 * list. Selecting a vehicle highlights it and its assigned route
 * on the interactive map.
 */

(function (global) {
  'use strict';

  function escapeHtml(str) {
    return String(str ?? '')
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;');
  }

  function statusClass(status) {
    return String(status || 'available').toLowerCase().replace(/\s+/g, '-');
  }

  class FleetPanel {
    constructor({ onSelectVehicle, onRemoveVehicle } = {}) {
      this.onSelectVehicle = onSelectVehicle || (() => {});
      this.onRemoveVehicle = onRemoveVehicle || (() => {});
      this.vehicles = [];
      this.selectedVehicleId = null;
      this.statusFilter = 'all';

      this._cacheElements();
      this._bindEvents();
      this.render();
    }

    _cacheElements() {
      this.sideList = document.getElementById('sideFleetList');
      this.fullContainer = document.getElementById('fullFleetContainer');
      this.sideCount = document.getElementById('sideTabFleetCount');
      this.navCount = document.getElementById('navFleetCount');
      this.filterSelect = document.getElementById('fleetStatusFilter');
    }

    _bindEvents() {
      if (this.filterSelect) {
        this.filterSelect.addEventListener('change', (e) => {
          this.statusFilter = e.target.value;
          this.renderFull();
        });
      }
    }

    setVehicles(vehicles) {
      this.vehicles = Array.isArray(vehicles) ? vehicles : [];
      if (this.selectedVehicleId && !this.vehicles.some((v) => v.id === this.selectedVehicleId)) {
        this.selectedVehicleId = null;
      }
      this.render();
    }

    _cardHtml(v) {
      const sCls = statusClass(v.status);
      const selected = v.id === this.selectedVehicleId ? 'selected' : '';
      return `
        <article class="vehicle-card ${selected}" data-vehicle-id="${escapeHtml(v.id)}">
          <div class="vehicle-card-top">
            <div class="vehicle-title">
              <span class="vehicle-id">${escapeHtml(v.id)}</span>
              <span class="vehicle-type">${escapeHtml(v.type || 'Vehicle')}</span>
            </div>
            <span class="status-badge ${sCls}">${escapeHtml(v.status)}</span>
          </div>
          <div class="vehicle-meta-grid">
            <span>Driver</span><span>${escapeHtml(v.driverName || '—')}</span>
            <span>Location</span><span>${escapeHtml(v.currentLocation || (v.currentNodeId ? `Node ${v.currentNodeId}` : 'Awaiting GPS/node'))}</span>
            <span>Order</span><span class="mono">${v.assignedOrderId ? escapeHtml(v.assignedOrderId) : 'None'}</span>
            ${!v.isPreview && v.status === 'Available' ? `<span>Action</span><button type="button" class="btn-tiny" data-remove-vehicle="${escapeHtml(v.id)}">Remove</button>` : ''}
          </div>
        </article>`;
    }

    _emptyHtml(filtered) {
      if (filtered) {
        return `
          <div class="empty-state">
            <strong>No vehicles match this status</strong>
            <p>Change the status filter to see other fleet units.</p>
          </div>`;
      }
      return `
        <div class="empty-state">
          <div class="empty-state-icon">
            <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M14 18V6a2 2 0 0 0-2-2H4a2 2 0 0 0-2 2v11a1 1 0 0 0 1 1h2"/><path d="M15 18H9"/><path d="M19 18h2a1 1 0 0 0 1-1v-3.65a1 1 0 0 0-.22-.624l-3.48-4.35A1 1 0 0 0 17.52 8H14"/><circle cx="7" cy="18" r="2"/><circle cx="17" cy="18" r="2"/></svg>
          </div>
          <strong>No fleet telemetry</strong>
          <p>Vehicle cards populate from the C++ engine's singly linked list once connected, or toggle UI Preview in Settings.</p>
        </div>`;
    }

    _attachCardClicks(container) {
      if (!container) return;
      container.querySelectorAll('[data-remove-vehicle]').forEach((btn) => {
        btn.addEventListener('click', (e) => {
          e.stopPropagation();
          this.onRemoveVehicle(btn.getAttribute('data-remove-vehicle'));
        });
      });
      container.querySelectorAll('[data-vehicle-id]').forEach((el) => {
        el.addEventListener('click', () => {
          const id = el.getAttribute('data-vehicle-id');
          this.selectedVehicleId = this.selectedVehicleId === id ? null : id;
          const veh = this.vehicles.find((v) => v.id === this.selectedVehicleId) || null;
          this.render();
          this.onSelectVehicle(veh);
        });
      });
    }

    renderSide() {
      if (!this.sideList) return;
      if (this.vehicles.length === 0) {
        this.sideList.innerHTML = this._emptyHtml(false);
        return;
      }
      this.sideList.innerHTML = this.vehicles.map((v) => this._cardHtml(v)).join('');
      this._attachCardClicks(this.sideList);
    }

    renderFull() {
      if (!this.fullContainer) return;
      const list = this.statusFilter === 'all'
        ? this.vehicles
        : this.vehicles.filter((v) => v.status === this.statusFilter);
      if (list.length === 0) {
        this.fullContainer.innerHTML = this._emptyHtml(this.vehicles.length > 0);
        return;
      }
      this.fullContainer.innerHTML = list.map((v) => this._cardHtml(v)).join('');
      this._attachCardClicks(this.fullContainer);
    }

    render() {
      if (this.sideCount) this.sideCount.textContent = String(this.vehicles.length);
      if (this.navCount) this.navCount.textContent = String(this.vehicles.length);
      this.renderSide();
      this.renderFull();
    }
  }

  global.FleetPanel = FleetPanel;
})(window);
