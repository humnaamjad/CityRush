/**
 * CityRush — Orders Management Module
 * ------------------------------------------------------------
 * Renders compact & expanded order panels with search, status
 * filtering, priority filtering, and order detail drawer.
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
    return String(status || 'waiting').toLowerCase().replace(/\s+/g, '-');
  }

  class OrdersPanel {
    constructor({ onSelectOrder, onOrderAction } = {}) {
      this.onSelectOrder = onSelectOrder || (() => {});
      this.onOrderAction = onOrderAction || (() => {});
      this.orders = [];
      this.selectedOrderId = null;

      this.sideFilter = { q: '', status: 'all', priority: 'all' };
      this.fullFilter = { q: '', status: 'all', priority: 'all' };

      this._cacheElements();
      this._bindEvents();
      this.render();
    }

    _cacheElements() {
      this.sideList = document.getElementById('sideOrdersList');
      this.fullContainer = document.getElementById('fullOrdersContainer');
      this.sideCount = document.getElementById('sideTabOrdersCount');
      this.navCount = document.getElementById('navOrdersCount');

      this.sideSearch = document.getElementById('sideOrderSearch');
      this.sideStatus = document.getElementById('sideOrderStatusFilter');
      this.sidePriority = document.getElementById('sideOrderPriorityFilter');

      this.fullSearch = document.getElementById('fullOrderSearch');
      this.fullStatus = document.getElementById('fullOrderStatusFilter');
      this.fullPriority = document.getElementById('fullOrderPriorityFilter');

      this.detailCard = document.getElementById('sideOrderDetail');
      this.detailTitle = document.getElementById('orderDetailTitle');
      this.detailBody = document.getElementById('orderDetailBody');
      this.closeDetailBtn = document.getElementById('closeOrderDetailBtn');
    }

    _bindEvents() {
      if (this.sideSearch) {
        this.sideSearch.addEventListener('input', (e) => {
          this.sideFilter.q = e.target.value.trim().toLowerCase();
          this.renderSide();
        });
      }
      if (this.sideStatus) {
        this.sideStatus.addEventListener('change', (e) => {
          this.sideFilter.status = e.target.value;
          this.renderSide();
        });
      }
      if (this.sidePriority) {
        this.sidePriority.addEventListener('change', (e) => {
          this.sideFilter.priority = e.target.value;
          this.renderSide();
        });
      }

      if (this.fullSearch) {
        this.fullSearch.addEventListener('input', (e) => {
          this.fullFilter.q = e.target.value.trim().toLowerCase();
          this.renderFull();
        });
      }
      if (this.fullStatus) {
        this.fullStatus.addEventListener('change', (e) => {
          this.fullFilter.status = e.target.value;
          this.renderFull();
        });
      }
      if (this.fullPriority) {
        this.fullPriority.addEventListener('change', (e) => {
          this.fullFilter.priority = e.target.value;
          this.renderFull();
        });
      }

      if (this.closeDetailBtn) {
        this.closeDetailBtn.addEventListener('click', () => {
          this.selectedOrderId = null;
          if (this.detailCard) this.detailCard.classList.add('hidden');
          this.render();
          this.onSelectOrder(null);
        });
      }
    }

    setOrders(orders) {
      this.orders = Array.isArray(orders) ? orders : [];
      if (this.selectedOrderId && !this.orders.some((o) => o.id === this.selectedOrderId)) {
        this.selectedOrderId = null;
        if (this.detailCard) this.detailCard.classList.add('hidden');
      }
      this.render();
    }

    _filter(list, filter) {
      return list.filter((o) => {
        if (filter.status !== 'all' && o.status !== filter.status) return false;
        if (filter.priority !== 'all' && o.priority !== filter.priority) return false;
        if (filter.q) {
          const hay = `${o.id} ${o.customerId} ${o.customerName} ${o.pickupName} ${o.dropoffName} ${o.vehicleId || ''}`.toLowerCase();
          if (!hay.includes(filter.q)) return false;
        }
        return true;
      });
    }

    _cardHtml(o) {
      const sCls = statusClass(o.status);
      const pCls = String(o.priority || 'low').toLowerCase();
      const selected = o.id === this.selectedOrderId ? 'selected' : '';
      return `
        <article class="order-card ${selected}" data-order-id="${escapeHtml(o.id)}">
          <div class="order-card-top">
            <span class="order-id">${escapeHtml(o.id)}${o.isPreview ? ' <small style="color:#c4b5fd;font-weight:500;">· Preview</small>' : ''}</span>
            <span class="status-badge ${sCls}">${escapeHtml(o.status)}</span>
          </div>
          <div class="order-route-line">
            <span>From: <strong>${escapeHtml(o.pickupName)}</strong></span>
            <span>To: <strong>${escapeHtml(o.dropoffName)}</strong></span>
          </div>
          <div class="order-card-bottom">
            <span class="priority-badge ${pCls}">${escapeHtml(o.priority)} Priority</span>
            <span class="mono">${o.vehicleId ? escapeHtml(o.vehicleId) : 'Unassigned'}</span>
          </div>
        </article>`;
    }

    _emptyHtml(isFiltered) {
      if (isFiltered) {
        return `
          <div class="empty-state">
            <strong>No matching orders</strong>
            <p>Adjust your search text, status, or priority filters.</p>
          </div>`;
      }
      return `
        <div class="empty-state">
          <div class="empty-state-icon">
            <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M9 5H7a2 2 0 0 0-2 2v12a2 2 0 0 0 2 2h10a2 2 0 0 0 2-2V7a2 2 0 0 0-2-2h-2"/><rect x="9" y="3" width="6" height="4" rx="1"/></svg>
          </div>
          <strong>No orders loaded</strong>
          <p>Connect the C++ engine backend to view live circular queue &amp; priority heap orders, or toggle UI Preview in Settings.</p>
        </div>`;
    }

    _attachCardClicks(container) {
      if (!container) return;
      container.querySelectorAll('[data-order-id]').forEach((el) => {
        el.addEventListener('click', () => {
          const id = el.getAttribute('data-order-id');
          const order = this.orders.find((o) => o.id === id) || null;
          this.selectedOrderId = order ? order.id : null;
          this.render();
          this.renderDetail(order);
          this.onSelectOrder(order);
        });
      });
    }

    renderDetail(order) {
      if (!this.detailCard || !this.detailBody || !this.detailTitle) return;
      if (!order) {
        this.detailCard.classList.add('hidden');
        return;
      }
      this.detailCard.classList.remove('hidden');
      this.detailTitle.textContent = `${order.id} — ${order.status}`;
      const distText = Number.isFinite(order.distanceKm)
        ? `${order.distanceKm.toFixed(2)} km`
        : 'Pending C++ Dijkstra';
      this.detailBody.innerHTML = `
        <span>Customer</span><span>${escapeHtml(order.customerName)} (#${escapeHtml(order.customerId)})</span>
        <span>Pickup</span><span>${escapeHtml(order.pickupName)}</span>
        <span>Drop-off</span><span>${escapeHtml(order.dropoffName)}</span>
        <span>Priority</span><span>${escapeHtml(order.priority)}${Number.isFinite(order.priorityValue) ? ` (${order.priorityValue})` : ''}</span>
        <span>Vehicle</span><span class="mono">${order.vehicleId ? escapeHtml(order.vehicleId) : 'Unassigned'}</span>
        <span>Route Dist</span><span class="mono">${escapeHtml(distText)}</span>
        <span>Data Source</span><span>${order.isPreview ? 'DEMO PREVIEW' : 'C++ Engine'}</span>
        ${!order.isPreview && order.status === 'Assigned' ? `<button type="button" class="btn-tiny" data-order-action="pickup" data-id="${escapeHtml(order.id)}">Move to Pickup</button><span></span>` : ''}
        ${!order.isPreview && order.status === 'Picked Up' ? `<button type="button" class="btn-tiny" data-order-action="dropoff" data-id="${escapeHtml(order.id)}">Move to Drop-off</button><span></span>` : ''}
      `;
      this.detailBody.querySelectorAll('[data-order-action]').forEach((btn) => {
        btn.addEventListener('click', () => {
          this.onOrderAction(btn.getAttribute('data-order-action'), btn.getAttribute('data-id'));
        });
      });
    }

    renderSide() {
      if (!this.sideList) return;
      const filtered = this._filter(this.orders, this.sideFilter);
      if (filtered.length === 0) {
        this.sideList.innerHTML = this._emptyHtml(this.orders.length > 0);
        return;
      }
      this.sideList.innerHTML = filtered.map((o) => this._cardHtml(o)).join('');
      this._attachCardClicks(this.sideList);
    }

    renderFull() {
      if (!this.fullContainer) return;
      const filtered = this._filter(this.orders, this.fullFilter);
      if (filtered.length === 0) {
        this.fullContainer.innerHTML = this._emptyHtml(this.orders.length > 0);
        return;
      }
      this.fullContainer.innerHTML = filtered.map((o) => this._cardHtml(o)).join('');
      this._attachCardClicks(this.fullContainer);
    }

    render() {
      if (this.sideCount) this.sideCount.textContent = String(this.orders.length);
      if (this.navCount) this.navCount.textContent = String(this.orders.length);
      this.renderSide();
      this.renderFull();
    }
  }

  global.OrdersPanel = OrdersPanel;
})(window);
