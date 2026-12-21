const DsaVisualizer = (() => {
  function escHtml(v) {
    return String(v ?? '')
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;');
  }

  function fmtDate(yyyymmdd) {
    const s = String(yyyymmdd || '');
    if (s.length !== 8) return s;
    return `${s.slice(0, 4)}-${s.slice(4, 6)}-${s.slice(6, 8)}`;
  }

  function dateInputToInt(dateStr, fallback = 20261215) {
    if (!dateStr) return fallback;
    const digits = String(dateStr).replace(/-/g, '').trim();
    const num = Number(digits);
    return Number.isInteger(num) && num >= 20000101 && num <= 20991231 ? num : fallback;
  }

  function intToDateInput(yyyymmdd) {
    const s = String(yyyymmdd || '');
    if (s.length !== 8) return '';
    return `${s.slice(0, 4)}-${s.slice(4, 6)}-${s.slice(6, 8)}`;
  }

  function shiftDaysDateInput(baseDateStr, days) {
    const iso = baseDateStr && /^\d{4}-\d{2}-\d{2}$/.test(baseDateStr) ? baseDateStr : '2026-12-15';
    const parts = iso.split('-').map(Number);
    const dt = new Date(Date.UTC(parts[0], parts[1] - 1, parts[2]));
    dt.setUTCDate(dt.getUTCDate() + days);
    return dt.toISOString().slice(0, 10);
  }

  function fmtNum(n) {
    return Number(n || 0).toLocaleString('en-US');
  }

  function renderMinHeap(svgEl, arrayEl, detailEl, badgeEl, heapData) {
    if (!heapData || !heapData.nodes || heapData.nodes.length === 0) {
      svgEl.innerHTML = `<div class="empty-state">MinHeap của vật tư #${escHtml(heapData?.itemid ?? '')} đang rỗng (chưa có lô khả dụng).</div>`;
      arrayEl.innerHTML = '';
      detailEl.innerHTML = '<p class="card-sub">Hãy nhập thêm lô cho vật tư này ở mục Nhập kho theo lô để quan sát cây MinHeap.</p>';
      if (badgeEl) {
        badgeEl.className = 'badge badge-info';
        badgeEl.textContent = 'Heap rỗng (size = 0)';
      }
      return;
    }

    if (badgeEl) {
      badgeEl.className = heapData.isValidHeap ? 'badge badge-ok' : 'badge badge-danger';
      badgeEl.textContent = heapData.isValidHeap
        ? `isValidHeap = true (${heapData.size} nút)`
        : `Vi phạm Heap (${heapData.size} nút)`;
    }

    const nodes = heapData.nodes;
    const count = nodes.length;
    const levels = Math.floor(Math.log2(count)) + 1;
    const maxLeaves = Math.pow(2, levels - 1);
    const nodeW = 136;
    const nodeH = 64;
    const width = Math.max(580, maxLeaves * 152 + 40);
    const levelH = 96;
    const height = Math.max(206, levels * levelH + 28);

    const coords = nodes.map((n, idx) => {
      const lv = Math.floor(Math.log2(idx + 1));
      const posInLv = idx - (Math.pow(2, lv) - 1);
      const slotsInLv = Math.pow(2, lv);
      const stepX = width / slotsInLv;
      return {
        ...n,
        x: stepX * (posInLv + 0.5),
        y: 42 + lv * levelH,
      };
    });

    let edgesSvg = '';
    for (let i = 0; i < count; i++) {
      const parent = coords[i];
      const leftIdx = 2 * i + 1;
      const rightIdx = 2 * i + 2;
      if (leftIdx < count) {
        const ch = coords[leftIdx];
        edgesSvg += `<line x1="${parent.x}" y1="${parent.y + nodeH / 2}" x2="${ch.x}" y2="${ch.y - nodeH / 2}" stroke="#94A3B8" stroke-width="1.75" />`;
      }
      if (rightIdx < count) {
        const ch = coords[rightIdx];
        edgesSvg += `<line x1="${parent.x}" y1="${parent.y + nodeH / 2}" x2="${ch.x}" y2="${ch.y - nodeH / 2}" stroke="#94A3B8" stroke-width="1.75" />`;
      }
    }

    let nodesSvg = '';
    coords.forEach((n) => {
      const isRoot = n.index === 0;
      const fill = isRoot ? '#ECFDF5' : '#FFFFFF';
      const stroke = isRoot ? '#047857' : '#CBD5E1';
      nodesSvg += `
        <g class="heap-node-group" data-idx="${n.index}" tabindex="0" role="button" aria-label="Nút ${n.index}, lô ${n.batchid}, hạn ${fmtDate(n.expirydate)}, tồn ${n.allowcount}">
          <rect x="${n.x - nodeW / 2}" y="${n.y - nodeH / 2}" width="${nodeW}" height="${nodeH}" rx="10" fill="${fill}" stroke="${stroke}" stroke-width="${isRoot ? 2 : 1.4}" />
          <text x="${n.x}" y="${n.y - 11}" text-anchor="middle" font-family="JetBrains Mono, monospace" font-size="11.5" font-weight="700" fill="${isRoot ? '#065F46' : '#0F172A'}">[${n.index}] #${n.batchid}${isRoot ? ' · FEFO' : ''}</text>
          <text x="${n.x}" y="${n.y + 6}" text-anchor="middle" font-family="JetBrains Mono, monospace" font-size="11" fill="#0F172A">${fmtDate(n.expirydate)}</text>
          <text x="${n.x}" y="${n.y + 22}" text-anchor="middle" font-family="Plus Jakarta Sans, sans-serif" font-size="10.5" fill="#475569">Kệ ${escHtml(n.slot)} · SL ${n.allowcount}</text>
        </g>`;
    });

    svgEl.innerHTML = `<svg width="${width}" height="${height}" viewBox="0 0 ${width} ${height}" role="img" aria-label="Cây MinHeap FEFO cho vật tư ${escHtml(heapData.itemname)}">${edgesSvg}${nodesSvg}</svg>`;

    arrayEl.innerHTML = nodes
      .map(
        (n) => `
      <button type="button" class="heap-cell ${n.index === 0 ? 'root' : ''}" data-idx="${n.index}">
        <div><strong>[${n.index}]</strong> Lô #${n.batchid}</div>
        <div>${fmtDate(n.expirydate)} &middot; SL ${n.allowcount}</div>
      </button>`
      )
      .join('');

    function selectIndex(idx) {
      const n = nodes[idx];
      if (!n) return;
      const pTxt = n.parentIndex >= 0 ? `[${n.parentIndex}] (Lô #${nodes[n.parentIndex].batchid})` : 'Không (Đang là gốc FEFO)';
      const lTxt = n.leftIndex >= 0 ? `[${n.leftIndex}] (Lô #${nodes[n.leftIndex].batchid})` : 'Không có';
      const rTxt = n.rightIndex >= 0 ? `[${n.rightIndex}] (Lô #${nodes[n.rightIndex].batchid})` : 'Không có';
      detailEl.innerHTML = `
        <div class="metric-grid-2" style="margin-bottom:0;">
          <div class="metric-pill">
            <strong>Chỉ số mảng MinHeap</strong>
            <span>index = ${n.index} &bull; Batch #${n.batchid} (Kệ ${escHtml(n.slot)})</span>
          </div>
          <div class="metric-pill">
            <strong>Hạn sử dụng &amp; Tồn</strong>
            <span>${fmtDate(n.expirydate)} &bull; còn ${n.allowcount}/${n.initialcount}</span>
          </div>
          <div class="metric-pill">
            <strong>Nút Cha: (i - 1) / 2</strong>
            <span>${escHtml(pTxt)}</span>
          </div>
          <div class="metric-pill">
            <strong>Con trái (2i+1) / Con phải (2i+2)</strong>
            <span>${escHtml(lTxt)} | ${escHtml(rTxt)}</span>
          </div>
        </div>`;
    }

    svgEl.querySelectorAll('.heap-node-group').forEach((g) => {
      const idx = Number(g.dataset.idx);
      g.addEventListener('click', () => selectIndex(idx));
      g.addEventListener('keydown', (e) => {
        if (e.key === 'Enter' || e.key === ' ') {
          e.preventDefault();
          selectIndex(idx);
        }
      });
    });
    arrayEl.querySelectorAll('.heap-cell').forEach((btn) => {
      btn.addEventListener('click', () => selectIndex(Number(btn.dataset.idx)));
    });
    selectIndex(0);
  }

  function renderCancellableQueue(svgEl, badgeEl, cqData) {
    const items = cqData?.items || [];
    if (badgeEl) {
      badgeEl.className = cqData?.isConsistent ? 'badge badge-ok' : 'badge badge-danger';
      badgeEl.textContent = `list=${cqData?.listSize ?? 0}, map=${cqData?.mapSize ?? 0} (${cqData?.isConsistent ? 'Khớp 100%' : 'Lệch'})`;
    }

    if (items.length === 0) {
      svgEl.innerHTML = '<div class="empty-state">CancellableQueue rỗng: HEAD &rarr; NULL &larr; TAIL (0 đơn chờ duyệt).</div>';
      return;
    }

    const colW = 140;
    const nodeW = 108;
    const width = Math.max(440, items.length * colW + 24);
    const height = 212;
    const topY = 22;
    const botY = 128;

    const defs = `
      <defs>
        <marker id="arrowInk" markerWidth="8" markerHeight="8" refX="7" refY="4" orient="auto">
          <path d="M0,1 L7,4 L0,7 Z" fill="#1E293B" />
        </marker>
        <marker id="arrowMuted" markerWidth="7" markerHeight="7" refX="6" refY="3.5" orient="auto">
          <path d="M0,1 L6,3.5 L0,6 Z" fill="#64748B" />
        </marker>
      </defs>`;

    let elements = '';
    items.forEach((entry, idx) => {
      const x = 18 + idx * colW;
      const centerX = x + nodeW / 2;
      const ord = entry.value || {};
      elements += `
        <rect x="${x + 6}" y="${topY}" width="96" height="46" rx="8" fill="#1E293B" />
        <text x="${centerX}" y="${topY + 19}" text-anchor="middle" font-family="JetBrains Mono, monospace" font-size="11" font-weight="700" fill="#A7F3D0">Key: ${escHtml(entry.id)}</text>
        <text x="${centerX}" y="${topY + 35}" text-anchor="middle" font-family="Plus Jakarta Sans, sans-serif" font-size="10" fill="#CBD5E1">Hash &rarr; Node*</text>
        <line x1="${centerX}" y1="${topY + 46}" x2="${centerX}" y2="${botY - 6}" stroke="#1E293B" stroke-width="1.5" stroke-dasharray="4 3" marker-end="url(#arrowInk)" />
      `;
      const isHead = idx === 0;
      elements += `
        <rect x="${x}" y="${botY}" width="${nodeW}" height="60" rx="10" fill="${isHead ? '#ECFDF5' : '#FFFFFF'}" stroke="${isHead ? '#047857' : '#CBD5E1'}" stroke-width="${isHead ? 2 : 1.4}" />
        <text x="${centerX}" y="${botY + 19}" text-anchor="middle" font-family="JetBrains Mono, monospace" font-size="11" font-weight="700" fill="${isHead ? '#065F46' : '#0F172A'}">#${escHtml(ord.applyid)}${isHead ? ' (HEAD)' : ''}</text>
        <text x="${centerX}" y="${botY + 35}" text-anchor="middle" font-family="Plus Jakarta Sans, sans-serif" font-size="10" fill="#0F172A">${escHtml(ord.requesterid)}</text>
        <text x="${centerX}" y="${botY + 50}" text-anchor="middle" font-family="JetBrains Mono, monospace" font-size="9.8" fill="#475569">${(ord.items || []).length} dòng VT</text>
      `;

      if (idx + 1 < items.length) {
        const nextX = 18 + (idx + 1) * colW;
        elements += `
          <line x1="${x + nodeW}" y1="${botY + 23}" x2="${nextX - 4}" y2="${botY + 23}" stroke="#1E293B" stroke-width="1.6" marker-end="url(#arrowInk)" />
          <line x1="${nextX}" y1="${botY + 38}" x2="${x + nodeW + 4}" y2="${botY + 38}" stroke="#64748B" stroke-width="1.3" marker-end="url(#arrowMuted)" />
        `;
      }
    });

    svgEl.innerHTML = `<svg width="${width}" height="${height}" viewBox="0 0 ${width} ${height}" role="img" aria-label="Sơ đồ CancellableQueue kết hợp HashTable và DoublyLinkedList">${defs}${elements}</svg>`;
  }

  function renderHashTableStats(containerEl, htData, expiryCount, trieData) {
    if (!htData) return;
    const lf = Number(htData.loadFactor || 0);
    const pct = Math.min(100, Math.round(lf * 100));
    const overThreshold = lf > 0.75;
    containerEl.innerHTML = `
      <div class="metric-grid-2">
        <div class="metric-pill">
          <strong>HashTable (vật tư / bucket)</strong>
          <span>${fmtNum(htData.size)} mục / ${fmtNum(htData.bucketCount)} buckets</span>
        </div>
        <div class="metric-pill">
          <strong>Hệ số tải (Load Factor)</strong>
          <span>${lf.toFixed(4)} / ngưỡng 0.7500</span>
        </div>
        <div class="metric-pill">
          <strong>ExpiryIndex (Red-Black Tree)</strong>
          <span>${fmtNum(expiryCount)} lô được đánh chỉ mục</span>
        </div>
        <div class="metric-pill">
          <strong>Trie Tìm Tiền Tố</strong>
          <span>${fmtNum(trieData?.size ?? htData.size)} tên &bull; ${fmtNum(trieData?.nodeCount ?? 0)} nút</span>
        </div>
      </div>
      <div style="margin-top: 8px;">
        <div style="display:flex; justify-content:space-between; font-size:0.78rem; color: var(--ink-muted);">
          <span>Tải HashTable hiện tại (${pct}%)</span>
          <span>Mức Rehash: 75%</span>
        </div>
        <div class="meter-track" role="progressbar" aria-valuenow="${pct}" aria-valuemin="0" aria-valuemax="100" aria-label="Load factor của HashTable">
          <div class="meter-fill" style="width:${pct}%; background:${overThreshold ? '#D97706' : '#047857'};"></div>
          <div class="meter-threshold" title="Ngưỡng Rehash 0.75"></div>
        </div>
      </div>
    `;
  }

  function renderBenchmark(svgEl, tbodyEl, rows, scaleFilter) {
    const filtered = (rows || []).filter(
      (r) => scaleFilter === 'all' || String(r.scale) === String(scaleFilter)
    );

    if (filtered.length === 0) {
      svgEl.innerHTML = '<div class="empty-state">Chưa có dữ liệu Benchmark. Hãy bấm "Chạy lại Benchmark C++" để đo thực nghiệm.</div>';
      tbodyEl.innerHTML = '';
      return;
    }

    tbodyEl.innerHTML = filtered
      .map(
        (r) => `
      <tr>
        <td class="mono">${fmtNum(r.scale)}</td>
        <td class="mono">${escHtml(r.task)}</td>
        <td class="text-right mono">${Number(r.naiveMs).toFixed(3)}</td>
        <td class="text-right mono">${Number(r.dsaMs).toFixed(3)}</td>
        <td class="text-right"><span class="badge ${r.speedup >= 2 ? 'badge-ok' : 'badge-neutral'} mono">${Number(r.speedup).toFixed(1)}x</span></td>
      </tr>`
      )
      .join('');

    const labelW = 225;
    const barMaxW = 340;
    const rightPad = 240;
    const width = labelW + barMaxW + rightPad;
    const rowH = 56;
    const height = filtered.length * rowH + 46;

    const maxLog = Math.max(
      1,
      ...filtered.map((r) => Math.log10(Math.max(0.001, Number(r.naiveMs)) + 1)),
      ...filtered.map((r) => Math.log10(Math.max(0.001, Number(r.dsaMs)) + 1))
    );

    let svgBody = `
      <g transform="translate(${labelW}, 16)" font-family="Plus Jakarta Sans, sans-serif" font-size="11.5" font-weight="600">
        <rect x="0" y="-9" width="12" height="12" rx="3" fill="#CBD5E1" />
        <text x="18" y="1" fill="#475569">Naive O(n) (ms)</text>
        <rect x="140" y="-9" width="12" height="12" rx="3" fill="#047857" />
        <text x="158" y="1" fill="#0F172A">DSA tối ưu (ms) — Thang log10 để thấy rõ mức 0.02 ms</text>
      </g>
    `;

    filtered.forEach((r, idx) => {
      const y = 38 + idx * rowH;
      const naiveLog = Math.log10(Math.max(0.001, Number(r.naiveMs)) + 1);
      const dsaLog = Math.log10(Math.max(0.001, Number(r.dsaMs)) + 1);
      const naiveW = Math.max(6, (naiveLog / maxLog) * barMaxW);
      const dsaW = Math.max(6, (dsaLog / maxLog) * barMaxW);

      const dsaLabel = `${Number(r.dsaMs).toFixed(3)} ms`;
      const textX = labelW + dsaW + 8;
      const msTextReserve = Math.max(76, dsaLabel.length * 7.2 + 16);
      const badgeX = textX + msTextReserve;
      const isFast = Number(r.speedup) >= 2;
      const badgeFill = isFast ? '#D1FAE5' : '#F1F5F9';
      const badgeInk = isFast ? '#065F46' : '#334155';

      svgBody += `
        <text x="8" y="${y + 15}" font-family="JetBrains Mono, monospace" font-size="11" font-weight="700" fill="#0F172A">${escHtml(r.task)}</text>
        <text x="8" y="${y + 31}" font-family="Plus Jakarta Sans, sans-serif" font-size="10.5" fill="#64748B">Quy mô ${fmtNum(r.scale)} mục</text>

        <rect x="${labelW}" y="${y + 4}" width="${naiveW.toFixed(1)}" height="14" rx="4" fill="#CBD5E1" />
        <text x="${labelW + naiveW + 8}" y="${y + 15}" font-family="JetBrains Mono, monospace" font-size="10.5" fill="#475569">${Number(r.naiveMs).toFixed(3)} ms</text>

        <rect x="${labelW}" y="${y + 22}" width="${dsaW.toFixed(1)}" height="14" rx="4" fill="#047857" />
        <text x="${textX}" y="${y + 33}" font-family="JetBrains Mono, monospace" font-size="10.5" font-weight="700" fill="#0F172A">${dsaLabel}</text>
        <rect x="${badgeX}" y="${y + 21}" width="66" height="16" rx="8" fill="${badgeFill}" />
        <text x="${badgeX + 33}" y="${y + 33}" text-anchor="middle" font-family="JetBrains Mono, monospace" font-size="10" font-weight="700" fill="${badgeInk}">${Number(r.speedup).toFixed(1)}x</text>
      `;
    });

    svgEl.innerHTML = `<svg width="${width}" height="${height}" viewBox="0 0 ${width} ${height}" role="img" aria-label="Biểu đồ thanh ngang so sánh hiệu năng Naive và DSA">${svgBody}</svg>`;
  }

  return {
    escHtml,
    fmtDate,
    dateInputToInt,
    intToDateInput,
    shiftDaysDateInput,
    fmtNum,
    renderMinHeap,
    renderCancellableQueue,
    renderHashTableStats,
    renderBenchmark,
  };
})();
