document.addEventListener('DOMContentLoaded', () => {
  const { escHtml, fmtDate, fmtNum } = DsaVisualizer;

  const TAB_META = {
    inventory: {
      bold: 'Kho Vật Tư',
      light: 'Trong RAM',
      sub: 'Chọn một vật tư bên trái để xem chi tiết lô FEFO và đối chiếu HashTable vs BinarySearch.',
    },
    inbound: {
      bold: 'Nhập Kho',
      light: '& Stack Undo',
      sub: 'Nhập lô mới vào BatchMinHeap + ExpiryIndex và hoàn tác tức thì O(1) qua Stack LIFO.',
    },
    orders: {
      bold: 'Đơn Xuất',
      light: 'Điều Phối FEFO',
      sub: 'Duyệt FIFO từ CancellableQueue và tự động trừ lô hết hạn sớm nhất bằng FefoDispatcher.',
    },
    alerts: {
      bold: 'Cảnh Báo',
      light: 'Hạn Dùng MC2',
      sub: 'Truy vấn đoạn [from..to] trên ExpiryIndex và danh sách ưu tiên nhập bổ sung.',
    },
    viz: {
      bold: 'Cấu Trúc DSA',
      light: '& Benchmark',
      sub: 'Quan sát trực tiếp MinHeap, CancellableQueue, Load Factor HashTable và số đo 10k vs 100k.',
    },
  };

  const state = {
    items: [],
    sort: 'id',
    prefixQuery: '',
    selectedItemId: null,
    viz: null,
    selectedHeapItemId: null,
    benchmarkRows: [],
  };

  let toastTimer = null;
  function showToast(msg, type = 'info') {
    const el = document.getElementById('toast');
    el.textContent = msg;
    el.className = `toast ${type}`;
    el.hidden = false;
    if (toastTimer) clearTimeout(toastTimer);
    toastTimer = setTimeout(() => {
      el.hidden = true;
    }, 4200);
  }

  function showFormErrors(summaryId, fieldPairs) {
    const summary = document.getElementById(summaryId);
    fieldPairs.forEach((f) => {
      const inp = document.getElementById(f.inputId);
      const err = document.getElementById(f.errorId);
      if (inp) inp.setAttribute('aria-invalid', f.msg ? 'true' : 'false');
      if (err) err.textContent = f.msg || '';
    });

    const active = fieldPairs.filter((f) => f.msg);
    if (active.length === 0) {
      summary.hidden = true;
      summary.innerHTML = '';
      return false;
    }
    summary.innerHTML = `
      <strong>Vui lòng kiểm tra lại dữ liệu:</strong>
      <ul>${active.map((f) => `<li><a href="#${f.inputId}">${escHtml(f.msg)}</a></li>`).join('')}</ul>
    `;
    summary.hidden = false;
    summary.focus();
    return true;
  }

  // Dark Rail Tab Switching + Dynamic Mixed-Weight Header
  const tabBtns = Array.from(document.querySelectorAll('.tab-btn'));
  function activateTab(tabName) {
    tabBtns.forEach((btn) => {
      const active = btn.dataset.tab === tabName;
      btn.setAttribute('aria-selected', active ? 'true' : 'false');
      btn.tabIndex = active ? 0 : -1;
      const panel = document.getElementById(`panel-${btn.dataset.tab}`);
      if (panel) panel.hidden = !active;
    });

    const meta = TAB_META[tabName] || TAB_META.inventory;
    document.getElementById('ws-title-bold').textContent = meta.bold;
    document.getElementById('ws-title-light').textContent = meta.light;
    document.getElementById('ws-subtitle').textContent = meta.sub;

    if (tabName === 'viz') refreshViz();
    if (tabName === 'alerts') refreshAlerts();
  }

  tabBtns.forEach((btn, idx) => {
    btn.addEventListener('click', () => activateTab(btn.dataset.tab));
    btn.addEventListener('keydown', (e) => {
      if (e.key === 'ArrowRight' || e.key === 'ArrowDown' || e.key === 'ArrowLeft' || e.key === 'ArrowUp') {
        e.preventDefault();
        const step = e.key === 'ArrowRight' || e.key === 'ArrowDown' ? 1 : -1;
        const nextIdx = (idx + step + tabBtns.length) % tabBtns.length;
        tabBtns[nextIdx].focus();
        activateTab(tabBtns[nextIdx].dataset.tab);
      }
    });
  });

  document.getElementById('btn-back-inventory').addEventListener('click', () => activateTab('inventory'));
  document.getElementById('btn-open-viz').addEventListener('click', () => activateTab('viz'));

  // Collapsible Add Item Card
  const addItemCard = document.getElementById('add-item-card');
  document.getElementById('btn-toggle-add-item').addEventListener('click', () => {
    activateTab('inventory');
    addItemCard.hidden = !addItemCard.hidden;
    if (!addItemCard.hidden) {
      document.getElementById('new-item-name').focus();
    }
  });
  document.getElementById('btn-close-add-item').addEventListener('click', () => {
    addItemCard.hidden = true;
  });

  function syncItemSelects(items) {
    const inSel = document.getElementById('in-itemid');
    const vizSel = document.getElementById('viz-item-select');
    const prevIn = inSel.value;
    const prevViz = state.selectedHeapItemId || vizSel.value;

    const opts = items
      .map((it) => `<option value="${it.itemid}">#${it.itemid} — ${escHtml(it.itemname)} (Tồn: ${it.totalcount})</option>`)
      .join('');
    inSel.innerHTML = opts;
    vizSel.innerHTML = opts;

    if (prevIn && items.some((x) => String(x.itemid) === String(prevIn))) inSel.value = prevIn;
    if (prevViz && items.some((x) => String(x.itemid) === String(prevViz))) {
      vizSel.value = prevViz;
      state.selectedHeapItemId = Number(prevViz);
    } else if (items.length > 0) {
      state.selectedHeapItemId = items[0].itemid;
      vizSel.value = String(items[0].itemid);
    }

    document.querySelectorAll('.order-line-item-select').forEach((sel) => {
      const cur = sel.value;
      sel.innerHTML = opts;
      if (cur && items.some((x) => String(x.itemid) === String(cur))) sel.value = cur;
    });
  }

  function highlightSelectedRow() {
    document.querySelectorAll('#items-tbody tr[data-id]').forEach((tr) => {
      tr.classList.toggle('row-selected', Number(tr.dataset.id) === Number(state.selectedItemId));
    });
  }

  function renderItemsTable(items) {
    const tbody = document.getElementById('items-tbody');
    if (!items || items.length === 0) {
      tbody.innerHTML = '<tr><td colspan="7" class="empty-state">Không tìm thấy vật tư phù hợp.</td></tr>';
      return;
    }
    tbody.innerHTML = items
      .map((it) => {
        const selected = Number(state.selectedItemId) === Number(it.itemid);
        const badge = it.isLowStock
          ? '<span class="badge badge-warn">&#9650; Thiếu hàng</span>'
          : '<span class="badge badge-ok">&#10003; Đủ tồn</span>';
        return `
          <tr class="clickable-row ${selected ? 'row-selected' : ''}" data-id="${it.itemid}" tabindex="0" aria-label="Xem chi tiết vật tư ${it.itemid} ${escHtml(it.itemname)}">
            <td class="mono">#${it.itemid}</td>
            <td><strong>${escHtml(it.itemname)}</strong></td>
            <td>${escHtml(it.category)}</td>
            <td class="text-right mono">${fmtNum(it.price)}</td>
            <td class="text-right mono"><strong>${fmtNum(it.totalcount)}</strong></td>
            <td class="text-right mono">${fmtNum(it.remindthreshold)}</td>
            <td>${badge}</td>
          </tr>`;
      })
      .join('');

    tbody.querySelectorAll('tr[data-id]').forEach((tr) => {
      const id = Number(tr.dataset.id);
      tr.addEventListener('click', () => runLookup(id));
      tr.addEventListener('keydown', (e) => {
        if (e.key === 'Enter' || e.key === ' ') {
          e.preventDefault();
          runLookup(id);
        }
      });
    });
  }

  async function refreshItems() {
    const q = state.prefixQuery.trim();
    const res = q ? await ApiClient.prefixItems(q) : await ApiClient.getItems(state.sort);
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    if (!q) {
      state.items = res.data.items || [];
      if (state.selectedItemId === null && state.items.length > 0) {
        state.selectedItemId = state.items[0].itemid;
      }
      syncItemSelects(state.items);
    }
    renderItemsTable(res.data.items || []);
  }

  // Screen-3 Style Item Inspector Card
  async function runLookup(itemId) {
    state.selectedItemId = itemId;
    highlightSelectedRow();
    document.getElementById('lookup-id').value = String(itemId);
    const box = document.getElementById('lookup-result');
    const res = await ApiClient.getItem(itemId);
    if (!res.ok) {
      box.innerHTML = `<div class="error-summary" role="alert">${escHtml(res.error)}</div>`;
      return;
    }

    const { item, batches, lookup } = res.data;
    box.innerHTML = `
      <div>
        <div style="display:flex; justify-content:space-between; align-items:flex-start; gap:8px;">
          <div>
            <div class="mono" style="font-size:0.76rem; color:var(--ink-muted);">#${item.itemid} &middot; ${escHtml(item.category)}</div>
            <h4 style="font-size:1.15rem; margin-top:2px;">${escHtml(item.itemname)}</h4>
          </div>
          <span class="badge ${item.isLowStock ? 'badge-warn' : 'badge-ok'}">
            ${item.isLowStock ? 'Cần nhập' : 'Ổn định'}
          </span>
        </div>

        <div class="inspector-specs">
          <span class="spec-chip">
            <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" aria-hidden="true"><path d="M21 16V8a2 2 0 0 0-1-1.73l-7-4a2 2 0 0 0-2 0l-7 4A2 2 0 0 0 3 8v8a2 2 0 0 0 1 1.73l7 4a2 2 0 0 0 2 0l7-4A2 2 0 0 0 21 16z" /></svg>
            Tồn <strong>${item.totalcount}</strong> ${escHtml(item.unit)}
          </span>
          <span class="spec-chip">
            <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" aria-hidden="true"><circle cx="12" cy="12" r="9" /><line x1="12" y1="8" x2="12" y2="12" /><line x1="12" y1="16" x2="12.01" y2="16" /></svg>
            Ngưỡng <strong>${item.remindthreshold}</strong>
          </span>
          <span class="spec-chip">
            Giá <strong>${fmtNum(item.price)}</strong>đ
          </span>
        </div>

        <div class="lookup-metrics">
          <div class="metric-pill">
            <strong>HashTable::find</strong>
            <span>${lookup.hashFound ? 'Tìm thấy' : 'Trống'} &bull; O(1)</span>
          </div>
          <div class="metric-pill">
            <strong>BinarySearch</strong>
            <span>idx = ${lookup.binaryIndex} &bull; O(log n)</span>
          </div>
        </div>

        <div class="table-wrap" style="max-height:170px; margin-bottom:12px;">
          <table>
            <thead>
              <tr><th>Lô</th><th>Kệ</th><th>Hạn dùng</th><th class="text-right">Còn / Gốc</th></tr>
            </thead>
            <tbody>
              ${
                batches.length === 0
                  ? '<tr><td colspan="4" class="empty-state">Chưa có lô hàng.</td></tr>'
                  : batches
                      .map(
                        (b) => `
                    <tr>
                      <td class="mono">#${b.batchid}</td>
                      <td class="mono">${escHtml(b.slot)}</td>
                      <td class="mono">${fmtDate(b.expirydate)}</td>
                      <td class="text-right mono">${b.allowcount}/${b.initialcount}</td>
                    </tr>`
                      )
                      .join('')
              }
            </tbody>
          </table>
        </div>

        <button type="button" class="btn btn-primary btn-block" id="btn-inspector-heap">Xem Cây MinHeap FEFO (#${item.itemid})</button>
      </div>`;

    document.getElementById('btn-inspector-heap').addEventListener('click', () => {
      state.selectedHeapItemId = item.itemid;
      document.getElementById('viz-item-select').value = String(item.itemid);
      activateTab('viz');
    });
  }

  async function refreshUndoStack() {
    const res = await ApiClient.getUndoStack();
    const container = document.getElementById('undo-stack-view');
    const undoBtn = document.getElementById('btn-undo-inbound');
    if (!res.ok) return;
    const actions = res.data.actions || [];
    undoBtn.disabled = actions.length === 0;

    if (actions.length === 0) {
      container.innerHTML = '<div class="empty-state">Stack Undo đang trống. Nhập một lô hàng mới để ghi lịch sử lên đỉnh Stack.</div>';
      return;
    }

    container.innerHTML = `<div class="stack-list">${actions
      .map((act, i) => {
        const b = act.batch;
        return `
          <div class="stack-frame ${i === 0 ? 'top' : ''}">
            <div>
              <div class="mono"><strong>${i === 0 ? '[TOP] ' : ''}Lô #${b.batchid}</strong> &rarr; VT #${b.itemid} (Kệ ${escHtml(b.slot)})</div>
              <div class="card-sub">HSD: ${fmtDate(b.expirydate)} &bull; Số lượng: +${b.initialcount}</div>
            </div>
            <span class="badge ${i === 0 ? 'badge-ok' : 'badge-info'}">${i === 0 ? 'Hoàn tác ngay' : `Tầng ${actions.length - i}`}</span>
          </div>`;
      })
      .join('')}</div>`;
  }

  async function refreshOrders() {
    const res = await ApiClient.getOrders();
    if (!res.ok) return;
    const { pendingQueue, processedOrders, outOrders } = res.data;

    const cqBadge = document.getElementById('orders-consistency-badge');
    cqBadge.className = pendingQueue.isConsistent ? 'badge badge-ok' : 'badge badge-danger';
    cqBadge.textContent = `list=${pendingQueue.listSize}, map=${pendingQueue.mapSize} (${pendingQueue.isConsistent ? 'Khớp 100%' : 'Lệch'})`;

    const pendingBody = document.getElementById('pending-orders-tbody');
    const pendingItems = pendingQueue.items || [];
    if (pendingItems.length === 0) {
      pendingBody.innerHTML = '<tr><td colspan="5" class="empty-state">Không còn đơn chờ trong CancellableQueue.</td></tr>';
    } else {
      pendingBody.innerHTML = pendingItems
        .map((entry, idx) => {
          const o = entry.value;
          const linesTxt = (o.items || []).map((l) => `#${l.itemid}&times;${l.requestedcount}`).join(', ');
          return `
            <tr>
              <td class="mono"><strong>#${o.applyid}</strong>${idx === 0 ? ' <span class="badge badge-ok">Đầu FIFO</span>' : ''}</td>
              <td>${escHtml(o.requesterid)}</td>
              <td class="mono">${escHtml(o.createdat)}</td>
              <td class="mono">${linesTxt}</td>
              <td><button type="button" class="btn btn-danger btn-sm btn-cancel-order" data-id="${o.applyid}">Hủy O(1)</button></td>
            </tr>`;
        })
        .join('');
      pendingBody.querySelectorAll('.btn-cancel-order').forEach((btn) => {
        btn.addEventListener('click', () => handleCancelOrder(Number(btn.dataset.id)));
      });
    }

    const outByApply = {};
    (outOrders || []).forEach((oo) => {
      outByApply[oo.applyid] = oo;
    });

    const procBody = document.getElementById('processed-orders-tbody');
    const revProc = [...(processedOrders || [])].reverse();
    if (revProc.length === 0) {
      procBody.innerHTML = '<tr><td colspan="4" class="empty-state">Chưa có đơn đã xử lý.</td></tr>';
    } else {
      procBody.innerHTML = revProc
        .map((o) => {
          const cls =
            o.status === 'dispatched'
              ? 'badge-ok'
              : o.status === 'cancelled'
              ? 'badge-warn'
              : 'badge-danger';
          const oo = outByApply[o.applyid];
          const allocTxt = oo
            ? oo.allocatedbatches
                .map((ab) => `Lô #${ab.batchid} (${escHtml(ab.slot)}, HSD ${fmtDate(ab.expirydate)}): ${ab.allocatedcount}`)
                .join(' | ')
            : (o.items || []).map((l) => `#${l.itemid}&times;${l.requestedcount}`).join(', ');
          return `
            <tr>
              <td class="mono">#${o.applyid}</td>
              <td>${escHtml(o.requesterid)}</td>
              <td><span class="badge ${cls}">${escHtml(o.status)}</span></td>
              <td class="mono">${allocTxt}</td>
            </tr>`;
        })
        .join('');
    }
  }

  async function handleCancelOrder(applyId) {
    const res = await ApiClient.cancelOrder(applyId);
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    showToast(`Đã hủy đơn #${applyId} trong O(1)`, 'success');
    await refreshAll();
  }

  async function refreshAlerts() {
    const from = document.getElementById('alert-from').value || '20261201';
    const to = document.getElementById('alert-to').value || '20270131';
    const today = Number(document.getElementById('alert-today').value || 20261215);
    const onlyAvail = document.getElementById('alert-only-avail').checked;

    const res = await ApiClient.getAlerts(from, to, today, onlyAvail);
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }

    const expBody = document.getElementById('alerts-expiry-tbody');
    const batches = res.data.expiringBatches || [];
    expBody.innerHTML =
      batches.length === 0
        ? '<tr><td colspan="6" class="empty-state">Không có lô nào trong khoảng hạn sử dụng này.</td></tr>'
        : batches
            .map((b) => {
              const expired = b.expirydate < today;
              const badge = expired
                ? '<span class="badge badge-danger">Đã quá hạn</span>'
                : '<span class="badge badge-warn">Sắp hết hạn</span>';
              return `
                <tr>
                  <td class="mono">#${b.batchid}</td>
                  <td class="mono">#${b.itemid}</td>
                  <td class="mono">${escHtml(b.slot)}</td>
                  <td class="mono">${fmtDate(b.expirydate)}</td>
                  <td class="text-right mono">${b.allowcount}</td>
                  <td>${badge}</td>
                </tr>`;
            })
            .join('');

    const lowBody = document.getElementById('alerts-lowstock-tbody');
    const lows = res.data.lowStockItems || [];
    lowBody.innerHTML =
      lows.length === 0
        ? '<tr><td colspan="5" class="empty-state">Không có vật tư nào dưới ngưỡng tồn.</td></tr>'
        : lows
            .map((it) => {
              const slack = it.totalcount - it.remindthreshold;
              return `
                <tr>
                  <td class="mono">#${it.itemid}</td>
                  <td>${escHtml(it.itemname)}</td>
                  <td class="text-right mono">${it.totalcount}</td>
                  <td class="text-right mono">${it.remindthreshold}</td>
                  <td class="text-right mono"><span class="badge badge-danger">${slack}</span></td>
                </tr>`;
            })
            .join('');
  }

  async function refreshViz() {
    const res = await ApiClient.getViz(state.selectedHeapItemId || '');
    if (!res.ok) return;
    state.viz = res.data;
    const { summary, hashTable, minHeap, cancellableQueue, expiryIndex } = res.data;

    // Dark Rail Telemetry
    document.getElementById('kpi-items').textContent = fmtNum(summary.itemCount);
    document.getElementById('kpi-units').textContent = fmtNum(summary.totalUnits);
    document.getElementById('kpi-pending').textContent = fmtNum(summary.pendingCount);
    document.getElementById('kpi-lowstock').textContent = fmtNum(summary.lowStockCount);
    document.getElementById('kpi-undo').textContent = fmtNum(summary.undoCount);
    document.getElementById('kpi-outorders').textContent = fmtNum(summary.outOrderCount);

    // ERP Bottom Status Bar
    document.getElementById('sb-batches').textContent = `Batches: ${fmtNum(summary.batchCount)}`;
    document.getElementById('sb-lf').textContent = `HashTable LF: ${Number(hashTable.loadFactor).toFixed(3)}`;
    document.getElementById('sb-cq').textContent = `Queue: ${cancellableQueue.isConsistent ? 'Khớp O(1)' : 'Lệch'}`;
    document.getElementById('sb-expiry').textContent = `ExpiryIndex: ${fmtNum(expiryIndex.size)} lô`;

    DsaVisualizer.renderMinHeap(
      document.getElementById('viz-heap-svg'),
      document.getElementById('viz-heap-array'),
      document.getElementById('viz-node-detail'),
      document.getElementById('viz-heap-badge'),
      minHeap
    );
    DsaVisualizer.renderCancellableQueue(
      document.getElementById('viz-cq-svg'),
      document.getElementById('viz-cq-badge'),
      cancellableQueue
    );
    DsaVisualizer.renderHashTableStats(
      document.getElementById('viz-hashtable-stats'),
      hashTable,
      expiryIndex.size
    );
  }

  async function refreshBenchmark() {
    const res = await ApiClient.getBenchmark();
    if (!res.ok) return;
    state.benchmarkRows = res.data.rows || [];
    const scale = document.getElementById('bench-scale-select').value;
    DsaVisualizer.renderBenchmark(
      document.getElementById('viz-bench-chart'),
      document.getElementById('bench-tbody'),
      state.benchmarkRows,
      scale
    );
  }

  async function refreshAll() {
    await Promise.all([refreshItems(), refreshUndoStack(), refreshOrders(), refreshAlerts()]);
    await refreshViz();
    if (state.selectedItemId) {
      await runLookup(state.selectedItemId);
    }
  }

  // Event Handlers
  document.getElementById('sort-select').addEventListener('change', (e) => {
    state.sort = e.target.value;
    refreshItems();
  });

  document.getElementById('prefix-input').addEventListener('input', (e) => {
    state.prefixQuery = e.target.value;
    refreshItems();
  });

  document.getElementById('btn-clear-prefix').addEventListener('click', () => {
    state.prefixQuery = '';
    document.getElementById('prefix-input').value = '';
    refreshItems();
  });

  document.getElementById('lookup-form').addEventListener('submit', (e) => {
    e.preventDefault();
    const id = Number(document.getElementById('lookup-id').value);
    if (id > 0) runLookup(id);
  });

  document.getElementById('add-item-form').addEventListener('submit', async (e) => {
    e.preventDefault();
    const nameEl = document.getElementById('new-item-name');
    const catEl = document.getElementById('new-item-cat');
    const unitEl = document.getElementById('new-item-unit');
    const priceEl = document.getElementById('new-item-price');
    const threshEl = document.getElementById('new-item-thresh');

    const hasErr = showFormErrors('item-error-summary', [
      { inputId: 'new-item-name', errorId: 'err-item-name', msg: !nameEl.value.trim() ? 'Tên vật tư không được để trống.' : '' },
      { inputId: 'new-item-price', errorId: 'err-item-price', msg: Number(priceEl.value) < 0 ? 'Đơn giá phải lớn hơn hoặc bằng 0.' : '' },
      { inputId: 'new-item-thresh', errorId: 'err-item-thresh', msg: Number(threshEl.value) < 0 ? 'Ngưỡng cảnh báo phải >= 0.' : '' },
    ]);
    if (hasErr) return;

    const res = await ApiClient.createItem({
      itemname: nameEl.value.trim(),
      category: catEl.value.trim() || 'Vat tu',
      unit: unitEl.value.trim() || 'Hop',
      price: Number(priceEl.value || 0),
      remindthreshold: Number(threshEl.value || 0),
    });
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    nameEl.value = '';
    addItemCard.hidden = true;
    state.selectedItemId = res.data.item.itemid;
    showToast(`Đã thêm vật tư #${res.data.item.itemid} vào HashTable`, 'success');
    await refreshAll();
  });

  document.getElementById('inbound-form').addEventListener('submit', async (e) => {
    e.preventDefault();
    const itemId = Number(document.getElementById('in-itemid').value);
    const slot = document.getElementById('in-slot').value.trim();
    const expiry = Number(document.getElementById('in-expiry').value);
    const qty = Number(document.getElementById('in-qty').value);

    const hasErr = showFormErrors('inbound-error-summary', [
      { inputId: 'in-itemid', errorId: 'err-in-itemid', msg: !(itemId > 0) ? 'Vui lòng chọn vật tư.' : '' },
      { inputId: 'in-slot', errorId: 'err-in-slot', msg: !slot ? 'Vị trí kệ không được để trống.' : '' },
      { inputId: 'in-expiry', errorId: 'err-in-expiry', msg: !(expiry >= 20000101 && expiry <= 20991231) ? 'Hạn dùng phải có dạng YYYYMMDD.' : '' },
      { inputId: 'in-qty', errorId: 'err-in-qty', msg: !(qty > 0) ? 'Số lượng nhập phải lớn hơn 0.' : '' },
    ]);
    if (hasErr) return;

    const res = await ApiClient.inbound({ itemid: itemId, slot, expirydate: expiry, initialcount: qty });
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    document.getElementById('in-slot').value = '';
    showToast(`Đã nhập lô #${res.data.batch.batchid} (+${qty}) và ghi vào Stack Undo`, 'success');
    await refreshAll();
  });

  document.getElementById('btn-undo-inbound').addEventListener('click', async () => {
    const res = await ApiClient.undoInbound();
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    showToast(`Đã hoàn tác lô #${res.data.undone.batch.batchid} từ Stack`, 'success');
    await refreshAll();
  });

  function addOrderLineRow(defaultItemId = '', defaultQty = 10) {
    const container = document.getElementById('order-lines');
    const row = document.createElement('div');
    row.className = 'order-line-row';
    const opts = state.items
      .map((it) => `<option value="${it.itemid}">#${it.itemid} — ${escHtml(it.itemname)} (Tồn: ${it.totalcount})</option>`)
      .join('');
    row.innerHTML = `
      <select class="select order-line-item-select" aria-label="Chọn vật tư">${opts}</select>
      <input class="input mono order-line-qty" type="number" min="1" value="${defaultQty}" aria-label="Số lượng yêu cầu" />
      <button type="button" class="btn btn-outline btn-sm btn-rm-line" title="Xóa dòng">&times;</button>
    `;
    if (defaultItemId) row.querySelector('select').value = String(defaultItemId);
    row.querySelector('.btn-rm-line').addEventListener('click', () => {
      if (container.children.length > 1) row.remove();
    });
    container.appendChild(row);
  }

  document.getElementById('btn-add-order-line').addEventListener('click', () => addOrderLineRow());

  document.getElementById('order-form').addEventListener('submit', async (e) => {
    e.preventDefault();
    const requester = document.getElementById('ord-requester').value.trim();
    const createdat = document.getElementById('ord-date').value.trim() || '2026-12-15';
    const rows = Array.from(document.querySelectorAll('#order-lines .order-line-row'));
    const validLines = rows
      .map((r) => ({
        itemid: Number(r.querySelector('.order-line-item-select').value),
        requestedcount: Number(r.querySelector('.order-line-qty').value),
      }))
      .filter((l) => l.itemid > 0 && l.requestedcount > 0);

    const hasErr = showFormErrors('order-error-summary', [
      { inputId: 'ord-requester', errorId: 'err-ord-requester', msg: !requester ? 'Vui lòng nhập Khoa/Phòng yêu cầu.' : '' },
      { inputId: 'order-lines', errorId: 'err-ord-lines', msg: validLines.length === 0 ? 'Phải có ít nhất 1 dòng vật tư có số lượng > 0.' : '' },
    ]);
    if (hasErr) return;

    const res = await ApiClient.createOrder({ requesterid: requester, createdat, items: validLines });
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    document.getElementById('ord-requester').value = '';
    showToast(`Đã đẩy đơn #${res.data.order.applyid} vào CancellableQueue`, 'success');
    await refreshAll();
  });

  document.getElementById('btn-dispatch-next').addEventListener('click', async () => {
    const outdate = Number(document.getElementById('dispatch-date').value || 20261215);
    const res = await ApiClient.dispatchOrder(outdate);
    const box = document.getElementById('dispatch-result-box');
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    const d = res.data;
    if (!d.success) {
      box.innerHTML = `<div class="error-summary" role="alert" style="margin-bottom:0;">Đơn #${d.applyOrder.applyid} bị từ chối (rejected): ${escHtml(d.message)}</div>`;
      showToast(`Đơn #${d.applyOrder.applyid} bị từ chối do thiếu tồn kho`, 'error');
    } else {
      const allocs = d.outOrder.allocatedbatches || [];
      box.innerHTML = `
        <div style="margin-bottom:8px;">
          <span class="badge badge-ok">Xuất FEFO thành công</span>
          <strong style="margin-left:8px;">Phiếu xuất #${d.outOrder.outid} &larr; Đơn #${d.applyOrder.applyid} (${escHtml(d.applyOrder.requesterid)})</strong>
        </div>
        <div class="table-wrap" style="max-height:180px;">
          <table>
            <thead><tr><th>Mã lô</th><th>Vật tư</th><th>Kệ</th><th>Hạn sử dụng</th><th class="text-right">Đã trừ</th></tr></thead>
            <tbody>
              ${allocs
                .map(
                  (a) => `
                <tr>
                  <td class="mono">#${a.batchid}</td>
                  <td class="mono">#${a.itemid}</td>
                  <td class="mono">${escHtml(a.slot)}</td>
                  <td class="mono">${fmtDate(a.expirydate)}</td>
                  <td class="text-right mono"><strong>-${a.allocatedcount}</strong></td>
                </tr>`
                )
                .join('')}
            </tbody>
          </table>
        </div>`;
      showToast(`Đã điều phối FEFO đơn #${d.applyOrder.applyid}`, 'success');
    }
    await refreshAll();
  });

  document.getElementById('alerts-form').addEventListener('submit', (e) => {
    e.preventDefault();
    refreshAlerts();
  });

  document.getElementById('viz-item-select').addEventListener('change', (e) => {
    state.selectedHeapItemId = Number(e.target.value);
    refreshViz();
  });

  document.getElementById('bench-scale-select').addEventListener('change', (e) => {
    DsaVisualizer.renderBenchmark(
      document.getElementById('viz-bench-chart'),
      document.getElementById('bench-tbody'),
      state.benchmarkRows,
      e.target.value
    );
  });

  document.getElementById('btn-run-benchmark').addEventListener('click', async () => {
    const btn = document.getElementById('btn-run-benchmark');
    btn.disabled = true;
    btn.textContent = 'Đang chạy Benchmark C++...';
    const res = await ApiClient.runBenchmark();
    btn.disabled = false;
    btn.textContent = 'Chạy lại Benchmark C++';
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    state.benchmarkRows = res.data.rows || [];
    DsaVisualizer.renderBenchmark(
      document.getElementById('viz-bench-chart'),
      document.getElementById('bench-tbody'),
      state.benchmarkRows,
      document.getElementById('bench-scale-select').value
    );
    showToast('Đã chạy xong Benchmark 10k & 100k từ C++', 'success');
  });

  document.getElementById('btn-save-csv').addEventListener('click', async () => {
    const res = await ApiClient.saveCsv();
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    showToast(`Đã lưu ${res.data.itemCount} vật tư & ${res.data.batchCount} lô ra persistence/data/`, 'success');
  });

  document.getElementById('btn-reset-csv').addEventListener('click', async () => {
    const res = await ApiClient.resetCsv();
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    showToast('Đã nạp lại dữ liệu gốc từ persistence/data/', 'success');
    await refreshAll();
  });

  (async function init() {
    await refreshAll();
    if (document.getElementById('order-lines').children.length === 0) {
      addOrderLineRow(state.items[0]?.itemid || 1001, 20);
    }
    await refreshBenchmark();
  })();
});
