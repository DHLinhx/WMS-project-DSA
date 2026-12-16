const ApiClient = (() => {
  async function request(method, path, bodyObj) {
    const opts = {
      method,
      headers: { Accept: 'application/json' },
    };
    if (bodyObj !== undefined) {
      opts.headers['Content-Type'] = 'application/json; charset=utf-8';
      opts.body = JSON.stringify(bodyObj);
    }

    try {
      const resp = await fetch(path, opts);
      const text = await resp.text();
      let data = null;
      try {
        data = text ? JSON.parse(text) : {};
      } catch {
        data = { raw: text };
      }
      if (!resp.ok) {
        return {
          ok: false,
          status: resp.status,
          data,
          error: (data && data.error) || `Lỗi HTTP ${resp.status}`,
        };
      }
      return { ok: true, status: resp.status, data, error: null };
    } catch (err) {
      return {
        ok: false,
        status: 0,
        data: null,
        error: `Không kết nối được server C++ (${err.message})`,
      };
    }
  }

  return {
    health: () => request('GET', '/api/health'),
    getItems: (sort = 'id') => request('GET', `/api/items?sort=${encodeURIComponent(sort)}`),
    prefixItems: (q) => request('GET', `/api/items/prefix?q=${encodeURIComponent(q)}`),
    getItem: (id) => request('GET', `/api/items/${encodeURIComponent(id)}`),
    createItem: (payload) => request('POST', '/api/items', payload),
    getBatches: (itemId = '') =>
      request('GET', itemId ? `/api/batches?itemid=${encodeURIComponent(itemId)}` : '/api/batches'),
    inbound: (payload) => request('POST', '/api/inbound', payload),
    undoInbound: () => request('POST', '/api/inbound/undo', {}),
    getUndoStack: () => request('GET', '/api/inbound/stack'),
    getOrders: () => request('GET', '/api/orders'),
    createOrder: (payload) => request('POST', '/api/orders', payload),
    cancelOrder: (applyId) => request('POST', `/api/orders/${encodeURIComponent(applyId)}/cancel`, {}),
    dispatchOrder: (outdate) => request('POST', '/api/orders/dispatch', { outdate }),
    getAlerts: (from, to, today, onlyAvailable) =>
      request(
        'GET',
        `/api/alerts?from=${encodeURIComponent(from)}&to=${encodeURIComponent(to)}&today=${encodeURIComponent(today)}&onlyAvailable=${onlyAvailable ? 1 : 0}`
      ),
    getViz: (itemId) =>
      request('GET', itemId ? `/api/viz?itemid=${encodeURIComponent(itemId)}` : '/api/viz'),
    getBenchmark: () => request('GET', '/api/benchmark'),
    runBenchmark: () => request('POST', '/api/benchmark/run', {}),
    saveCsv: () => request('POST', '/api/save', {}),
    resetCsv: () => request('POST', '/api/reset', {}),
  };
})();
