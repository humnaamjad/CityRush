/**
 * CityRush — Simulation State Controller & Live Activity Log
 * ------------------------------------------------------------
 * Manages simulation lifecycle state (Idle / Running / Paused),
 * elapsed timer, control button states, and event log feed.
 *
 * Strictly delegates actual delivery execution to the C++ engine
 * via CityRushAPI. Does NOT simulate fake deliveries or Dijkstra.
 */

(function (global) {
  'use strict';

  const EVENT_ICONS = {
    info: '●',
    route: '↗',
    success: '✓',
    warning: '!',
    error: '×'
  };

  function formatElapsed(ms) {
    const totalSec = Math.max(0, Math.floor(ms / 1000));
    const hrs = Math.floor(totalSec / 3600);
    const mins = Math.floor((totalSec % 3600) / 60);
    const secs = totalSec % 60;
    return [hrs, mins, secs].map((v) => String(v).padStart(2, '0')).join(':');
  }

  function escapeHtml(str) {
    return String(str ?? '')
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;');
  }

  class SimulationController {
    constructor({ api, onToast, onStateChange, onAfterAction } = {}) {
      this.api = api;
      this.onToast = onToast || (() => {});
      this.onStateChange = onStateChange || (() => {});
      this.onAfterAction = onAfterAction || (() => {});

      this.status = 'Idle'; // 'Idle' | 'Running' | 'Paused'
      this.elapsedMs = 0;
      this.timerId = null;
      this.lastTickTs = 0;
      this.events = [];
      this.demoMode = false;

      this._cacheElements();
      this._bindControls();
      this.renderStatus();
      this.renderEvents();
    }

    _cacheElements() {
      this.btnStart = document.getElementById('btnSimStart');
      this.btnPause = document.getElementById('btnSimPause');
      this.btnResume = document.getElementById('btnSimResume');
      this.btnReset = document.getElementById('btnSimReset');
      this.clearEventsBtn = document.getElementById('clearEventsBtn');

      this.headerStatus = document.getElementById('headerSimStatus');
      this.headerStatusText = document.getElementById('headerSimStatusText');
      this.headerElapsed = document.getElementById('headerElapsedTime');
      this.navSimDot = document.getElementById('navSimDot');

      this.ctrlStatus = document.getElementById('ctrlSimStatus');
      this.ctrlElapsed = document.getElementById('ctrlSimElapsed');
      this.ctrlActive = document.getElementById('ctrlSimActive');
      this.ctrlCompleted = document.getElementById('ctrlSimCompleted');

      this.eventList = document.getElementById('sideEventList');
      this.eventCountBadge = document.getElementById('sideTabEventsCount');
    }

    _bindControls() {
      if (this.btnStart) this.btnStart.addEventListener('click', () => this.start());
      if (this.btnPause) this.btnPause.addEventListener('click', () => this.pause());
      if (this.btnResume) this.btnResume.addEventListener('click', () => this.resume());
      if (this.btnReset) this.btnReset.addEventListener('click', () => this.reset());
      if (this.clearEventsBtn) {
        this.clearEventsBtn.addEventListener('click', () => {
          this.events = [];
          this.renderEvents();
        });
      }
    }

    setDemoMode(enabled) {
      this.demoMode = Boolean(enabled);
    }

    async start() {
      if (this.api && this.api.isConnected()) {
        try {
          const res = await this.api.startSimulation();
          this.status = res.status || 'Running';
          if (Number.isFinite(res.elapsed_ms)) this.elapsedMs = res.elapsed_ms;
          this._startClock();
          this.addEvent({ type: 'success', description: 'C++ simulation engine started.', refId: 'ENGINE' });
          this.onToast('C++ simulation engine started.', 'success');
          this.onAfterAction('start');
        } catch (err) {
          this.addEvent({ type: 'error', description: `Start failed: ${err.message}`, refId: 'API' });
          this.onToast(`Failed to start simulation: ${err.message}`, 'error');
        }
      } else {
        // Do NOT pretend the C++ engine is running when disconnected.
        this.addEvent({
          type: 'warning',
          description: 'Cannot start C++ simulation: backend offline. Connect Node.js/Express bridge in Settings.',
          refId: 'OFFLINE'
        });
        this.onToast('C++ engine backend is not connected. Open Settings to configure the API URL.', 'warning');
      }
      this.renderStatus();
      this.onStateChange(this.getSnapshot());
    }

    async pause() {
      if (this.api && this.api.isConnected()) {
        try {
          await this.api.pauseSimulation();
          this.status = 'Paused';
          this._stopClock();
          this.addEvent({ type: 'warning', description: 'C++ simulation paused.', refId: 'ENGINE' });
          this.onAfterAction('pause');
        } catch (err) {
          this.onToast(`Pause failed: ${err.message}`, 'error');
        }
      } else if (this.status === 'Running') {
        this.status = 'Paused';
        this._stopClock();
      }
      this.renderStatus();
      this.onStateChange(this.getSnapshot());
    }

    async resume() {
      if (this.api && this.api.isConnected()) {
        try {
          await this.api.resumeSimulation();
          this.status = 'Running';
          this._startClock();
          this.addEvent({ type: 'info', description: 'C++ simulation resumed.', refId: 'ENGINE' });
          this.onAfterAction('resume');
        } catch (err) {
          this.onToast(`Resume failed: ${err.message}`, 'error');
        }
      }
      this.renderStatus();
      this.onStateChange(this.getSnapshot());
    }

    async reset() {
      if (this.api && this.api.isConnected()) {
        try {
          await this.api.resetSimulation();
          this.events = [];
          this.addEvent({ type: 'info', description: 'C++ simulation reset to Idle.', refId: 'ENGINE' });
          this.onToast('C++ simulation reset.', 'info');
          this.onAfterAction('reset');
        } catch (err) {
          this.onToast(`Reset failed: ${err.message}`, 'error');
        }
      }
      this.status = 'Idle';
      this.elapsedMs = 0;
      this._stopClock();
      this.renderStatus();
      this.onStateChange(this.getSnapshot());
    }

    syncFromBackend(simInfo) {
      if (!simInfo || !simInfo.status) return;
      this.status = simInfo.status;
      if (Number.isFinite(simInfo.elapsed_ms)) this.elapsedMs = simInfo.elapsed_ms;
      if (this.status === 'Running') {
        this._startClock();
      } else {
        this._stopClock();
      }
      this.renderStatus();
    }

    setReadoutCounts({ active = 0, completed = 0 } = {}) {
      if (this.ctrlActive) this.ctrlActive.textContent = String(active);
      if (this.ctrlCompleted) this.ctrlCompleted.textContent = String(completed);
    }

    setEvents(events) {
      this.events = Array.isArray(events) ? events.slice(0, 120) : [];
      this.renderEvents();
    }

    addEvent({ type = 'info', description = '', refId = '', time = null } = {}) {
      const ts = time || new Date().toTimeString().slice(0, 8);
      this.events.unshift({ time: ts, type, description, refId });
      if (this.events.length > 150) this.events.length = 150;
      this.renderEvents();
    }

    _startClock() {
      this._stopClock();
      this.lastTickTs = performance.now();
      this.timerId = setInterval(() => {
        const now = performance.now();
        this.elapsedMs += now - this.lastTickTs;
        this.lastTickTs = now;
        const formatted = formatElapsed(this.elapsedMs);
        if (this.headerElapsed) this.headerElapsed.textContent = formatted;
        if (this.ctrlElapsed) this.ctrlElapsed.textContent = formatted;
      }, 250);
    }

    _stopClock() {
      if (this.timerId) {
        clearInterval(this.timerId);
        this.timerId = null;
      }
    }

    renderStatus() {
      const lower = this.status.toLowerCase();
      const formatted = formatElapsed(this.elapsedMs);

      if (this.headerStatus) {
        this.headerStatus.classList.remove('idle', 'running', 'paused');
        this.headerStatus.classList.add(lower);
      }
      if (this.headerStatusText) this.headerStatusText.textContent = this.status;
      if (this.ctrlStatus) this.ctrlStatus.textContent = this.status;
      if (this.headerElapsed) this.headerElapsed.textContent = formatted;
      if (this.ctrlElapsed) this.ctrlElapsed.textContent = formatted;
      if (this.navSimDot) {
        this.navSimDot.classList.remove('running', 'paused');
        if (lower === 'running') this.navSimDot.classList.add('running');
        if (lower === 'paused') this.navSimDot.classList.add('paused');
      }

      if (this.btnStart) this.btnStart.disabled = this.status === 'Running' || this.status === 'Paused';
      if (this.btnPause) this.btnPause.disabled = this.status !== 'Running';
      if (this.btnResume) this.btnResume.disabled = this.status !== 'Paused';
      if (this.btnReset) this.btnReset.disabled = this.status === 'Idle' && this.elapsedMs === 0;
    }

    renderEvents() {
      if (this.eventCountBadge) this.eventCountBadge.textContent = String(this.events.length);
      if (!this.eventList) return;

      if (this.events.length === 0) {
        this.eventList.innerHTML = `
          <div class="empty-state">
            <div class="empty-state-icon">
              <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M22 12h-4l-3 9L9 3l-3 9H2"/></svg>
            </div>
            <strong>No simulation events yet</strong>
            <p>Live events from the C++ engine (orders queued, vehicles assigned, Dijkstra routes calculated, deliveries completed) appear here.</p>
          </div>`;
        return;
      }

      this.eventList.innerHTML = this.events.map((evt) => {
        const icon = EVENT_ICONS[evt.type] || EVENT_ICONS.info;
        return `
          <div class="event-item">
            <div class="event-icon ${escapeHtml(evt.type)}">${icon}</div>
            <div class="event-content">
              <div class="event-desc">${escapeHtml(evt.description)}</div>
              <div class="event-meta">
                <span>${escapeHtml(evt.time)}</span>
                ${evt.refId ? `<span class="event-ref">${escapeHtml(evt.refId)}</span>` : ''}
              </div>
            </div>
          </div>`;
      }).join('');
    }

    getSnapshot() {
      return { status: this.status, elapsedMs: this.elapsedMs };
    }
  }

  global.SimulationController = SimulationController;
})(window);
