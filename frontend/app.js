/* ═══════════════════════════════════════════════════════════════════════════════
 * app.js — UI Controller for the Trading Dashboard
 *
 * Connects the MatchingEngine to all DOM panels, draws canvas charts,
 * handles user interaction, and manages tab navigation.
 * ═══════════════════════════════════════════════════════════════════════════════ */

(function () {
    'use strict';

    // ── Globals ──────────────────────────────────────────────────────────────
    const engine = new MatchingEngine();
    const persist = new PersistentOrderBook();
    let currentType = 'BUY';

    // ── DOM References ───────────────────────────────────────────────────────
    const $ = id => document.getElementById(id);

    // Header
    const elClock = $('clock'), elDate = $('date');

    // Order entry
    const elSymbol = $('inputSymbol'), elPrice = $('inputPrice'), elQty = $('inputQty');
    const btnBuy = $('btnBuy'), btnSell = $('btnSell'), btnSubmit = $('btnSubmit');
    const btnCancel = $('btnCancel'), elCancelId = $('inputCancelId');

    // Book
    const elBidRows = $('bidRows'), elAskRows = $('askRows');
    const elSpread = $('spreadValue'), elBookSymbol = $('bookSymbol');

    // Analytics
    const elBestBid = $('metricBestBid'), elBestAsk = $('metricBestAsk');
    const elMetricSpread = $('metricSpread'), elVWAP = $('metricVWAP');
    const elVolume = $('metricVolume'), elTradeCount = $('metricTradeCount');
    const elFlowBar = $('flowBar'), elFlowValue = $('flowValue');
    const elRangeLo = $('rangeLo'), elRangeHi = $('rangeHi'), elRangeResult = $('rangeResult');

    // Trade feed
    const elFeedRows = $('feedRows'), elFeedCount = $('feedCount');

    // Quick stats
    const elActiveOrders = $('statActiveOrders'), elTotalTrades = $('statTotalTrades');

    // Charts (canvas)
    const cvPrice = $('priceChart'), cvVolume = $('volumeChart');
    const cvLatency = $('chartLatency'), cvThroughput = $('chartThroughput');
    const cvHeap = $('chartHeap'), cvMemory = $('chartMemory');

    // Tabs
    const tabs = document.querySelectorAll('.tab');
    const views = { trading: $('viewTrading'), benchmark: $('viewBenchmark'), persistent: $('viewPersistent') };

    // ── Clock ────────────────────────────────────────────────────────────────
    function updateClock() {
        const now = new Date();
        elClock.textContent = now.toLocaleTimeString('en-US', { hour12: false });
        elDate.textContent = now.toLocaleDateString('en-US', { weekday: 'short', year: 'numeric', month: 'short', day: 'numeric' });
    }
    setInterval(updateClock, 1000);
    updateClock();

    // ── Tab Navigation ───────────────────────────────────────────────────────
    tabs.forEach(tab => {
        tab.addEventListener('click', () => {
            tabs.forEach(t => t.classList.remove('active'));
            tab.classList.add('active');
            Object.values(views).forEach(v => v.classList.add('hidden'));
            views[tab.dataset.tab].classList.remove('hidden');
        });
    });

    // ── Type Toggle ──────────────────────────────────────────────────────────
    btnBuy.addEventListener('click', () => setType('BUY'));
    btnSell.addEventListener('click', () => setType('SELL'));

    function setType(type) {
        currentType = type;
        btnBuy.classList.toggle('active', type === 'BUY');
        btnSell.classList.toggle('active', type === 'SELL');
        btnSubmit.className = 'btn-submit ' + (type === 'BUY' ? 'buy-mode' : 'sell-mode');
        btnSubmit.innerHTML = `<span class="btn-glow"></span>${type === 'BUY' ? '⬆ SUBMIT BUY' : '⬇ SUBMIT SELL'}`;
    }
    setType('BUY');

    // ── Submit Order ─────────────────────────────────────────────────────────
    btnSubmit.addEventListener('click', () => {
        const price = parseFloat(elPrice.value);
        const qty = parseInt(elQty.value);
        const symbol = elSymbol.value.toUpperCase().trim();

        if (!price || price <= 0) return toast('Invalid price', 'error');
        if (!qty || qty <= 0) return toast('Invalid quantity', 'error');
        if (!symbol) return toast('Enter a symbol', 'error');

        const result = engine.submitOrder(currentType, price, qty, symbol);
        elBookSymbol.textContent = symbol;

        if (result.trades.length > 0) {
            toast(`${result.trades.length} trade(s) executed!`, 'success');
            addTradesToFeed(result.trades);
        }
        if (result.resting) {
            toast(`Order #${result.orderId} resting (${currentType} ${qty}@${price.toFixed(2)})`, 'info');
        }

        refreshAll();
    });

    // ── Cancel Order ─────────────────────────────────────────────────────────
    btnCancel.addEventListener('click', () => {
        const id = parseInt(elCancelId.value);
        if (!id) return toast('Enter order ID', 'error');
        if (engine.cancelOrder(id)) {
            toast(`Order #${id} cancelled`, 'info');
            refreshAll();
        } else {
            toast(`Order #${id} not found`, 'error');
        }
        elCancelId.value = '';
    });

    // ── Range Volume Query ───────────────────────────────────────────────────
    $('btnRange').addEventListener('click', () => {
        const lo = parseFloat(elRangeLo.value), hi = parseFloat(elRangeHi.value);
        if (isNaN(lo) || isNaN(hi)) return toast('Enter price range', 'error');
        const vol = engine.rangeVolume(lo, hi);
        elRangeResult.textContent = `Volume: ${vol.toLocaleString()} shares`;
    });

    // ── Refresh All Panels ───────────────────────────────────────────────────
    function refreshAll() {
        refreshBook();
        refreshAnalytics();
        refreshQuickStats();
        drawPriceChart();
        drawVolumeChart();
    }

    // ── Refresh Order Book ───────────────────────────────────────────────────
    function refreshBook() {
        const bids = engine.getSortedBids();
        const asks = engine.getSortedAsks();
        const bestBid = engine.bestBid();
        const bestAsk = engine.bestAsk();

        // Bids (right-aligned, price on right)
        if (bids.length === 0) {
            elBidRows.innerHTML = '<div class="empty-book">No bids</div>';
        } else {
            elBidRows.innerHTML = bids.slice(0, 15).map((b, i) => {
                const best = i === 0 ? ' best' : '';
                const depthPct = Math.min(100, (b.qty / Math.max(1, bids[0].qty)) * 100);
                return `<div class="book-row bid-row${best}" style="--depth:${depthPct}%">
                    <span>${b.orders}</span>
                    <span>${b.qty.toLocaleString()}</span>
                    <span class="col-price">${b.price.toFixed(2)}</span>
                </div>`;
            }).join('');
        }

        // Asks
        if (asks.length === 0) {
            elAskRows.innerHTML = '<div class="empty-book">No asks</div>';
        } else {
            elAskRows.innerHTML = asks.slice(0, 15).map((a, i) => {
                const best = i === 0 ? ' best' : '';
                const depthPct = Math.min(100, (a.qty / Math.max(1, asks[0].qty)) * 100);
                return `<div class="book-row ask-row${best}" style="--depth:${depthPct}%">
                    <span class="col-price">${a.price.toFixed(2)}</span>
                    <span>${a.qty.toLocaleString()}</span>
                    <span>${a.orders}</span>
                </div>`;
            }).join('');
        }

        // Spread
        const spread = engine.spread();
        elSpread.textContent = spread !== null ? `$${spread}` : '--';

        // Depth bars
        document.querySelectorAll('.bid-row').forEach(row => {
            const pct = row.style.getPropertyValue('--depth');
            row.style.setProperty('--bar-width', pct);
        });
        document.querySelectorAll('.ask-row').forEach(row => {
            const pct = row.style.getPropertyValue('--depth');
            row.style.setProperty('--bar-width', pct);
        });
    }

    // ── Refresh Analytics ────────────────────────────────────────────────────
    function refreshAnalytics() {
        const bestBid = engine.bestBid();
        const bestAsk = engine.bestAsk();
        const spread = engine.spread();

        elBestBid.textContent = bestBid !== null ? `$${bestBid.toFixed(2)}` : '--';
        elBestAsk.textContent = bestAsk !== null ? `$${bestAsk.toFixed(2)}` : '--';
        elMetricSpread.textContent = spread !== null ? `$${spread}` : '--';
        elVWAP.textContent = engine.tradeLog.length > 0 ? `$${engine.vwap().toFixed(2)}` : '--';
        elVolume.textContent = engine.totalVolume().toLocaleString();
        elTradeCount.textContent = engine.tradeLog.length.toLocaleString();

        // Order flow imbalance
        const ofi = engine.orderFlowImbalance();
        const pct = ((ofi + 1) / 2 * 100);
        elFlowBar.style.width = pct + '%';
        elFlowValue.textContent = ofi.toFixed(3);
    }

    // ── Quick Stats ──────────────────────────────────────────────────────────
    function refreshQuickStats() {
        elActiveOrders.textContent = engine.activeOrderCount();
        elTotalTrades.textContent = engine.tradeLog.length;
    }

    // ── Add Trades to Feed ───────────────────────────────────────────────────
    function addTradesToFeed(trades) {
        if (elFeedRows.querySelector('.empty-feed')) elFeedRows.innerHTML = '';

        for (const t of trades) {
            const row = document.createElement('div');
            row.className = 'feed-row new-trade';
            const time = t.timestamp.toLocaleTimeString('en-US', { hour12: false, fractionalSecondDigits: 3 });
            row.innerHTML = `
                <span>${time}</span>
                <span>#${t.id}</span>
                <span style="color:var(--green)">#${t.buyOrderId}</span>
                <span style="color:var(--red)">#${t.sellOrderId}</span>
                <span>${t.symbol}</span>
                <span style="color:var(--cyan);font-weight:700">$${t.price.toFixed(2)}</span>
                <span>${t.quantity.toLocaleString()}</span>
                <span><span class="${t.buyOrderId < t.sellOrderId ? 'buy-tag' : 'sell-tag'}">${t.buyOrderId < t.sellOrderId ? 'BUY' : 'SELL'}</span></span>
            `;
            elFeedRows.prepend(row);

            // Remove flash after animation
            setTimeout(() => row.classList.remove('new-trade'), 800);
        }

        elFeedCount.textContent = `${engine.tradeLog.length} trades`;

        // Keep max 100 rows
        while (elFeedRows.children.length > 100) elFeedRows.removeChild(elFeedRows.lastChild);
    }

    // ── Canvas Charts ────────────────────────────────────────────────────────

    function drawPriceChart() {
        const ctx = cvPrice.getContext('2d');
        const w = cvPrice.width, h = cvPrice.height;
        ctx.clearRect(0, 0, w, h);

        const data = engine.priceHistory.slice(-60);
        if (data.length < 2) {
            ctx.fillStyle = '#6b7a94';
            ctx.font = '11px Inter'; ctx.textAlign = 'center';
            ctx.fillText('Trade to see price chart', w / 2, h / 2);
            return;
        }

        const min = Math.min(...data) * 0.998;
        const max = Math.max(...data) * 1.002;
        const range = max - min || 1;

        // Grid
        ctx.strokeStyle = 'rgba(40,60,100,0.3)'; ctx.lineWidth = 0.5;
        for (let i = 0; i < 5; i++) {
            const y = (i / 4) * h;
            ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(w, y); ctx.stroke();
        }

        // Line
        ctx.beginPath();
        ctx.strokeStyle = '#00d4ff'; ctx.lineWidth = 2;
        data.forEach((p, i) => {
            const x = (i / (data.length - 1)) * w;
            const y = h - ((p - min) / range) * (h - 20) - 10;
            i === 0 ? ctx.moveTo(x, y) : ctx.lineTo(x, y);
        });
        ctx.stroke();

        // Gradient fill
        ctx.lineTo(w, h); ctx.lineTo(0, h); ctx.closePath();
        const grad = ctx.createLinearGradient(0, 0, 0, h);
        grad.addColorStop(0, 'rgba(0,212,255,0.15)');
        grad.addColorStop(1, 'rgba(0,212,255,0)');
        ctx.fillStyle = grad; ctx.fill();

        // Current price dot
        const lastY = h - ((data[data.length - 1] - min) / range) * (h - 20) - 10;
        ctx.fillStyle = '#00d4ff';
        ctx.beginPath(); ctx.arc(w, lastY, 4, 0, Math.PI * 2); ctx.fill();
        ctx.fillStyle = 'rgba(0,212,255,0.3)';
        ctx.beginPath(); ctx.arc(w, lastY, 8, 0, Math.PI * 2); ctx.fill();
    }

    function drawVolumeChart() {
        const ctx = cvVolume.getContext('2d');
        const w = cvVolume.width, h = cvVolume.height;
        ctx.clearRect(0, 0, w, h);

        const bids = engine.getSortedBids().slice(0, 8);
        const asks = engine.getSortedAsks().slice(0, 8);
        const all = [...bids.map(b => ({ ...b, side: 'bid' })).reverse(), ...asks.map(a => ({ ...a, side: 'ask' }))];

        if (all.length === 0) {
            ctx.fillStyle = '#6b7a94'; ctx.font = '11px Inter'; ctx.textAlign = 'center';
            ctx.fillText('Add orders to see volume', w / 2, h / 2);
            return;
        }

        const maxQty = Math.max(...all.map(a => a.qty), 1);
        const barW = Math.max(6, (w - 20) / all.length - 4);

        all.forEach((item, i) => {
            const barH = (item.qty / maxQty) * (h - 25);
            const x = 10 + i * (barW + 4);
            const y = h - barH - 15;

            const color = item.side === 'bid' ? 'rgba(0,255,136,' : 'rgba(255,51,102,';

            // Bar
            const grad = ctx.createLinearGradient(x, y, x, h - 15);
            grad.addColorStop(0, color + '0.7)');
            grad.addColorStop(1, color + '0.2)');
            ctx.fillStyle = grad;
            roundRect(ctx, x, y, barW, barH, 2);

            // Price label
            ctx.fillStyle = '#6b7a94'; ctx.font = '8px JetBrains Mono'; ctx.textAlign = 'center';
            ctx.fillText(item.price.toFixed(0), x + barW / 2, h - 3);
        });
    }

    function roundRect(ctx, x, y, w, h, r) {
        ctx.beginPath();
        ctx.moveTo(x + r, y);
        ctx.lineTo(x + w - r, y);
        ctx.quadraticCurveTo(x + w, y, x + w, y + r);
        ctx.lineTo(x + w, y + h);
        ctx.lineTo(x, y + h);
        ctx.lineTo(x, y + r);
        ctx.quadraticCurveTo(x, y, x + r, y);
        ctx.closePath();
        ctx.fill();
    }

    // ── Benchmark Charts ─────────────────────────────────────────────────────
    function drawBarChart(canvas, data, labels, colors, title) {
        const ctx = canvas.getContext('2d');
        const w = canvas.width, h = canvas.height;
        ctx.clearRect(0, 0, w, h);

        if (data.length === 0) return;

        const max = Math.max(...data, 1);
        const barW = Math.max(30, (w - 80) / data.length - 20);
        const startX = 50;

        // Y-axis grid
        for (let i = 0; i <= 4; i++) {
            const y = 30 + (i / 4) * (h - 60);
            ctx.strokeStyle = 'rgba(40,60,100,0.2)'; ctx.lineWidth = 0.5;
            ctx.beginPath(); ctx.moveTo(40, y); ctx.lineTo(w, y); ctx.stroke();

            ctx.fillStyle = '#6b7a94'; ctx.font = '10px JetBrains Mono';
            ctx.textAlign = 'right';
            ctx.fillText(((1 - i / 4) * max).toFixed(1), 38, y + 4);
        }

        data.forEach((val, i) => {
            const barH = (val / max) * (h - 70);
            const x = startX + i * (barW + 20);
            const y = h - barH - 30;

            const grad = ctx.createLinearGradient(x, y, x, h - 30);
            grad.addColorStop(0, colors[i % colors.length]);
            grad.addColorStop(1, colors[i % colors.length].replace('0.8', '0.2'));
            ctx.fillStyle = grad;
            roundRect(ctx, x, y, barW, barH, 4);

            // Glow
            ctx.shadowColor = colors[i % colors.length];
            ctx.shadowBlur = 10;
            roundRect(ctx, x, y, barW, barH, 4);
            ctx.shadowBlur = 0;

            // Value
            ctx.fillStyle = '#e0e6f0'; ctx.font = 'bold 11px JetBrains Mono';
            ctx.textAlign = 'center';
            ctx.fillText(val.toFixed(1), x + barW / 2, y - 6);

            // Label
            ctx.fillStyle = '#8892a8'; ctx.font = '9px Inter';
            ctx.fillText(labels[i], x + barW / 2, h - 10);
        });
    }

    // ── Benchmark Runner ─────────────────────────────────────────────────────
    $('btnBenchmark').addEventListener('click', () => {
        const ops = parseInt($('benchOps').value) || 50000;
        const status = $('benchStatus');
        status.textContent = 'Running...';
        status.style.color = '#fbbf24';

        setTimeout(() => {
            const results = BenchmarkRunner.runTreeBenchmark(ops);
            const heapResults = BenchmarkRunner.runHeapBenchmark(ops);

            // Table
            const tbody = $('benchTableBody');
            const minTotal = Math.min(...results.map(r => r.total));
            tbody.innerHTML = results.map(r => {
                const isWinner = r.total === minTotal;
                return `<tr>
                    <td class="struct-name">${r.name}</td>
                    <td>${r.insert.toFixed(2)}</td>
                    <td>${r.search.toFixed(2)}</td>
                    <td>${r.delete.toFixed(2)}</td>
                    <td class="${isWinner ? 'winner' : ''}">${r.total.toFixed(2)}${isWinner ? ' ★' : ''}</td>
                    <td>${r.opsPerSec.toLocaleString()}</td>
                </tr>`;
            }).join('');

            // Latency chart
            const latColors = ['rgba(0,212,255,0.8)', 'rgba(0,255,136,0.8)', 'rgba(168,85,247,0.8)', 'rgba(255,51,102,0.8)'];
            drawBarChart(cvLatency,
                results.map(r => r.total),
                results.map(r => r.name.split('(')[0].trim()),
                latColors, 'Latency');

            // Throughput chart
            drawBarChart(cvThroughput,
                results.map(r => r.opsPerSec / 1000),
                results.map(r => r.name.split('(')[0].trim()),
                latColors, 'Throughput');

            // Heap chart
            drawBarChart(cvHeap,
                [heapResults.binary.time, heapResults.pairing.time],
                ['Binary Heap', 'Pairing Heap'],
                ['rgba(0,212,255,0.8)', 'rgba(168,85,247,0.8)']);

            // Memory chart (simulated proportional)
            drawBarChart(cvMemory,
                results.map(r => r.total * 0.3 + Math.random() * 5),
                results.map(r => r.name.split('(')[0].trim()),
                latColors);

            status.textContent = `Done — ${ops.toLocaleString()} ops × 4 structures`;
            status.style.color = '#00ff88';
        }, 50);
    });

    // ── Persistent Order Book Demo ───────────────────────────────────────────
    $('btnPersistDemo').addEventListener('click', () => {
        persist.insert(100.00, 500, 'Add AAPL bid $100 (vol 500)');
        persist.insert(101.50, 300, 'Add AAPL bid $101.50 (vol 300)');
        persist.insert(105.00, 200, 'Add AAPL ask $105 (vol 200)');
        persist.insert(100.00, 800, 'Update bid $100 → vol 800');
        persist.erase(101.50, 'Remove bid $101.50');
        persist.insert(103.00, 150, 'Add bid $103 (vol 150)');
        persist.insert(107.50, 400, 'Add ask $107.50 (vol 400)');
        persist.erase(105.00, 'Remove ask $105');

        updatePersistUI();
        toast('Persistent demo loaded — 8 versions', 'success');
    });

    $('versionSlider').addEventListener('input', (e) => {
        $('versionNum').textContent = 'v' + e.target.value;
        $('snapVersion').textContent = e.target.value;
        showSnapshot(parseInt(e.target.value));
    });

    $('btnRollback').addEventListener('click', () => {
        const v = parseInt($('versionSlider').value);
        const newV = persist.rollback(v);
        updatePersistUI();
        toast(`Rolled back to v${v} → created v${newV}`, 'info');
    });

    function updatePersistUI() {
        const slider = $('versionSlider');
        slider.max = persist.versionCount() - 1;
        slider.value = persist.versionCount() - 1;
        $('versionNum').textContent = 'v' + slider.value;
        $('snapVersion').textContent = slider.value;

        // Timeline
        const timeline = $('timeline');
        timeline.innerHTML = '';
        for (let i = 0; i < persist.versionCount(); i++) {
            const entry = document.createElement('div');
            entry.className = 'timeline-entry';
            const isActive = i === parseInt(slider.value);
            entry.innerHTML = `
                <div class="timeline-dot${isActive ? ' active' : ''}"></div>
                <div class="timeline-content">
                    <div class="timeline-version">Version ${i}</div>
                    <div class="timeline-desc">${persist.descriptions[i]}</div>
                </div>
            `;
            entry.addEventListener('click', () => {
                slider.value = i;
                $('versionNum').textContent = 'v' + i;
                $('snapVersion').textContent = i;
                showSnapshot(i);
            });
            timeline.appendChild(entry);
        }

        showSnapshot(parseInt(slider.value));
    }

    function showSnapshot(v) {
        const data = persist.getSnapshot(v);
        const container = $('snapshotTable');
        if (data.length === 0) {
            container.innerHTML = '<div class="empty-bench">Empty book</div>';
            return;
        }
        container.innerHTML = `
            <div class="book-columns" style="padding:6px 12px"><span>PRICE</span><span style="text-align:right">VOLUME</span></div>
            ${data.map(d => `<div class="snapshot-row"><span class="snapshot-price">$${d.price.toFixed(2)}</span><span class="snapshot-vol">${d.volume.toLocaleString()}</span></div>`).join('')}
        `;
    }

    // ── Toast Notifications ──────────────────────────────────────────────────
    function toast(msg, type) {
        const container = $('toastContainer');
        const el = document.createElement('div');
        el.className = `toast ${type || 'info'}`;
        const icons = { success: '✓', error: '✕', info: 'ℹ' };
        el.innerHTML = `<strong>${icons[type] || 'ℹ'}</strong> ${msg}`;
        container.appendChild(el);
        setTimeout(() => { el.style.opacity = '0'; setTimeout(() => el.remove(), 300); }, 3000);
    }

    // ── Seed Demo Data ───────────────────────────────────────────────────────
    function seedDemoData() {
        // Seed some realistic orders
        const symbol = 'AAPL';
        const midPrice = 150;

        // Buy orders (bids below mid)
        for (let i = 0; i < 8; i++) {
            const p = midPrice - (i + 1) * 0.25;
            const q = Math.floor(100 + Math.random() * 500);
            engine.submitOrder('BUY', p, q, symbol);
        }

        // Sell orders (asks above mid)
        for (let i = 0; i < 8; i++) {
            const p = midPrice + (i + 1) * 0.25;
            const q = Math.floor(100 + Math.random() * 500);
            engine.submitOrder('SELL', p, q, symbol);
        }

        // Some crossing trades
        engine.submitOrder('BUY', 150.25, 200, symbol);
        engine.submitOrder('SELL', 149.75, 150, symbol);

        // Add trade results to feed
        if (engine.tradeLog.length > 0) {
            addTradesToFeed(engine.tradeLog);
        }

        refreshAll();
    }

    // ── Keyboard Shortcuts ───────────────────────────────────────────────────
    document.addEventListener('keydown', (e) => {
        if (e.target.tagName === 'INPUT') return; // Don't interfere with inputs
        if (e.key === 'b' || e.key === 'B') setType('BUY');
        if (e.key === 's' || e.key === 'S') setType('SELL');
        if (e.key === 'Enter') btnSubmit.click();
    });

    // ── Init ─────────────────────────────────────────────────────────────────
    seedDemoData();
    drawPriceChart();
    drawVolumeChart();

    // Auto-refresh charts periodically
    setInterval(() => {
        drawPriceChart();
        drawVolumeChart();
    }, 2000);

})();
