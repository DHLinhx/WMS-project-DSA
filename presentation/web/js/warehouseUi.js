document.addEventListener('DOMContentLoaded', () => {
  const { escHtml, fmtDate, dateInputToInt, shiftDaysDateInput, fmtNum } = DsaVisualizer;

  const TAB_META = {
    overview: {
      title: 'Tổng quan kho hàng',
      sub: 'Theo dõi tồn kho, đơn chờ xuất FIFO và cảnh báo hạn sử dụng theo thời gian thực.',
    },
    inventory: {
      title: 'Hàng hóa & Tồn kho',
      sub: 'Tìm kiếm nhanh theo tên hoặc mã, lọc trạng thái và bấm vào vật tư để xem chi tiết lô FEFO.',
    },
    inbound: {
      title: 'Nhập kho theo lô',
      sub: 'Đưa lô vào phiếu tạm để kiểm tra, hoàn tác nếu sai và xác nhận nhập kho đồng bộ.',
    },
    orders: {
      title: 'Quản lý đơn xuất kho',
      sub: 'Lọc theo trạng thái đơn, duyệt xuất FIFO tự động chọn lô hết hạn gần nhất (FEFO).',
    },
    alerts: {
      title: 'Cảnh báo kho & Hạn dùng',
      sub: 'Theo dõi mặt hàng sắp hết tồn, lô sắp hết hạn và các lô đã quá hạn sử dụng.',
    },
    viz: {
      title: 'Sơ đồ DSA, Self-Test & Benchmark',
      sub: 'Trực quan hóa cấu trúc dữ liệu trong RAM, chạy kiểm thử C++ 4/4 và đo tốc độ 10k vs 100k.',
    },
  };

  const state = {
    activeTab: 'overview',
    items: [],
    itemMap: {},
    itemsReqSeq: 0,
    sort: 'id',
    prefixQuery: '',
    stockFilter: 'all',
    categoryFilter: 'all',
    selectedItemId: null,
    editOpen: false,

    pendingQueue: null,
    processedOrders: [],
    outOrders: [],
    orderStatusFilter: 'all',
    orderTextFilter: '',
    selectedOrderId: null,

    alertsData: null,
    alertViewFilter: 'all',

    viz: null,
    vizView: 'all',
    selectedHeapItemId: null,
    benchmarkRows: [],
  };

  // ---------- Toast & Form Validation ----------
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
    if (!summary) return false;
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

  // ---------- Mobile Sidebar ----------
  const sidebarEl = document.getElementById('sidebar');
  const sidebarBackdrop = document.getElementById('sidebar-backdrop');
  function closeMobileMenu() {
    sidebarEl.classList.remove('open');
    sidebarBackdrop.classList.remove('open');
  }
  document.getElementById('btn-mobile-menu').addEventListener('click', () => {
    sidebarEl.classList.toggle('open');
    sidebarBackdrop.classList.toggle('open');
  });
  sidebarBackdrop.addEventListener('click', closeMobileMenu);

  // ---------- Slide-Over Drawer Manager ----------
  const DRAWER_IDS = ['drawer-add-item', 'drawer-item-detail', 'drawer-create-order', 'drawer-order-detail'];
  const drawerBackdrop = document.getElementById('drawer-backdrop');

  function closeAllDrawers() {
    DRAWER_IDS.forEach((id) => {
      const d = document.getElementById(id);
      if (d) d.hidden = true;
    });
    drawerBackdrop.hidden = true;
  }

  function openDrawer(drawerId) {
    DRAWER_IDS.forEach((id) => {
      const d = document.getElementById(id);
      if (d) d.hidden = id !== drawerId;
    });
    drawerBackdrop.hidden = false;
  }

  drawerBackdrop.addEventListener('click', closeAllDrawers);
  document.addEventListener('keydown', (e) => {
    if (e.key === 'Escape') {
      closeAllDrawers();
      closeMobileMenu();
    }
  });

  ['btn-close-add-item', 'btn-cancel-add-item', 'btn-close-item-detail',
   'btn-close-create-order', 'btn-cancel-create-order', 'btn-close-order-detail'].forEach((id) => {
    const btn = document.getElementById(id);
    if (btn) btn.addEventListener('click', closeAllDrawers);
  });

  // ---------- Navigation Tabs ----------
  const tabBtns = Array.from(document.querySelectorAll('.tab-btn'));
  function activateTab(tabName) {
    state.activeTab = tabName;
    tabBtns.forEach((btn) => {
      const active = btn.dataset.tab === tabName;
      btn.setAttribute('aria-selected', active ? 'true' : 'false');
      btn.tabIndex = active ? 0 : -1;
      const panel = document.getElementById(`panel-${btn.dataset.tab}`);
      if (panel) panel.hidden = !active;
    });

    const meta = TAB_META[tabName] || TAB_META.overview;
    document.getElementById('page-title').textContent = meta.title;
    document.getElementById('page-subtitle').textContent = meta.sub;
    closeMobileMenu();

    if (tabName === 'viz') refreshViz();
    if (tabName === 'alerts') refreshAlerts();
    if (tabName === 'inbound') refreshInboundCart();
  }

  tabBtns.forEach((btn, idx) => {
    btn.addEventListener('click', () => activateTab(btn.dataset.tab));
    btn.addEventListener('keydown', (e) => {
      if (e.key === 'ArrowDown' || e.key === 'ArrowUp') {
        e.preventDefault();
        const step = e.key === 'ArrowDown' ? 1 : -1;
        const nextIdx = (idx + step + tabBtns.length) % tabBtns.length;
        tabBtns[nextIdx].focus();
        activateTab(tabBtns[nextIdx].dataset.tab);
      }
    });
  });

  // ---------- Helpers ----------
  function formatOptionLabel(it) {
    return `#${it.itemid} — ${it.itemname} (Tồn: ${it.totalcount} ${it.unit})`;
  }

  function itemNameLabel(itemId) {
    const it = state.itemMap[itemId];
    return it ? `#${itemId} ${it.itemname}` : `Vật tư #${itemId}`;
  }

  function openInboundForItem(itemId) {
    closeAllDrawers();
    activateTab('inbound');
    const sel = document.getElementById('in-itemid');
    if (sel && itemId) sel.value = String(itemId);
    const slotInput = document.getElementById('in-slot');
    if (slotInput) slotInput.focus();
  }

  function syncItemSelects(items) {
    state.itemMap = {};
    items.forEach((it) => {
      state.itemMap[it.itemid] = it;
    });

    const inSel = document.getElementById('in-itemid');
    const vizSel = document.getElementById('viz-item-select');
    const prevIn = inSel.value;
    const prevViz = state.selectedHeapItemId || vizSel.value;

    const opts = items
      .map((it) => `<option value="${it.itemid}">${escHtml(formatOptionLabel(it))}</option>`)
      .join('');
    inSel.innerHTML = opts;
    vizSel.innerHTML = opts;

    if (prevIn && items.some((x) => String(x.itemid) === String(prevIn))) inSel.value = prevIn;
    if (prevViz && items.some((x) => String(x.itemid) === String(prevViz))) {
      vizSel.value = String(prevViz);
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

  // ---------- Global Quick Search & Topbar Drawers ----------
  document.getElementById('global-search-form').addEventListener('submit', async (e) => {
    e.preventDefault();
    const q = document.getElementById('global-search-input').value.trim();
    activateTab('inventory');
    state.prefixQuery = q;
    state.stockFilter = 'all';
    state.categoryFilter = 'all';
    document.getElementById('prefix-input').value = q;
    syncStatusChips();
    await refreshItems();

    if (/^\d+$/.test(q) && Number(q) > 0) {
      openItemDetailDrawer(Number(q));
    }
  });

  document.getElementById('btn-open-add-item').addEventListener('click', () => {
    openDrawer('drawer-add-item');
    document.getElementById('new-item-name').focus();
  });

  function openCreateOrderDrawer() {
    if (document.getElementById('order-lines').children.length === 0) {
      addOrderLineRow(state.items[0]?.itemid || 1001, 20);
    }
    openDrawer('drawer-create-order');
    document.getElementById('ord-requester').focus();
  }
  document.getElementById('btn-open-create-order').addEventListener('click', openCreateOrderDrawer);
  document.getElementById('btn-orders-new').addEventListener('click', openCreateOrderDrawer);

  // ---------- Inventory Table, Chips & Item Detail Drawer ----------
  function renderCategoryChips() {
    const box = document.getElementById('inv-category-chips');
    const cats = [];
    state.items.forEach((it) => {
      if (it.category && !cats.includes(it.category)) cats.push(it.category);
    });
    const allCats = ['all', ...cats];
    box.innerHTML = allCats
      .map((c) => {
        const active = state.categoryFilter === c;
        const label = c === 'all' ? 'Mọi nhóm' : c;
        return `<button type="button" class="filter-chip ${active ? 'active' : ''}" data-cat="${escHtml(c)}">${escHtml(label)}</button>`;
      })
      .join('');
    box.querySelectorAll('.filter-chip').forEach((btn) => {
      btn.addEventListener('click', () => {
        state.categoryFilter = btn.dataset.cat;
        renderCategoryChips();
        renderFilteredInventory();
      });
    });
  }

  function syncStatusChips() {
    document.querySelectorAll('#inv-status-chips .filter-chip').forEach((btn) => {
      btn.classList.toggle('active', btn.dataset.stockFilter === state.stockFilter);
    });
  }

  document.querySelectorAll('#inv-status-chips .filter-chip').forEach((btn) => {
    btn.addEventListener('click', () => {
      state.stockFilter = btn.dataset.stockFilter;
      syncStatusChips();
      renderFilteredInventory();
    });
  });

  function renderFilteredInventory() {
    const source = state.prefixQuery.trim() ? (state.searchedItems || []) : state.items;
    const filtered = source.filter((it) => {
      if (state.stockFilter === 'low' && !it.isLowStock) return false;
      if (state.stockFilter === 'ok' && it.isLowStock) return false;
      if (state.categoryFilter !== 'all' && it.category !== state.categoryFilter) return false;
      return true;
    });

    document.getElementById('inv-count-label').textContent = `${filtered.length} vật tư`;
    renderItemsTable(filtered);
  }

  function renderItemsTable(items) {
    const tbody = document.getElementById('items-tbody');
    if (!items || items.length === 0) {
      tbody.innerHTML = '<tr><td colspan="8" class="empty-state">Không tìm thấy vật tư phù hợp với bộ lọc.</td></tr>';
      return;
    }

    tbody.innerHTML = items
      .map((it) => {
        const selected = Number(state.selectedItemId) === Number(it.itemid);
        const ratioBase = Math.max(1, it.remindthreshold * 2);
        const pct = Math.min(100, Math.round((it.totalcount / ratioBase) * 100));
        const fillCls = it.totalcount <= 0 ? 'zero' : it.isLowStock ? 'low' : '';
        const badge = it.isLowStock
          ? '<span class="badge badge-warn">Thiếu hàng</span>'
          : '<span class="badge badge-ok">Đủ tồn</span>';

        return `
          <tr class="clickable-row ${selected ? 'row-selected' : ''}" data-id="${it.itemid}" tabindex="0">
            <td class="mono">#${it.itemid}</td>
            <td><strong>${escHtml(it.itemname)}</strong></td>
            <td><span class="badge badge-neutral">${escHtml(it.category)}</span></td>
            <td>${escHtml(it.unit)}</td>
            <td class="text-right mono">${fmtNum(it.price)} đ</td>
            <td class="stock-cell">
              <div class="mono" style="font-size:0.8rem;"><strong>${fmtNum(it.totalcount)}</strong> / ${fmtNum(it.remindthreshold)}</div>
              <div class="stock-bar-track"><div class="stock-bar-fill ${fillCls}" style="width:${pct}%"></div></div>
            </td>
            <td>${badge}</td>
            <td class="text-right">
              <div class="btn-row" style="justify-content:flex-end;">
                <button type="button" class="btn btn-outline btn-sm btn-view-item" data-id="${it.itemid}">Chi tiết</button>
                <button type="button" class="btn btn-primary btn-sm btn-in-item" data-id="${it.itemid}">+ Nhập lô</button>
              </div>
            </td>
          </tr>`;
      })
      .join('');

    tbody.querySelectorAll('tr[data-id]').forEach((tr) => {
      const id = Number(tr.dataset.id);
      tr.addEventListener('click', (e) => {
        if (e.target.closest('button')) return;
        state.editOpen = false;
        openItemDetailDrawer(id);
      });
      tr.addEventListener('keydown', (e) => {
        if (e.key === 'Enter' || e.key === ' ') {
          e.preventDefault();
          state.editOpen = false;
          openItemDetailDrawer(id);
        }
      });
    });

    tbody.querySelectorAll('.btn-view-item').forEach((btn) => {
      btn.addEventListener('click', () => {
        state.editOpen = false;
        openItemDetailDrawer(Number(btn.dataset.id));
      });
    });

    tbody.querySelectorAll('.btn-in-item').forEach((btn) => {
      btn.addEventListener('click', () => openInboundForItem(Number(btn.dataset.id)));
    });
  }

  async function refreshItems(syncFull = false) {
    const reqSeq = ++state.itemsReqSeq;
    const q = state.prefixQuery.trim();
    if (!q) {
      const res = await ApiClient.getItems(state.sort);
      if (reqSeq !== state.itemsReqSeq) return;
      if (!res.ok) {
        showToast(res.error, 'error');
        return;
      }
      state.items = res.data.items || [];
      state.searchedItems = null;
      syncItemSelects(state.items);
      renderCategoryChips();
      document.getElementById('nav-badge-items').textContent = fmtNum(state.items.length);
      renderFilteredInventory();
    } else {
      const [fullRes, searchRes] = await Promise.all([
        syncFull ? ApiClient.getItems(state.sort) : Promise.resolve(null),
        ApiClient.prefixItems(q),
      ]);
      if (reqSeq !== state.itemsReqSeq) return;
      if (fullRes && fullRes.ok) {
        state.items = fullRes.data.items || [];
        syncItemSelects(state.items);
        renderCategoryChips();
        document.getElementById('nav-badge-items').textContent = fmtNum(state.items.length);
      }
      if (!searchRes.ok) {
        showToast(searchRes.error, 'error');
        return;
      }
      state.searchedItems = searchRes.data.items || [];
      renderFilteredInventory();
    }
  }

  async function openItemDetailDrawer(itemId) {
    state.selectedItemId = itemId;
    renderFilteredInventory();

    const body = document.getElementById('drawer-item-body');
    document.getElementById('drawer-item-title').textContent = `Chi tiết vật tư #${itemId}`;
    document.getElementById('drawer-item-sub').textContent = 'Đang tải danh sách lô FEFO và kết quả tra cứu...';
    body.innerHTML = '<p class="card-sub">Đang tải dữ liệu...</p>';
    openDrawer('drawer-item-detail');

    const res = await ApiClient.getItem(itemId);
    if (!res.ok) {
      body.innerHTML = `<div class="error-summary" role="alert">${escHtml(res.error)}</div>`;
      return;
    }

    const { item, batches, lookup } = res.data;
    document.getElementById('drawer-item-title').textContent = item.itemname;
    document.getElementById('drawer-item-sub').textContent = `Mã #${item.itemid} · Nhóm ${item.category} · ĐVT ${item.unit}`;

    body.innerHTML = `
      <div style="display:flex; justify-content:space-between; align-items:center; gap:8px; margin-bottom:12px;">
        <span class="badge ${item.isLowStock ? 'badge-warn' : 'badge-ok'}">
          ${item.isLowStock ? 'Thiếu hàng — Cần nhập thêm' : 'Tồn kho ổn định'}
        </span>
        <button type="button" class="btn btn-outline btn-sm" id="btn-toggle-edit-item">${state.editOpen ? 'Đóng chỉnh sửa' : 'Chỉnh sửa thông tin'}</button>
      </div>

      <div id="inline-edit-box" class="inline-edit-box" ${state.editOpen ? '' : 'hidden'}>
        <div id="edit-error-summary" class="error-summary" role="alert" tabindex="-1" hidden></div>
        <form id="edit-item-form" novalidate>
          <div class="form-grid">
            <div class="field full">
              <label for="edit-item-name">Tên vật tư *</label>
              <input id="edit-item-name" class="input" type="text" value="${escHtml(item.itemname)}" aria-describedby="err-edit-name" />
              <span id="err-edit-name" class="field-error"></span>
            </div>
            <div class="field">
              <label for="edit-item-cat">Nhóm hàng</label>
              <input id="edit-item-cat" class="input" type="text" value="${escHtml(item.category)}" />
            </div>
            <div class="field">
              <label for="edit-item-unit">Đơn vị tính</label>
              <input id="edit-item-unit" class="input" type="text" value="${escHtml(item.unit)}" />
            </div>
            <div class="field">
              <label for="edit-item-price">Đơn giá (VND)</label>
              <input id="edit-item-price" class="input mono" type="number" min="0" value="${item.price}" aria-describedby="err-edit-price" />
              <span id="err-edit-price" class="field-error"></span>
            </div>
            <div class="field">
              <label for="edit-item-thresh">Ngưỡng cảnh báo</label>
              <input id="edit-item-thresh" class="input mono" type="number" min="0" value="${item.remindthreshold}" aria-describedby="err-edit-thresh" />
              <span id="err-edit-thresh" class="field-error"></span>
            </div>
          </div>
          <div class="btn-row" style="margin-top:10px;">
            <button type="submit" class="btn btn-primary btn-sm">Lưu thay đổi</button>
            <button type="button" class="btn btn-outline btn-sm" id="btn-cancel-edit-item">Hủy</button>
          </div>
        </form>
      </div>

      <div class="info-strip">
        <span>Tồn khả dụng: <strong>${fmtNum(item.totalcount)} ${escHtml(item.unit)}</strong></span>
        <span>Ngưỡng báo: <strong>${fmtNum(item.remindthreshold)}</strong></span>
        <span>Đơn giá: <strong>${fmtNum(item.price)} đ</strong></span>
      </div>

      <div class="metric-grid-2">
        <div class="metric-pill">
          <strong>HashTable::find (O(1))</strong>
          <span>${lookup.hashFound ? 'Tìm thấy trực tiếp' : 'Trống'}</span>
        </div>
        <div class="metric-pill">
          <strong>BinarySearch (O(log n))</strong>
          <span>Vị trí idx = ${lookup.binaryIndex}</span>
        </div>
      </div>

      <h3 class="card-title" style="margin: 12px 0 8px;">Danh sách lô hàng theo thứ tự xuất (FEFO)</h3>
      <div class="table-wrap" style="max-height: 260px;">
        <table>
          <thead>
            <tr><th>Mã lô</th><th>Kệ</th><th>Hạn sử dụng</th><th class="text-right">Còn / Gốc</th></tr>
          </thead>
          <tbody>
            ${
              batches.length === 0
                ? '<tr><td colspan="4" class="empty-state">Chưa có lô hàng nào trong kho.</td></tr>'
                : batches
                    .map(
                      (b, idx) => `
                  <tr class="${idx === 0 && b.allowcount > 0 ? 'row-selected' : ''}">
                    <td class="mono">#${b.batchid}${idx === 0 && b.allowcount > 0 ? ' <span class="badge badge-ok">Xuất trước</span>' : ''}</td>
                    <td class="mono">${escHtml(b.slot)}</td>
                    <td class="mono">${fmtDate(b.expirydate)}</td>
                    <td class="text-right mono">${b.allowcount} / ${b.initialcount}</td>
                  </tr>`
                    )
                    .join('')
            }
          </tbody>
        </table>
      </div>
    `;

    document.getElementById('btn-toggle-edit-item').addEventListener('click', () => {
      state.editOpen = !state.editOpen;
      document.getElementById('inline-edit-box').hidden = !state.editOpen;
      document.getElementById('btn-toggle-edit-item').textContent = state.editOpen ? 'Đóng chỉnh sửa' : 'Chỉnh sửa thông tin';
    });

    document.getElementById('btn-cancel-edit-item').addEventListener('click', () => {
      state.editOpen = false;
      document.getElementById('inline-edit-box').hidden = true;
      document.getElementById('btn-toggle-edit-item').textContent = 'Chỉnh sửa thông tin';
    });

    document.getElementById('edit-item-form').addEventListener('submit', async (e) => {
      e.preventDefault();
      const nameVal = document.getElementById('edit-item-name').value.trim();
      const catVal = document.getElementById('edit-item-cat').value.trim() || 'Vat tu';
      const unitVal = document.getElementById('edit-item-unit').value.trim() || 'Hop';
      const priceVal = Number(document.getElementById('edit-item-price').value);
      const threshVal = Number(document.getElementById('edit-item-thresh').value);

      const hasErr = showFormErrors('edit-error-summary', [
        { inputId: 'edit-item-name', errorId: 'err-edit-name', msg: !nameVal ? 'Tên vật tư không được để trống.' : '' },
        { inputId: 'edit-item-price', errorId: 'err-edit-price', msg: priceVal < 0 ? 'Đơn giá phải >= 0.' : '' },
        { inputId: 'edit-item-thresh', errorId: 'err-edit-thresh', msg: threshVal < 0 ? 'Ngưỡng cảnh báo phải >= 0.' : '' },
      ]);
      if (hasErr) return;

      const upd = await ApiClient.updateItem(item.itemid, {
        itemname: nameVal,
        category: catVal,
        unit: unitVal,
        price: priceVal,
        remindthreshold: threshVal,
      });
      if (!upd.ok) {
        showToast(upd.error, 'error');
        return;
      }
      state.editOpen = false;
      showToast(`Đã cập nhật "${nameVal}" và đồng bộ chỉ mục tìm kiếm`, 'success');
      await refreshAll();
      await openItemDetailDrawer(item.itemid);
    });
  }

  document.getElementById('btn-drawer-inbound-item').addEventListener('click', () => {
    if (state.selectedItemId) openInboundForItem(state.selectedItemId);
  });

  document.getElementById('btn-drawer-heap-item').addEventListener('click', () => {
    if (state.selectedItemId) {
      state.selectedHeapItemId = state.selectedItemId;
      document.getElementById('viz-item-select').value = String(state.selectedItemId);
    }
    closeAllDrawers();
    activateTab('viz');
  });

  // ---------- Inbound Staging Cart & Runtime Undo ----------
  async function refreshInboundCart() {
    const res = await ApiClient.getInboundCart();
    if (!res.ok) return;
    const { stagingCount, undoCount, stagingBatches, undoActions, committedUndoCount, committedActions } = res.data;

    const navBadge = document.getElementById('nav-badge-staging');
    navBadge.textContent = fmtNum(stagingCount);
    navBadge.hidden = stagingCount === 0;

    const badge = document.getElementById('staging-count-badge');
    badge.className = stagingCount > 0 ? 'badge badge-ok' : 'badge badge-neutral';
    badge.textContent = `${stagingCount} lô chờ chốt`;

    document.getElementById('btn-commit-inbound').disabled = stagingCount === 0;

    const cartEl = document.getElementById('staging-cart-view');
    if (!stagingBatches || stagingBatches.length === 0) {
      cartEl.innerHTML = '<div class="empty-state">Phiếu nhập tạm đang trống. Điền thông tin ở Bước 1 rồi bấm "+ Thêm vào phiếu nhập tạm".</div>';
    } else {
      cartEl.innerHTML = `
        <div class="table-wrap" style="max-height:220px;">
          <table>
            <thead><tr><th>Mã lô</th><th>Vật tư</th><th>Kệ</th><th>Hạn dùng</th><th class="text-right">SL</th><th>Gỡ</th></tr></thead>
            <tbody>
              ${stagingBatches
                .map(
                  (b) => `
                <tr>
                  <td class="mono">#${b.batchid}</td>
                  <td>${escHtml(itemNameLabel(b.itemid))}</td>
                  <td class="mono">${escHtml(b.slot)}</td>
                  <td class="mono">${fmtDate(b.expirydate)}</td>
                  <td class="text-right mono">+${b.initialcount}</td>
                  <td><button type="button" class="btn btn-danger btn-sm btn-rm-staged" data-id="${b.batchid}">Gỡ</button></td>
                </tr>`
                )
                .join('')}
            </tbody>
          </table>
        </div>`;

      cartEl.querySelectorAll('.btn-rm-staged').forEach((btn) => {
        btn.addEventListener('click', async () => {
          const r = await ApiClient.removeStagedBatch(Number(btn.dataset.id));
          if (!r.ok) {
            showToast(r.error, 'error');
            return;
          }
          showToast(`Đã gỡ lô #${btn.dataset.id} khỏi phiếu tạm`, 'info');
          await refreshInboundCart();
        });
      });
    }

    const stageStackEl = document.getElementById('undo-stack-view');
    document.getElementById('btn-undo-staging').disabled = undoCount === 0;
    if (!undoActions || undoActions.length === 0) {
      stageStackEl.innerHTML = '<div class="empty-state">Chưa có thao tác nào trên phiếu tạm để hoàn tác.</div>';
    } else {
      stageStackEl.innerHTML = `<div class="stack-list">${undoActions
        .map((act, i) => {
          const b = act.batch;
          const actLabel = act.type === 'remove' ? 'Đã gỡ lô' : 'Đã thêm lô';
          return `
            <div class="stack-frame ${i === 0 ? 'top' : ''}">
              <div>
                <div><strong>${actLabel} #${b.batchid}</strong> &middot; ${escHtml(itemNameLabel(b.itemid))}</div>
                <div class="card-sub mono">Kệ ${escHtml(b.slot)} &bull; HSD ${fmtDate(b.expirydate)} &bull; SL ${b.initialcount}</div>
              </div>
              <span class="badge ${i === 0 ? 'badge-ok' : 'badge-neutral'}">${i === 0 ? 'Mới nhất' : `Bước ${undoActions.length - i}`}</span>
            </div>`;
        })
        .join('')}</div>`;
    }

    const committedEl = document.getElementById('committed-undo-view');
    document.getElementById('btn-undo-inbound').disabled = committedUndoCount === 0;
    if (!committedActions || committedActions.length === 0) {
      committedEl.innerHTML = '<div class="empty-state">Chưa có lô hàng nào được xác nhận nhập kho trong phiên này.</div>';
    } else {
      committedEl.innerHTML = `<div class="stack-list">${committedActions
        .slice(0, 5)
        .map((act, i) => {
          const b = act.batch;
          return `
            <div class="stack-frame ${i === 0 ? 'top' : ''}">
              <div>
                <div><strong>Lô #${b.batchid}</strong> &middot; ${escHtml(itemNameLabel(b.itemid))}</div>
                <div class="card-sub mono">Kệ ${escHtml(b.slot)} &bull; HSD ${fmtDate(b.expirydate)} &bull; +${b.initialcount}</div>
              </div>
              <span class="badge ${i === 0 ? 'badge-ok' : 'badge-neutral'}">${i === 0 ? 'Có thể thu hồi' : 'Đã vào kho'}</span>
            </div>`;
        })
        .join('')}</div>`;
    }
  }

  // ---------- Orders Table, Status Tabs & Order Detail Drawer ----------
  function orderStatusBadge(status) {
    if (status === 'pending') return '<span class="badge badge-info">Chờ duyệt</span>';
    if (status === 'dispatched') return '<span class="badge badge-ok">Đã xuất kho</span>';
    if (status === 'cancelled') return '<span class="badge badge-warn">Đã hủy</span>';
    return '<span class="badge badge-danger">Từ chối (Thiếu tồn)</span>';
  }

  function buildUnifiedOrders() {
    const pendingEntries = state.pendingQueue?.items || [];
    const outByApply = {};
    (state.outOrders || []).forEach((oo) => {
      outByApply[oo.applyid] = oo;
    });

    const list = [];
    pendingEntries.forEach((entry, idx) => {
      const o = entry.value;
      list.push({
        order: o,
        isPending: true,
        queuePos: idx + 1,
        outOrder: null,
      });
    });

    const revProc = [...(state.processedOrders || [])].reverse();
    revProc.forEach((o) => {
      list.push({
        order: o,
        isPending: false,
        queuePos: null,
        outOrder: outByApply[o.applyid] || null,
      });
    });
    return list;
  }

  function renderOrdersTable() {
    const unified = buildUnifiedOrders();
    const counts = { all: unified.length, pending: 0, dispatched: 0, cancelled: 0, rejected: 0 };
    unified.forEach((row) => {
      const st = row.order.status;
      if (counts[st] !== undefined) counts[st]++;
    });

    document.getElementById('ord-cnt-all').textContent = counts.all;
    document.getElementById('ord-cnt-pending').textContent = counts.pending;
    document.getElementById('ord-cnt-dispatched').textContent = counts.dispatched;
    document.getElementById('ord-cnt-cancelled').textContent = counts.cancelled;
    document.getElementById('ord-cnt-rejected').textContent = counts.rejected;

    document.querySelectorAll('#order-status-tabs .status-tab').forEach((btn) => {
      btn.classList.toggle('active', btn.dataset.orderStatus === state.orderStatusFilter);
    });

    const q = state.orderTextFilter.trim().toLowerCase();
    const filtered = unified.filter((row) => {
      if (state.orderStatusFilter !== 'all' && row.order.status !== state.orderStatusFilter) return false;
      if (q) {
        const matchId = String(row.order.applyid).includes(q);
        const matchReq = (row.order.requesterid || '').toLowerCase().includes(q);
        if (!matchId && !matchReq) return false;
      }
      return true;
    });

    const tbody = document.getElementById('orders-tbody');
    if (filtered.length === 0) {
      tbody.innerHTML = '<tr><td colspan="6" class="empty-state">Không có đơn hàng nào khớp bộ lọc.</td></tr>';
      return;
    }

    tbody.innerHTML = filtered
      .map((row) => {
        const o = row.order;
        const oo = row.outOrder;
        const linesTxt = oo
          ? oo.allocatedbatches
              .map((ab) => `Lô #${ab.batchid} (${escHtml(ab.slot)}): -${ab.allocatedcount}`)
              .join(' · ')
          : (o.items || [])
              .map((l) => `${escHtml(itemNameLabel(l.itemid))} ×${l.requestedcount}`)
              .join(', ');

        const actionBtns = row.isPending
          ? `<button type="button" class="btn btn-outline btn-sm btn-view-order" data-id="${o.applyid}">Chi tiết</button>
             <button type="button" class="btn btn-danger btn-sm btn-cancel-order" data-id="${o.applyid}">Hủy đơn</button>`
          : `<button type="button" class="btn btn-outline btn-sm btn-view-order" data-id="${o.applyid}">Xem phiếu</button>`;

        return `
          <tr class="clickable-row" data-order-id="${o.applyid}" tabindex="0">
            <td class="mono"><strong>#${o.applyid}</strong>${row.queuePos === 1 ? ' <span class="badge badge-ok">Đầu FIFO</span>' : ''}</td>
            <td><strong>${escHtml(o.requesterid)}</strong></td>
            <td class="mono">${escHtml(o.createdat)}</td>
            <td style="max-width:340px;">${linesTxt}</td>
            <td>${orderStatusBadge(o.status)}</td>
            <td class="text-right"><div class="btn-row" style="justify-content:flex-end;">${actionBtns}</div></td>
          </tr>`;
      })
      .join('');

    tbody.querySelectorAll('tr[data-order-id]').forEach((tr) => {
      const id = Number(tr.dataset.orderId);
      tr.addEventListener('click', (e) => {
        if (e.target.closest('button')) return;
        openOrderDetailDrawer(id);
      });
    });

    tbody.querySelectorAll('.btn-view-order').forEach((btn) => {
      btn.addEventListener('click', () => openOrderDetailDrawer(Number(btn.dataset.id)));
    });

    tbody.querySelectorAll('.btn-cancel-order').forEach((btn) => {
      btn.addEventListener('click', () => handleCancelOrder(Number(btn.dataset.id)));
    });
  }

  function renderOverviewTables() {
    const pendingEntries = state.pendingQueue?.items || [];
    const ovPending = document.getElementById('ov-pending-tbody');
    if (pendingEntries.length === 0) {
      ovPending.innerHTML = '<tr><td colspan="4" class="empty-state">Hiện không còn đơn nào chờ xuất kho.</td></tr>';
    } else {
      ovPending.innerHTML = pendingEntries
        .slice(0, 6)
        .map((entry, idx) => {
          const o = entry.value;
          const linesTxt = (o.items || []).map((l) => `#${l.itemid}×${l.requestedcount}`).join(', ');
          return `
            <tr class="clickable-row" data-ov-order="${o.applyid}">
              <td class="mono"><strong>#${o.applyid}</strong>${idx === 0 ? ' <span class="badge badge-ok">Đầu</span>' : ''}</td>
              <td>${escHtml(o.requesterid)}</td>
              <td class="mono">${escHtml(o.createdat)}</td>
              <td class="mono">${linesTxt}</td>
            </tr>`;
        })
        .join('');
      ovPending.querySelectorAll('tr[data-ov-order]').forEach((tr) => {
        tr.addEventListener('click', () => openOrderDetailDrawer(Number(tr.dataset.ovOrder)));
      });
    }

    const headPendingId = pendingEntries[0]?.value?.applyid;
    const dispBtn = document.getElementById('btn-dispatch-next');
    dispBtn.disabled = pendingEntries.length === 0;
    dispBtn.textContent = headPendingId
      ? `Duyệt & Xuất đơn #${headPendingId} (FEFO)`
      : 'Hàng đợi đang trống';

    const ovDispBtn = document.getElementById('ov-btn-dispatch');
    ovDispBtn.disabled = pendingEntries.length === 0;
    ovDispBtn.textContent = headPendingId ? `Xuất đơn #${headPendingId}` : 'Không có đơn chờ';
  }

  async function refreshOrders() {
    const res = await ApiClient.getOrders();
    if (!res.ok) return;
    state.pendingQueue = res.data.pendingQueue;
    state.processedOrders = res.data.processedOrders || [];
    state.outOrders = res.data.outOrders || [];

    const pendingCount = state.pendingQueue?.items?.length ?? 0;
    document.getElementById('nav-badge-pending').textContent = fmtNum(pendingCount);

    const cqBadge = document.getElementById('orders-consistency-badge');
    cqBadge.className = state.pendingQueue.isConsistent ? 'badge badge-ok' : 'badge badge-danger';
    cqBadge.textContent = `list=${state.pendingQueue.listSize}, map=${state.pendingQueue.mapSize} (${state.pendingQueue.isConsistent ? 'Khớp O(1)' : 'Lệch'})`;

    renderOrdersTable();
    renderOverviewTables();
  }

  function openOrderDetailDrawer(applyId) {
    state.selectedOrderId = applyId;
    const row = buildUnifiedOrders().find((r) => Number(r.order.applyid) === Number(applyId));
    if (!row) return;

    const o = row.order;
    const oo = row.outOrder;
    document.getElementById('drawer-order-title').textContent = `Đơn xuất #${o.applyid} — ${o.requesterid}`;
    document.getElementById('drawer-order-sub').textContent = `Ngày tạo: ${o.createdat}${row.queuePos ? ` · Vị trí hàng đợi FIFO #${row.queuePos}` : ''}`;

    const body = document.getElementById('drawer-order-body');
    const footer = document.getElementById('drawer-order-footer');

    let allocHtml = '';
    if (oo && oo.allocatedbatches && oo.allocatedbatches.length > 0) {
      allocHtml = `
        <h3 class="card-title" style="margin: 14px 0 8px;">Phiếu xuất FEFO #${oo.outid} (Ngày ${fmtDate(oo.outdate)})</h3>
        <div class="table-wrap" style="max-height:220px;">
          <table>
            <thead><tr><th>Mã lô</th><th>Vật tư</th><th>Kệ</th><th>Hạn dùng</th><th class="text-right">Đã trừ</th></tr></thead>
            <tbody>
              ${oo.allocatedbatches
                .map(
                  (ab) => `
                <tr>
                  <td class="mono">#${ab.batchid}</td>
                  <td>${escHtml(itemNameLabel(ab.itemid))}</td>
                  <td class="mono">${escHtml(ab.slot)}</td>
                  <td class="mono">${fmtDate(ab.expirydate)}</td>
                  <td class="text-right mono"><strong>-${ab.allocatedcount}</strong></td>
                </tr>`
                )
                .join('')}
            </tbody>
          </table>
        </div>`;
    }

    body.innerHTML = `
      <div style="margin-bottom:12px;">${orderStatusBadge(o.status)}</div>
      <div class="info-strip">
        <span>Khoa nhận: <strong>${escHtml(o.requesterid)}</strong></span>
        <span>Ngày tạo: <strong>${escHtml(o.createdat)}</strong></span>
      </div>
      <h3 class="card-title" style="margin: 10px 0 8px;">Danh sách vật tư yêu cầu</h3>
      <div class="table-wrap" style="max-height:220px;">
        <table>
          <thead><tr><th>Mã VT</th><th>Tên vật tư</th><th class="text-right">Số lượng yêu cầu</th></tr></thead>
          <tbody>
            ${(o.items || [])
              .map(
                (l) => `
              <tr>
                <td class="mono">#${l.itemid}</td>
                <td>${escHtml(state.itemMap[l.itemid]?.itemname || `Vật tư #${l.itemid}`)}</td>
                <td class="text-right mono"><strong>${fmtNum(l.requestedcount)}</strong></td>
              </tr>`
              )
              .join('')}
          </tbody>
        </table>
      </div>
      ${allocHtml}
    `;

    if (row.isPending) {
      footer.innerHTML = `
        <button type="button" class="btn btn-danger" id="btn-drawer-cancel-order">Hủy đơn O(1)</button>
        ${
          row.queuePos === 1
            ? '<button type="button" class="btn btn-primary" id="btn-drawer-dispatch-order">Duyệt &amp; Xuất đơn này (FEFO)</button>'
            : `<span class="card-sub">Đơn đang chờ sau ${row.queuePos - 1} đơn trước (quy tắc FIFO).</span>`
        }
      `;
      document.getElementById('btn-drawer-cancel-order').addEventListener('click', async () => {
        closeAllDrawers();
        await handleCancelOrder(o.applyid);
      });
      const disp = document.getElementById('btn-drawer-dispatch-order');
      if (disp) {
        disp.addEventListener('click', async () => {
          closeAllDrawers();
          await runDispatchNextOrder();
        });
      }
    } else {
      footer.innerHTML = '<button type="button" class="btn btn-outline" id="btn-drawer-order-done">Đóng</button>';
      document.getElementById('btn-drawer-order-done').addEventListener('click', closeAllDrawers);
    }

    openDrawer('drawer-order-detail');
  }

  document.querySelectorAll('#order-status-tabs .status-tab').forEach((btn) => {
    btn.addEventListener('click', () => {
      state.orderStatusFilter = btn.dataset.orderStatus;
      renderOrdersTable();
    });
  });

  document.getElementById('order-filter-input').addEventListener('input', (e) => {
    state.orderTextFilter = e.target.value;
    renderOrdersTable();
  });

  async function handleCancelOrder(applyId) {
    const res = await ApiClient.cancelOrder(applyId);
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    showToast(`Đã hủy đơn #${applyId} trong O(1)`, 'success');
    await refreshAll();
  }

  async function runDispatchNextOrder() {
    const outdate = dateInputToInt(document.getElementById('dispatch-date').value, 20261215);
    const res = await ApiClient.dispatchOrder(outdate);
    const box = document.getElementById('dispatch-result-box');
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }

    const d = res.data;
    box.hidden = false;
    if (!d.success) {
      box.innerHTML = `
        <div style="display:flex; justify-content:space-between; align-items:center; gap:8px;">
          <div>
            <span class="badge badge-danger">Từ chối xuất kho</span>
            <strong style="margin-left:8px;">Đơn #${d.applyOrder.applyid} (${escHtml(d.applyOrder.requesterid)})</strong>
            <div class="card-sub">${escHtml(d.message)}</div>
          </div>
          <button type="button" class="btn btn-outline btn-sm" id="btn-hide-dispatch-banner">Đóng</button>
        </div>`;
      showToast(`Đơn #${d.applyOrder.applyid} bị từ chối do không đủ tồn kho`, 'error');
    } else {
      const allocs = d.outOrder.allocatedbatches || [];
      box.innerHTML = `
        <div style="display:flex; justify-content:space-between; align-items:center; gap:8px; margin-bottom:10px;">
          <div>
            <span class="badge badge-ok">Xuất kho FEFO thành công</span>
            <strong style="margin-left:8px;">Phiếu xuất #${d.outOrder.outid} &larr; Đơn #${d.applyOrder.applyid} (${escHtml(d.applyOrder.requesterid)})</strong>
          </div>
          <button type="button" class="btn btn-outline btn-sm" id="btn-hide-dispatch-banner">Đóng</button>
        </div>
        <div class="table-wrap" style="max-height:190px;">
          <table>
            <thead><tr><th>Mã lô</th><th>Vật tư</th><th>Kệ</th><th>Hạn sử dụng</th><th class="text-right">Đã trừ</th></tr></thead>
            <tbody>
              ${allocs
                .map(
                  (a) => `
                <tr>
                  <td class="mono">#${a.batchid}</td>
                  <td>${escHtml(itemNameLabel(a.itemid))}</td>
                  <td class="mono">${escHtml(a.slot)}</td>
                  <td class="mono">${fmtDate(a.expirydate)}</td>
                  <td class="text-right mono"><strong>-${a.allocatedcount}</strong></td>
                </tr>`
                )
                .join('')}
            </tbody>
          </table>
        </div>`;
      showToast(`Đã xuất FEFO thành công đơn #${d.applyOrder.applyid}`, 'success');
    }

    const hideBtn = document.getElementById('btn-hide-dispatch-banner');
    if (hideBtn) {
      hideBtn.addEventListener('click', () => {
        box.hidden = true;
      });
    }
    await refreshAll();
  }

  document.getElementById('btn-dispatch-next').addEventListener('click', runDispatchNextOrder);
  document.getElementById('ov-btn-dispatch').addEventListener('click', async () => {
    await runDispatchNextOrder();
    activateTab('orders');
  });

  // ---------- Alerts Panel (Low Stock, Expiring, Expired) ----------
  function syncAlertSectionVisibility() {
    const v = state.alertViewFilter;
    document.getElementById('alert-sec-lowstock').hidden = v !== 'all' && v !== 'lowstock';
    document.getElementById('alert-sec-expiring').hidden = v !== 'all' && v !== 'expiring';
    document.getElementById('alert-sec-expired').hidden = v !== 'all' && v !== 'expired';

    document.getElementById('alert-card-lowstock').classList.toggle('active-filter', v === 'lowstock');
    document.getElementById('alert-card-expiring').classList.toggle('active-filter', v === 'expiring');
    document.getElementById('alert-card-expired').classList.toggle('active-filter', v === 'expired');

    const labels = {
      all: 'Đang hiển thị cả 3 nhóm cảnh báo.',
      lowstock: 'Đang lọc: Chỉ xem vật tư thiếu hàng.',
      expiring: 'Đang lọc: Chỉ xem lô sắp hết hạn.',
      expired: 'Đang lọc: Chỉ xem lô đã quá hạn.',
    };
    document.getElementById('alert-view-label').textContent = labels[v] || labels.all;
    document.getElementById('btn-alerts-show-all').hidden = v === 'all';
  }

  document.querySelectorAll('[data-alert-view]').forEach((card) => {
    card.addEventListener('click', () => {
      const target = card.dataset.alertView;
      state.alertViewFilter = state.alertViewFilter === target ? 'all' : target;
      syncAlertSectionVisibility();
    });
  });

  document.getElementById('btn-alerts-show-all').addEventListener('click', () => {
    state.alertViewFilter = 'all';
    syncAlertSectionVisibility();
  });

  function applyAlertPreset(days) {
    const todayStr = document.getElementById('alert-today').value || '2026-12-15';
    document.getElementById('alert-from').value = todayStr;
    document.getElementById('alert-to').value = shiftDaysDateInput(todayStr, days);
    refreshAlerts();
  }
  document.getElementById('btn-preset-30').addEventListener('click', () => applyAlertPreset(30));
  document.getElementById('btn-preset-60').addEventListener('click', () => applyAlertPreset(60));
  document.getElementById('btn-preset-90').addEventListener('click', () => applyAlertPreset(90));

  async function refreshAlerts() {
    const from = dateInputToInt(document.getElementById('alert-from').value, 20261201);
    const to = dateInputToInt(document.getElementById('alert-to').value, 20270131);
    const today = dateInputToInt(document.getElementById('alert-today').value, 20261215);
    const topK = Number(document.getElementById('alert-topk').value || 10);
    const onlyAvail = document.getElementById('alert-only-avail').checked;

    const res = await ApiClient.getAlerts(from, to, today, onlyAvail, topK);
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }

    const expiredBatches = res.data.expiredBatches || [];
    const expiringBatches = res.data.expiringBatches || [];
    const lows = res.data.lowStockItems || [];

    document.getElementById('alert-count-lowstock').textContent = fmtNum(lows.length);
    document.getElementById('alert-count-expiring').textContent = fmtNum(expiringBatches.length);
    document.getElementById('alert-count-expired').textContent = fmtNum(expiredBatches.length);
    document.getElementById('kpi-expiry-alerts').textContent = fmtNum(expiringBatches.length + expiredBatches.length);
    document.getElementById('nav-badge-alerts').textContent = fmtNum(lows.length + expiredBatches.length);

    // Overview Low Stock preview
    const ovLowBody = document.getElementById('ov-lowstock-tbody');
    if (lows.length === 0) {
      ovLowBody.innerHTML = '<tr><td colspan="3" class="empty-state">Tất cả vật tư đều đủ tồn kho tối thiểu.</td></tr>';
    } else {
      ovLowBody.innerHTML = lows
        .slice(0, 6)
        .map(
          (it) => `
          <tr>
            <td>
              <strong>${escHtml(it.itemname)}</strong>
              <div class="card-sub mono">#${it.itemid}</div>
            </td>
            <td class="text-right mono"><span class="badge badge-warn">${it.totalcount} / ${it.remindthreshold}</span></td>
            <td class="text-right"><button type="button" class="btn btn-primary btn-sm btn-ov-restock" data-id="${it.itemid}">Nhập thêm</button></td>
          </tr>`
        )
        .join('');
      ovLowBody.querySelectorAll('.btn-ov-restock').forEach((btn) => {
        btn.addEventListener('click', () => openInboundForItem(Number(btn.dataset.id)));
      });
    }

    // Expired table
    const expiredBody = document.getElementById('alerts-expired-tbody');
    expiredBody.innerHTML =
      expiredBatches.length === 0
        ? '<tr><td colspan="5" class="empty-state">Không có lô quá hạn trước ngày kiểm tra.</td></tr>'
        : expiredBatches
            .map(
              (b) => `
            <tr>
              <td class="mono">#${b.batchid}</td>
              <td>${escHtml(itemNameLabel(b.itemid))}</td>
              <td class="mono">${escHtml(b.slot)}</td>
              <td class="mono"><span class="badge badge-danger">${fmtDate(b.expirydate)}</span></td>
              <td class="text-right mono">${b.allowcount}</td>
            </tr>`
            )
            .join('');

    // Expiring table
    const expBody = document.getElementById('alerts-expiry-tbody');
    expBody.innerHTML =
      expiringBatches.length === 0
        ? '<tr><td colspan="6" class="empty-state">Không có lô nào trong khoảng ngày đã chọn.</td></tr>'
        : expiringBatches
            .map((b) => {
              const expired = b.expirydate < today;
              const badge = expired
                ? '<span class="badge badge-danger">Đã quá hạn</span>'
                : '<span class="badge badge-warn">Sắp hết hạn</span>';
              return `
                <tr>
                  <td class="mono">#${b.batchid}</td>
                  <td>${escHtml(itemNameLabel(b.itemid))}</td>
                  <td class="mono">${escHtml(b.slot)}</td>
                  <td class="mono">${fmtDate(b.expirydate)}</td>
                  <td class="text-right mono">${b.allowcount}</td>
                  <td>${badge}</td>
                </tr>`;
            })
            .join('');

    // Low Stock Top-K table
    const lowBody = document.getElementById('alerts-lowstock-tbody');
    lowBody.innerHTML =
      lows.length === 0
        ? '<tr><td colspan="7" class="empty-state">Không có vật tư nào dưới ngưỡng tồn.</td></tr>'
        : lows
            .map((it) => {
              const slack = it.totalcount - it.remindthreshold;
              return `
                <tr>
                  <td class="mono">#${it.itemid}</td>
                  <td><strong>${escHtml(it.itemname)}</strong></td>
                  <td>${escHtml(it.unit)}</td>
                  <td class="text-right mono">${it.totalcount}</td>
                  <td class="text-right mono">${it.remindthreshold}</td>
                  <td class="text-right mono"><span class="badge badge-danger">${slack}</span></td>
                  <td class="text-right"><button type="button" class="btn btn-primary btn-sm btn-alert-restock" data-id="${it.itemid}">Nhập bổ sung</button></td>
                </tr>`;
            })
            .join('');

    lowBody.querySelectorAll('.btn-alert-restock').forEach((btn) => {
      btn.addEventListener('click', () => openInboundForItem(Number(btn.dataset.id)));
    });
  }

  // ---------- Overview Clickable KPIs ----------
  document.getElementById('kpi-card-items').addEventListener('click', () => {
    state.stockFilter = 'all';
    syncStatusChips();
    activateTab('inventory');
    renderFilteredInventory();
  });
  document.getElementById('kpi-card-pending').addEventListener('click', () => {
    state.orderStatusFilter = 'pending';
    activateTab('orders');
    renderOrdersTable();
  });
  document.getElementById('kpi-card-lowstock').addEventListener('click', () => {
    state.stockFilter = 'low';
    syncStatusChips();
    activateTab('inventory');
    renderFilteredInventory();
  });
  document.getElementById('kpi-card-expiry').addEventListener('click', () => {
    state.alertViewFilter = 'expiring';
    activateTab('alerts');
    syncAlertSectionVisibility();
  });
  document.getElementById('ov-btn-to-alerts').addEventListener('click', () => {
    state.alertViewFilter = 'lowstock';
    activateTab('alerts');
    syncAlertSectionVisibility();
  });

  // ---------- DSA Visualizer, Self-Test & Benchmark ----------
  document.querySelectorAll('#viz-subtabs .status-tab').forEach((btn) => {
    btn.addEventListener('click', () => {
      const v = btn.dataset.vizView;
      state.vizView = v;
      document.querySelectorAll('#viz-subtabs .status-tab').forEach((b) => {
        b.classList.toggle('active', b.dataset.vizView === v);
      });
      document.getElementById('viz-sec-structures').hidden = v !== 'all' && v !== 'structures';
      document.getElementById('viz-sec-selftest').hidden = v !== 'all' && v !== 'selftest';
      document.getElementById('viz-sec-benchmark').hidden = v !== 'all' && v !== 'benchmark';
    });
  });

  async function refreshViz() {
    const res = await ApiClient.getViz(state.selectedHeapItemId || '');
    if (!res.ok) return;
    state.viz = res.data;
    const { summary, hashTable, minHeap, cancellableQueue, expiryIndex, trie } = res.data;

    document.getElementById('kpi-items').textContent = fmtNum(summary.itemCount);
    document.getElementById('kpi-units').textContent = fmtNum(summary.totalUnits);
    document.getElementById('kpi-pending').textContent = fmtNum(summary.pendingCount);
    document.getElementById('kpi-lowstock').textContent = fmtNum(summary.lowStockCount);
    document.getElementById('kpi-undo').textContent = fmtNum(summary.undoCount);
    document.getElementById('kpi-outorders').textContent = fmtNum(summary.outOrderCount);

    document.getElementById('sb-batches').textContent = `${fmtNum(summary.batchCount)} lô`;
    document.getElementById('sb-lf').textContent = `HashTable LF: ${Number(hashTable.loadFactor).toFixed(3)}`;
    document.getElementById('sb-cq').textContent = `Queue: ${cancellableQueue.isConsistent ? 'Khớp O(1)' : 'Lệch'}`;
    document.getElementById('sb-expiry').textContent = `ExpiryIndex: ${fmtNum(expiryIndex.size)} lô`;
    document.getElementById('sb-trie').textContent = `Trie: ${fmtNum(trie?.nodeCount ?? 0)} nút`;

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
      expiryIndex.size,
      trie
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
    await refreshItems(true);
    await Promise.all([refreshInboundCart(), refreshOrders(), refreshAlerts()]);
    await refreshViz();
  }

  // ---------- Form & Action Event Listeners ----------
  document.getElementById('sort-select').addEventListener('change', (e) => {
    state.sort = e.target.value;
    refreshItems(true);
  });

  document.getElementById('prefix-input').addEventListener('input', (e) => {
    state.prefixQuery = e.target.value;
    refreshItems();
  });

  document.getElementById('btn-clear-prefix').addEventListener('click', () => {
    state.prefixQuery = '';
    state.stockFilter = 'all';
    state.categoryFilter = 'all';
    document.getElementById('prefix-input').value = '';
    document.getElementById('global-search-input').value = '';
    syncStatusChips();
    renderCategoryChips();
    refreshItems();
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
    closeAllDrawers();
    state.selectedItemId = res.data.item.itemid;
    showToast(`Đã thêm vật tư #${res.data.item.itemid} vào kho`, 'success');
    await refreshAll();
    activateTab('inventory');
  });

  function readInboundForm() {
    const itemId = Number(document.getElementById('in-itemid').value);
    const slot = document.getElementById('in-slot').value.trim();
    const expiryStr = document.getElementById('in-expiry').value;
    const expiry = dateInputToInt(expiryStr, 0);
    const qty = Number(document.getElementById('in-qty').value);
    const batchIdRaw = document.getElementById('in-batchid').value.trim();
    const batchid = batchIdRaw ? Number(batchIdRaw) : 0;

    const hasErr = showFormErrors('inbound-error-summary', [
      { inputId: 'in-itemid', errorId: 'err-in-itemid', msg: !(itemId > 0) ? 'Vui lòng chọn vật tư.' : '' },
      { inputId: 'in-slot', errorId: 'err-in-slot', msg: !slot ? 'Vị trí kệ không được để trống.' : '' },
      { inputId: 'in-expiry', errorId: 'err-in-expiry', msg: !(expiry >= 20000101 && expiry <= 20991231) ? 'Vui lòng chọn hạn sử dụng hợp lệ.' : '' },
      { inputId: 'in-qty', errorId: 'err-in-qty', msg: !(qty > 0) ? 'Số lượng nhập phải lớn hơn 0.' : '' },
      { inputId: 'in-batchid', errorId: 'err-in-batchid', msg: batchIdRaw && !(batchid > 0) ? 'Mã lô phải lớn hơn 0.' : '' },
    ]);
    if (hasErr) return null;
    return { itemid: itemId, batchid, slot, expirydate: expiry, initialcount: qty };
  }

  document.getElementById('inbound-form').addEventListener('submit', async (e) => {
    e.preventDefault();
    const payload = readInboundForm();
    if (!payload) return;

    const res = await ApiClient.stageInbound(payload);
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    document.getElementById('in-slot').value = '';
    document.getElementById('in-batchid').value = '';
    showToast(`Đã đưa lô #${res.data.staged.batchid} vào phiếu nhập tạm`, 'success');
    await Promise.all([refreshInboundCart(), refreshViz()]);
  });

  document.getElementById('btn-fast-inbound').addEventListener('click', async () => {
    const payload = readInboundForm();
    if (!payload) return;

    const res = await ApiClient.inbound(payload);
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    document.getElementById('in-slot').value = '';
    document.getElementById('in-batchid').value = '';
    showToast(`Đã nhập thẳng lô #${res.data.batch.batchid} (+${payload.initialcount}) vào kho`, 'success');
    await refreshAll();
  });

  document.getElementById('btn-undo-staging').addEventListener('click', async () => {
    const res = await ApiClient.undoStagedInbound();
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    showToast(`Đã hoàn tác thao tác trên phiếu tạm cho lô #${res.data.undone.batch.batchid}`, 'success');
    await Promise.all([refreshInboundCart(), refreshViz()]);
  });

  document.getElementById('btn-commit-inbound').addEventListener('click', async () => {
    const res = await ApiClient.commitInbound();
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    showToast(`Đã chốt ${res.data.committedCount} lô từ phiếu tạm vào kho`, 'success');
    await refreshAll();
  });

  document.getElementById('btn-undo-inbound').addEventListener('click', async () => {
    const res = await ApiClient.undoInbound();
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    showToast(`Đã thu hồi lô #${res.data.undone.batch.batchid} khỏi kho`, 'success');
    await refreshAll();
  });

  function addOrderLineRow(defaultItemId = '', defaultQty = 10) {
    const container = document.getElementById('order-lines');
    const row = document.createElement('div');
    row.className = 'order-line-row';
    const opts = state.items
      .map((it) => `<option value="${it.itemid}">${escHtml(formatOptionLabel(it))}</option>`)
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
      { inputId: 'order-lines', errorId: 'err-ord-lines', msg: validLines.length === 0 ? 'Phải có ít nhất 1 dòng vật tư hợp lệ.' : '' },
    ]);
    if (hasErr) return;

    const res = await ApiClient.createOrder({ requesterid: requester, createdat, items: validLines });
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    document.getElementById('ord-requester').value = '';
    closeAllDrawers();
    showToast(`Đã tạo đơn #${res.data.order.applyid} vào hàng đợi xuất`, 'success');
    state.orderStatusFilter = 'pending';
    await refreshAll();
    activateTab('orders');
  });

  document.getElementById('alerts-form').addEventListener('submit', (e) => {
    e.preventDefault();
    refreshAlerts();
  });

  document.getElementById('viz-item-select').addEventListener('change', (e) => {
    state.selectedHeapItemId = Number(e.target.value);
    refreshViz();
  });

  document.getElementById('btn-run-selftest').addEventListener('click', async () => {
    const btn = document.getElementById('btn-run-selftest');
    const badge = document.getElementById('selftest-badge');
    const resBox = document.getElementById('selftest-results');
    btn.disabled = true;
    btn.textContent = 'Đang chạy Self-Test C++...';
    const res = await ApiClient.runSelfTest();
    btn.disabled = false;
    btn.textContent = 'Chạy Self-Test DSA (4/4)';

    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    const { allPassed, passedCount, totalCount, tests } = res.data;
    badge.className = allPassed ? 'badge badge-ok' : 'badge badge-danger';
    badge.textContent = `${passedCount}/${totalCount} PASS`;

    resBox.innerHTML = `<div class="selftest-list">${(tests || [])
      .map(
        (t) => `
      <div class="selftest-item">
        <div>
          <strong>${escHtml(t.name)}</strong>
          <div class="card-sub">${escHtml(t.detail)}</div>
        </div>
        <span class="badge ${t.passed ? 'badge-ok' : 'badge-danger'}">${t.passed ? 'PASS' : 'FAIL'}</span>
      </div>`
      )
      .join('')}</div>`;
    showToast(`Self-Test hoàn tất: ${passedCount}/${totalCount} PASS`, allPassed ? 'success' : 'error');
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
    showToast('Đã đo xong Benchmark 10k & 100k trực tiếp từ C++', 'success');
  });

  document.getElementById('btn-save-csv').addEventListener('click', async () => {
    const res = await ApiClient.saveCsv();
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    showToast(`Đã lưu ${res.data.itemCount} vật tư & ${res.data.batchCount} lô ra file CSV`, 'success');
  });

  document.getElementById('btn-reset-csv').addEventListener('click', async () => {
    const res = await ApiClient.resetCsv();
    if (!res.ok) {
      showToast(res.error, 'error');
      return;
    }
    showToast('Đã nạp lại dữ liệu gốc từ file CSV', 'success');
    closeAllDrawers();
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
