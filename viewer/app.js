'use strict';
// MiniChain · visor. Reproduce el registro de eventos (events.jsonl) de la demo.
// El estado se reconstruye aplicando eventos en orden; la vista se redibuja tras cada uno.

(() => {
  const $ = (sel, root = document) => root.querySelector(sel);
  const esc = (s) => String(s).replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
  const fmt = (n) => Number(n).toLocaleString('es-ES', { useGrouping: 'always' });
  const short = (h, n = 10) => (h ? h.slice(0, n) + '…' : '—');

  // Duración de cada tipo de evento a velocidad 1×, en ms.
  const DURATION = {
    WalletCreated: 650, GenesisCreated: 2200, NodeStarted: 600,
    TransactionSubmitted: 2000, TransactionRejected: 3200,
    MiningProgress: 85, BlockMined: 2600,
    BlockBroadcast: 1500, BlockAccepted: 1100, BlockRejected: 3200,
    ChainTampered: 4800, ChainValidated: 1600,
  };
  const DOMINO_STEP = 420;

  let events = [];
  let cursor = 0;          // nº de eventos aplicados
  let playing = false;
  let speed = 1;
  let timer = null;
  let S = null;            // estado reconstruido
  let prevBalances = new Map();

  // ------------------------------------------------------------------ estado

  function freshState() {
    return {
      wallets: new Map(), walletOrder: [],
      params: { bits: 0, reward: 0 },
      allocations: [],
      blocks: new Map(), txs: new Map(),
      nodes: new Map(), nodeOrder: [],
      viewNode: null,
      scene: null, last: null, fresh: null,
    };
  }

  let allNames = new Map();  // de todos los WalletCreated: el registro los necesita antes de reproducir
  const nameOf = (addr) => allNames.get(addr) ?? short(addr, 8);
  const nodeOf = (id) => S.nodes.get(id);

  function leadingZeroBits(hex) {
    let n = 0;
    for (const ch of hex) {
      const v = parseInt(ch, 16);
      if (v === 0) { n += 4; continue; }
      n += Math.clz32(v) - 28;
      break;
    }
    return n;
  }

  function apply(ev) {
    S.fresh = null;
    S.last = ev;
    const n = ev.node ? nodeOf(ev.node) : null;

    switch (ev.type) {
      case 'WalletCreated':
        S.wallets.set(ev.address, { name: ev.name, address: ev.address, publicKey: ev.publicKey });
        S.walletOrder.push(ev.address);
        S.scene = { kind: 'wallets', focus: ev.address };
        break;

      case 'GenesisCreated':
        S.params = { bits: ev.difficultyBits, reward: ev.reward };
        S.allocations = ev.allocations.map((a) => {
          const [address, amount] = a.split(':');
          return { address, amount: Number(amount) };
        });
        S.blocks.set(ev.hash, { index: 0, hash: ev.hash, txs: [], genesis: true, nonce: 0, txDigest: ev.txDigest });
        S.scene = { kind: 'genesis', hash: ev.hash, txDigest: ev.txDigest };
        break;

      case 'NodeStarted':
        S.nodes.set(ev.node, { id: ev.node, chain: [ev.genesisHash], statuses: null, mining: null, pending: 0, note: { text: 'en línea', kind: '' } });
        S.nodeOrder.push(ev.node);
        if (!S.viewNode) S.viewNode = ev.node;
        S.scene = { kind: 'nodes' };
        break;

      case 'TransactionSubmitted':
      case 'TransactionRejected': {
        const ok = ev.type === 'TransactionSubmitted';
        const tx = { id: ev.txId, from: ev.from, to: ev.to, amount: ev.amount, nonce: ev.nonce, signature: ev.signature };
        if (ok) { S.txs.set(ev.txId, tx); n.pending += 1; }
        n.note = ok
          ? { text: `${n.pending} tx en espera`, kind: '' }
          : { text: `rechazó una tx: ${ev.reason}`, kind: 'bad', flash: true };
        S.scene = { kind: 'tx', tx, node: ev.node, ok, reason: ev.reason };
        break;
      }

      case 'MiningProgress': {
        const rewrite = ev.index < n.chain.length;
        n.mining = { index: ev.index, nonce: ev.nonce, hash: ev.hash, zeroBits: ev.zeroBits, rewrite };
        n.note = { text: rewrite ? `re-minando #${ev.index}…` : `minando #${ev.index}…`, kind: rewrite ? 'bad' : '' };
        S.scene = { kind: 'mining', node: ev.node, index: ev.index, nonce: ev.nonce, hash: ev.hash, zeroBits: ev.zeroBits, target: ev.target, rewrite, done: false };
        break;
      }

      case 'BlockMined': {
        const b = { index: ev.index, hash: ev.hash, prevHash: ev.prevHash, nonce: ev.nonce, miner: ev.miner, txs: ev.txs, txDigest: ev.txDigest, forged: ev.rewrite };
        S.blocks.set(ev.hash, b);
        if (ev.rewrite) {
          n.chain[ev.index] = ev.hash;
          n.statuses = null;
          n.note = { text: `re-minó #${ev.index} falsificado`, kind: 'bad' };
        } else {
          n.chain.push(ev.hash);
          n.pending = 0;
          n.note = { text: `minó #${ev.index}`, kind: '' };
        }
        n.mining = null;
        S.fresh = { node: ev.node, hash: ev.hash };
        S.scene = { kind: 'mining', node: ev.node, index: ev.index, nonce: ev.nonce, hash: ev.hash, zeroBits: leadingZeroBits(ev.hash), target: S.params.bits, rewrite: ev.rewrite, done: true, attempts: ev.attempts, millis: ev.millis, txCount: ev.txs.length };
        break;
      }

      case 'BlockBroadcast': {
        const results = {};
        for (const to of ev.to) results[to] = { state: 'pending' };
        const forged = !!S.blocks.get(ev.hash)?.forged;
        n.note = { text: `difunde #${ev.index}`, kind: forged ? 'bad' : '' };
        S.scene = { kind: 'broadcast', from: ev.node, index: ev.index, hash: ev.hash, to: ev.to, results, forged };
        break;
      }

      case 'BlockAccepted':
      case 'BlockRejected': {
        const ok = ev.type === 'BlockAccepted';
        if (ok) {
          n.chain.push(ev.hash);
          S.fresh = { node: ev.node, hash: ev.hash };
          n.note = { text: `aceptó #${ev.index} de ${ev.from}`, kind: '' };
        } else {
          n.note = { text: `rechazó #${ev.index} de ${ev.from}: ${ev.reason}`, kind: 'bad', flash: true };
        }
        if (S.scene?.kind === 'broadcast' && S.scene.hash === ev.hash) {
          S.scene = { ...S.scene, results: { ...S.scene.results, [ev.node]: { state: ok ? 'ok' : 'bad', reason: ev.reason } } };
        }
        break;
      }

      case 'ChainTampered': {
        const key = 'editado:' + ev.storedHash;
        const orig = S.blocks.get(n.chain[ev.index]);
        const oldTx = S.txs.get(ev.oldTxId);
        if (oldTx) S.txs.set(ev.newTxId, { ...oldTx, id: ev.newTxId, amount: ev.newValue, forged: true });
        S.blocks.set(key, { ...orig, txs: orig.txs.map((id, i) => (i === ev.txIndex ? ev.newTxId : id)), edited: true });
        n.chain[ev.index] = key;
        n.statuses = null;
        n.note = { text: `editó su copia del bloque #${ev.index}`, kind: 'bad', flash: true };
        S.scene = { kind: 'tamper', node: ev.node, ev, tx: oldTx };
        break;
      }

      case 'ChainValidated': {
        n.statuses = ev.statuses;
        const firstBad = ev.statuses.findIndex((s) => s !== 'ok');
        n.note = ev.valid
          ? { text: 'cadena válida', kind: '' }
          : { text: `cadena inválida desde #${firstBad}`, kind: 'bad' };
        S.scene = { kind: 'validation', node: ev.node, valid: ev.valid, statuses: ev.statuses, chain: [...n.chain] };
        break;
      }

      default:
        S.scene = { kind: 'unknown', ev };
    }
  }

  function balancesFor(nodeId) {
    const bal = new Map();
    for (const a of S.walletOrder) bal.set(a, 0);
    for (const { address, amount } of S.allocations) bal.set(address, (bal.get(address) ?? 0) + amount);
    const n = nodeOf(nodeId);
    if (!n) return bal;
    for (const key of n.chain.slice(1)) {
      const b = S.blocks.get(key);
      for (const id of b.txs) {
        const tx = S.txs.get(id);
        if (!tx) continue;
        bal.set(tx.from, (bal.get(tx.from) ?? 0) - tx.amount);
        bal.set(tx.to, (bal.get(tx.to) ?? 0) + tx.amount);
      }
      bal.set(b.miner, (bal.get(b.miner) ?? 0) + S.params.reward);
    }
    return bal;
  }

  // ------------------------------------------------------------------ piezas visuales

  // Huella: cada byte del hash es una franja de color. Cambiar un bit cambia toda la franja.
  function byteColor(b) {
    const hue = Math.round((b / 256) * 360);
    const light = 0.6 + ((b & 7) / 7) * 0.2;
    return `oklch(${light.toFixed(3)} 0.11 ${hue})`;
  }
  function strip(hex, cls = '') {
    let html = `<div class="strip ${cls}" title="${esc(hex)}">`;
    for (let i = 0; i + 1 < hex.length; i += 2) {
      html += `<span style="background:${byteColor(parseInt(hex.slice(i, i + 2), 16))}"></span>`;
    }
    return html + '</div>';
  }
  function hashHtml(hex, n = 64) {
    const s = hex.slice(0, n);
    const zeros = s.match(/^0*/)[0];
    return `<span class="z">${zeros}</span>${s.slice(zeros.length)}${n < hex.length ? '…' : ''}`;
  }
  function bitsOf(hex, count) {
    const bits = [];
    for (const ch of hex) {
      const v = parseInt(ch, 16);
      for (let k = 3; k >= 0; k--) bits.push((v >> k) & 1);
      if (bits.length >= count) break;
    }
    return bits.slice(0, count);
  }

  // ------------------------------------------------------------------ carriles (red)

  function blockEl(b, opt) {
    const st = opt.status;
    const bad = st && st !== 'ok';
    const cls = ['block'];
    if (b.genesis) cls.push('genesis');
    if (bad) cls.push('invalid');
    if (st === 'ok') cls.push('valid');
    if (opt.fresh) cls.push('enter');
    if (opt.domino && st) cls.push('domino');
    if (bad && /prevHash/.test(st)) cls.push('broken-link');
    if (opt.remining) cls.push('remining');

    const hash = opt.remining ? opt.remining.hash : b.hash;
    const nonce = opt.remining ? opt.remining.nonce : b.nonce;
    const who = b.genesis ? 'génesis' : nameOf(b.miner);
    const meta = b.genesis ? 'saldos iniciales' : `nonce ${fmt(nonce)} · ${b.txs.length} tx`;
    let flag = '';
    if (opt.remining) flag = '<div class="b-flag">re-minando…</div>';
    else if (b.edited) flag = '<div class="b-flag">contenido editado</div>';
    else if (b.forged) flag = '<div class="b-flag">re-minado</div>';
    const status = st ? `<div class="b-status">${st === 'ok' ? 'válido' : esc(st)}</div>` : '';

    const el = document.createElement('div');
    el.className = cls.join(' ');
    el.style.setProperty('--d', `${opt.delay}ms`);
    el.innerHTML =
      `<div class="b-head"><span class="b-idx">#${b.index}</span><span class="b-miner">${esc(who)}</span></div>` +
      strip(hash) +
      `<div class="b-hash">${hashHtml(hash, 16)}</div>` +
      `<div class="b-meta">${meta}</div>` + flag + status;
    return el;
  }

  function ghostEl(m) {
    const el = document.createElement('div');
    el.className = 'block ghost';
    el.innerHTML =
      `<div class="b-head"><span class="b-idx">#${m.index}</span><span>minando</span></div>` +
      strip(m.hash) +
      `<div class="b-hash">${hashHtml(m.hash, 16)}</div>` +
      `<div class="b-meta">nonce ${fmt(m.nonce)}</div>`;
    return el;
  }

  function renderLanes(animate) {
    const ev = S.last;
    const host = $('#lanes');
    host.innerHTML = '';
    for (const id of S.nodeOrder) {
      const n = nodeOf(id);
      const lane = document.createElement('div');
      lane.className = 'lane' + (S.viewNode === id ? ' viewing' : '');
      lane.dataset.node = id;

      const label = document.createElement('div');
      label.className = 'lane-label';
      label.title = 'Ver saldos según este nodo';
      const flash = animate && ev?.node === id && n.note.flash ? ' flash' : '';
      label.innerHTML =
        `<div class="lane-id">${esc(id)}</div>` +
        `<div class="lane-h">altura ${n.chain.length - 1}</div>` +
        `<div class="lane-note ${n.note.kind}${flash}">${esc(n.note.text)}</div>`;
      label.addEventListener('click', () => { S.viewNode = id; renderLanes(false); renderBalances(false); });

      const row = document.createElement('div');
      row.className = 'chain';
      const domino = animate && ev?.type === 'ChainValidated' && ev.node === id;
      n.chain.forEach((key, i) => {
        const b = S.blocks.get(key);
        row.append(blockEl(b, {
          status: n.statuses?.[i],
          fresh: animate && S.fresh?.node === id && S.fresh.hash === key,
          domino,
          delay: (i * DOMINO_STEP) / speed,
          remining: n.mining && n.mining.index === i ? n.mining : null,
        }));
      });
      if (n.mining && n.mining.index >= n.chain.length) row.append(ghostEl(n.mining));

      lane.append(label, row);
      host.append(lane);
    }
  }

  function sendPackets(ev) {
    const net = $('#network');
    const layer = $('#packets');
    const box = net.getBoundingClientRect();
    const from = $(`.lane[data-node="${ev.node}"] .chain`);
    if (!from) return;
    const forged = !!S.blocks.get(ev.hash)?.forged;
    const travel = 1100 / speed;
    const tail = from.lastElementChild ?? from;
    const fr = tail.getBoundingClientRect();
    const x0 = fr.left - box.left + net.scrollLeft + Math.min(fr.width, 172) / 2 - 30;
    const y0 = fr.top - box.top + net.scrollTop + fr.height / 2;

    for (const to of ev.to) {
      const target = $(`.lane[data-node="${to}"] .chain`);
      if (!target) continue;
      const tr = target.getBoundingClientRect();
      const y1 = tr.top - box.top + net.scrollTop + tr.height / 2;

      const trail = document.createElement('div');
      trail.className = 'trail' + (forged ? ' forged' : '');
      trail.style.left = `${x0 + 30}px`;
      trail.style.top = `${Math.min(y0, y1)}px`;
      trail.style.height = `${Math.abs(y1 - y0)}px`;
      layer.append(trail);

      const p = document.createElement('div');
      p.className = 'packet' + (forged ? ' forged' : '');
      p.textContent = `#${ev.index} ${ev.hash.slice(0, 8)}`;
      p.style.left = `${x0}px`;
      p.style.top = `${y0 - 10}px`;
      p.style.transitionDuration = `${travel}ms`;
      layer.append(p);
      requestAnimationFrame(() => requestAnimationFrame(() => {
        p.style.transform = `translateY(${y1 - y0}px)`;
      }));
      setTimeout(() => { p.style.opacity = '0'; trail.style.opacity = '0'; }, travel + 250);
      setTimeout(() => { p.remove(); trail.remove(); }, travel + 1200);
    }
  }

  // ------------------------------------------------------------------ escena

  const SCENES = {
    wallets() {
      const rows = S.walletOrder.map((a) => {
        const w = S.wallets.get(a);
        const cur = a === S.scene.focus ? ' class="cur"' : '';
        return `<tr${cur}><td class="n">${esc(w.name)}</td><td>${strip(a, 'mini')}</td><td>${a}</td><td class="muted">${short(w.publicKey, 18)}</td></tr>`;
      }).join('');
      return {
        title: 'wallets',
        html: `<p class="lead">Cada wallet es un par de claves <b>ECDSA secp256k1</b>. La dirección son los primeros 20 bytes de <b>SHA-256(clave pública)</b>.</p>
               <table class="rows"><tr class="muted"><td>nombre</td><td>huella</td><td>dirección</td><td>clave pública (comprimida)</td></tr>${rows}</table>`,
      };
    },

    genesis() {
      const sc = S.scene;
      const allocs = S.allocations.map((a) => `<tr><td class="n">${esc(nameOf(a.address))}</td><td>${fmt(a.amount)}</td><td class="muted">${a.address}</td></tr>`).join('');
      return {
        title: 'bloque génesis',
        html: `<p class="lead">El bloque <b>#0</b> fija los saldos iniciales. Su hash los sella: cambiar un saldo cambia esta huella.</p>
               ${strip(sc.hash, 'big')}
               <div class="bighash">${hashHtml(sc.hash)}</div>
               <table class="rows">${allocs}</table>
               <dl class="kv"><dt>dificultad</dt><dd>${S.params.bits} bits iniciales en cero</dd><dt>recompensa</dt><dd>${S.params.reward} por bloque minado</dd></dl>`,
      };
    },

    nodes() {
      const list = S.nodeOrder.map((id) => `<b>${esc(id)}</b>`).join(' · ');
      return {
        title: 'simulación de red',
        html: `<p class="lead">${list}</p>
               <p>Cada nodo guarda <b>su propia copia</b> de la cadena y de los saldos. Nadie confía en nadie:
               cuando llega un bloque, cada nodo lo valida por su cuenta y lo acepta o lo rechaza.</p>`,
      };
    },

    tx() {
      const { tx, ok, reason, node } = S.scene;
      return {
        title: ok ? 'transacción aceptada' : 'transacción rechazada',
        html: `${ok ? '' : '<div class="stamp bad pop">RECHAZADA</div>'}
               <div class="flow${ok ? '' : ' bad'}">
                 <div class="party"><small>de</small><b>${esc(nameOf(tx.from))}</b><small>${short(tx.from, 12)}</small></div>
                 <div class="arrow"><span>${fmt(tx.amount)}</span></div>
                 <div class="party"><small>para</small><b>${esc(nameOf(tx.to))}</b><small>${short(tx.to, 12)}</small></div>
               </div>
               ${ok ? '' : `<div class="reason">${esc(reason)}</div>`}
               <dl class="kv">
                 <dt>recibe</dt><dd>${esc(node)}</dd>
                 <dt>nonce</dt><dd>${tx.nonce} <span class="muted">· nº de envíos previos de ${esc(nameOf(tx.from))}; evita repetir la misma tx</span></dd>
                 <dt>id (sha-256)</dt><dd>${strip(tx.id, 'mid')}${short(tx.id, 32)}</dd>
                 <dt>firma ecdsa</dt><dd class="sig">${tx.signature}</dd>
               </dl>`,
      };
    },

    mining() {
      const m = S.scene;
      const shown = Math.max(32, Math.ceil(m.target / 8) * 8);
      const bits = bitsOf(m.hash, shown);
      let leading = true;
      const cells = bits.map((bit, i) => {
        const cls = ['bit'];
        if (i < m.target) cls.push('req');
        if (leading && bit === 0) cls.push('zero');
        else if (leading) { leading = false; if (i < m.target) cls.push('miss'); }
        return `<div class="${cls.join(' ')}">${bit}</div>`;
      }).join('');
      const zone = m.target * 23 - 3;
      const verb = m.rewrite ? 're-mina' : 'mina';
      const stamp = m.done ? `<div class="stamp ${m.rewrite ? 'bad' : 'ok'} pop">${m.rewrite ? 'RE-MINADO' : 'VÁLIDO'}</div>` : '';
      const extra = m.done
        ? `<div><label>intentos</label><span>${fmt(m.attempts)}</span></div><div><label>tiempo</label><span>${(m.millis / 1000).toFixed(2)} s</span></div>`
        : '';
      return {
        title: `prueba de trabajo · ${m.node}`,
        html: `${stamp}
               <p class="lead"><b>${esc(m.node)}</b> ${verb} el bloque <b>#${m.index}</b>: prueba nonces hasta que el hash empiece con <b class="acc">${m.target} bits en cero</b>.</p>
               <div class="bighash">${hashHtml(m.hash)}</div>
               <div class="bits">${cells}</div>
               <div class="bracket" style="width:${zone}px"><span>zona exigida · ${m.target} bits</span></div>
               <div class="stats">
                 <div><label>nonce</label><span>${fmt(m.nonce)}</span></div>
                 <div><label>bits en cero</label><span>${m.zeroBits} / ${m.target}</span></div>
                 ${extra}
               </div>
               ${strip(m.hash, 'big')}`,
      };
    },

    broadcast() {
      const sc = S.scene;
      const rows = sc.to.map((id) => {
        const r = sc.results[id];
        const label = r.state === 'pending' ? '<span class="muted">validando…</span>' : r.state === 'ok' ? 'aceptado · añadido a su cadena' : `rechazado · ${esc(r.reason)}`;
        return `<tr class="${r.state === 'bad' ? 'bad' : ''}"><td class="n">${esc(id)}</td><td>${label}</td></tr>`;
      }).join('');
      const anyBad = Object.values(sc.results).some((r) => r.state === 'bad');
      return {
        title: sc.forged ? 'difusión del bloque falsificado' : 'difusión',
        html: `${anyBad ? '<div class="stamp bad pop">RECHAZADO</div>' : ''}
               <p class="lead"><b>${esc(sc.from)}</b> envía el bloque <b>#${sc.index}</b> a los demás nodos.</p>
               ${strip(sc.hash, 'mid')}
               <div class="bighash">${hashHtml(sc.hash)}</div>
               <table class="rows">${rows}</table>`,
      };
    },

    tamper() {
      const { ev, tx, node } = S.scene;
      const who = tx ? `${esc(nameOf(tx.from))} → ${esc(nameOf(tx.to))}` : `tx ${ev.txIndex}`;
      return {
        title: `ataque · ${node} reescribe la historia`,
        html: `<div class="stamp bad pop">MANIPULADO</div>
               <p class="lead"><b>${esc(node)}</b> edita su copia del bloque <b>#${ev.index}</b>: el pago ${who} pasa a ser mayor.</p>
               <p class="diff">${ev.field} <s>${fmt(ev.oldValue)}</s> → <b>${fmt(ev.newValue)}</b></p>
               <div class="compare">
                 <span class="lbl">txDigest guardado</span><div>${strip(ev.storedTxDigest, 'mid')}<div class="hx">${ev.storedTxDigest}</div></div>
                 <span class="lbl acc">txDigest recalculado</span><div>${strip(ev.recomputedTxDigest, 'mid')}<div class="hx acc">${ev.recomputedTxDigest}</div></div>
               </div>
               <p class="muted">Un solo número distinto y la huella cambia entera: el bloque ya no corresponde a lo que se selló.</p>`,
      };
    },

    validation(animate) {
      const sc = S.scene;
      const rows = sc.statuses.map((st, i) => {
        const b = S.blocks.get(sc.chain[i]);
        const bad = st !== 'ok';
        const cls = [bad ? 'bad' : '', animate ? 'domino' : ''].join(' ');
        return `<tr class="${cls}" style="--d:${(i * DOMINO_STEP) / speed}ms"><td class="n">#${i}</td><td>${strip(b.hash, 'mini')}</td><td>${bad ? esc(st) : 'válido'}</td></tr>`;
      }).join('');
      return {
        title: `validación · ${sc.node}`,
        html: `${sc.valid ? '<div class="stamp ok pop">CADENA VÁLIDA</div>' : '<div class="stamp bad pop">CADENA INVÁLIDA</div>'}
               <p class="lead"><b>${esc(sc.node)}</b> recalcula cada bloque: txDigest, hash, dificultad, firmas y enlace <b>prevHash</b>.</p>
               <table class="rows">${rows}</table>
               ${sc.valid ? '' : '<p class="muted">Un bloque inválido invalida a todos los que vienen detrás: cada uno depende del hash del anterior.</p>'}`,
      };
    },

    unknown() {
      return { title: S.scene.ev.type, html: `<pre>${esc(JSON.stringify(S.scene.ev, null, 2))}</pre>` };
    },
  };

  function renderScene(animate) {
    if (!S.scene) {
      $('#scene-title').textContent = 'esperando';
      $('#scene-body').innerHTML = `<p class="lead">${events.length} eventos cargados.</p><p class="muted">Espacio: reproducir / pausar · ← →: paso a paso · R: volver al inicio</p>`;
      return;
    }
    const { title, html } = SCENES[S.scene.kind](animate);
    $('#scene-title').textContent = title;
    $('#scene-body').innerHTML = html;
    if (!animate) for (const s of document.querySelectorAll('#scene-body .pop')) s.classList.remove('pop');
  }

  // ------------------------------------------------------------------ saldos, registro y pie

  function renderBalances(animate) {
    $('#bal-node').textContent = S.viewNode ?? '—';
    const bal = balancesFor(S.viewNode);
    const rows = S.walletOrder.map((a) => {
      const v = bal.get(a) ?? 0;
      const changed = animate && prevBalances.has(a) && prevBalances.get(a) !== v;
      return `<tr class="${changed ? 'changed' : ''}"><td class="who">${esc(nameOf(a))}</td><td>${strip(a, 'mini')}</td><td class="amt${v < 0 ? ' neg' : ''}">${fmt(v)}</td></tr>`;
    }).join('');
    $('#balances').innerHTML = rows;
    prevBalances = bal;
  }

  function summary(ev) {
    switch (ev.type) {
      case 'WalletCreated': return `${ev.name} · ${short(ev.address, 12)}`;
      case 'GenesisCreated': return `bloque #0 · ${short(ev.hash, 12)}`;
      case 'NodeStarted': return 'en línea';
      case 'TransactionSubmitted': return `${nameOf(ev.from)} → ${nameOf(ev.to)} · ${ev.amount}`;
      case 'TransactionRejected': return `${nameOf(ev.from)} → ${nameOf(ev.to)} · ${ev.reason}`;
      case 'BlockMined': return `#${ev.index} · ${fmt(ev.attempts)} intentos${ev.rewrite ? ' · re-minado' : ''}`;
      case 'BlockBroadcast': return `#${ev.index} → ${ev.to.join(', ')}`;
      case 'BlockAccepted': return `#${ev.index} de ${ev.from}`;
      case 'BlockRejected': return `#${ev.index} de ${ev.from} · ${ev.reason}`;
      case 'ChainTampered': return `#${ev.index} · ${ev.field} ${ev.oldValue} → ${ev.newValue}`;
      case 'ChainValidated': return ev.valid ? 'cadena válida' : 'cadena inválida';
      default: return '';
    }
  }
  const isBad = (ev) => ['TransactionRejected', 'BlockRejected', 'ChainTampered'].includes(ev.type) ||
    (ev.type === 'ChainValidated' && !ev.valid) || (ev.type === 'BlockMined' && ev.rewrite);

  let logItems = [];
  function buildLog() {
    const ol = $('#log');
    ol.innerHTML = '';
    logItems = events.map((ev) => {
      if (ev.type === 'MiningProgress') return null;  // se ven en la escena de minería
      const li = document.createElement('li');
      li.className = 'hidden' + (isBad(ev) ? ' bad' : '');
      li.innerHTML = `<span class="seq">${ev.seq}</span><span class="ty">${ev.type}<span class="nd">${esc(ev.node ?? '')}</span></span><span class="sm">${esc(summary(ev))}</span>`;
      li.addEventListener('click', () => { pause(); seek(events.indexOf(ev) + 1); });
      ol.append(li);
      return li;
    });
  }
  function renderLog() {
    let current = null;
    logItems.forEach((li, i) => {
      if (!li) return;
      li.classList.toggle('hidden', i >= cursor);
      li.classList.remove('current');
      if (i < cursor) current = li;
    });
    if (current) {
      current.classList.add('current');
      const ol = $('#log');
      const top = current.offsetTop - ol.offsetTop;
      if (top < ol.scrollTop || top > ol.scrollTop + ol.clientHeight - 40) ol.scrollTop = top - ol.clientHeight + 60;
    }
  }

  function captionFor(ev) {
    const n = ev.node;
    switch (ev.type) {
      case 'WalletCreated': return `Wallet de <b>${esc(ev.name)}</b>: dirección = SHA-256(clave pública), primeros 20 bytes.`;
      case 'GenesisCreated': return `Bloque génesis: saldos iniciales sellados por su hash. Dificultad <b>${ev.difficultyBits} bits</b>, recompensa <b>${ev.reward}</b>.`;
      case 'NodeStarted': return `<b>${n}</b> arranca con su propia copia de la cadena y del estado.`;
      case 'TransactionSubmitted': return `<b>${n}</b> acepta: ${esc(nameOf(ev.from))} envía <b>${ev.amount}</b> a ${esc(nameOf(ev.to))}. Firma válida, nonce correcto, saldo suficiente.`;
      case 'TransactionRejected': return `<b>${n}</b> rechaza la transacción: <span class="acc">${esc(ev.reason)}</span>.`;
      case 'MiningProgress': return `<b>${n}</b> prueba nonces: este hash tiene ${ev.zeroBits} de los ${ev.target} bits en cero que exige la red.`;
      case 'BlockMined': return ev.rewrite
        ? `<b>${n}</b> re-mina el bloque falsificado: vuelve a cumplir la dificultad… <span class="acc">pero ahora su hash es otro</span>.`
        : `<b>${n}</b> encuentra un nonce válido tras <b>${fmt(ev.attempts)}</b> intentos. El bloque #${ev.index} se enlaza al anterior por su prevHash.`;
      case 'BlockBroadcast': return `<b>${n}</b> difunde el bloque #${ev.index} a ${ev.to.join(' y ')}.`;
      case 'BlockAccepted': return `<b>${n}</b> valida el bloque #${ev.index} (hash, dificultad, firmas, saldos) y lo añade a su cadena.`;
      case 'BlockRejected': return `<b>${n}</b> rechaza el bloque #${ev.index}: <span class="acc">${esc(ev.reason)}</span>.`;
      case 'ChainTampered': return `<b>${n}</b> cambia ${ev.oldValue} por <span class="acc">${ev.newValue}</span> en el bloque #${ev.index}. Su txDigest ya no cuadra.`;
      case 'ChainValidated': {
        if (ev.valid) return `<b>${n}</b> revisa su cadena entera: todos los bloques son válidos.`;
        const first = ev.statuses.findIndex((s) => s !== 'ok');
        return `<b>${n}</b> revisa su cadena: el bloque #${first} falla y <span class="acc">arrastra a todos los posteriores</span>.`;
      }
      default: return esc(ev.type);
    }
  }

  // ------------------------------------------------------------------ reproducción

  function render(animate) {
    renderScene(animate);
    renderLanes(animate);
    renderBalances(animate);
    renderLog();
    $('#scrub').value = cursor;
    $('#counter').textContent = `${cursor} / ${events.length}`;
    const ev = S.last;
    $('#caption-seq').textContent = ev ? `seq ${ev.seq}` : '—';
    $('#caption').innerHTML = ev ? captionFor(ev) : 'Pulsa <b>reproducir</b> o la barra espaciadora.';
  }

  function seek(n) {
    S = freshState();
    n = Math.max(0, Math.min(events.length, n));
    for (let i = 0; i < n; i++) apply(events[i]);
    cursor = n;
    prevBalances = balancesFor(S.viewNode);
    $('#packets').innerHTML = '';
    render(false);
  }

  function step() {
    if (cursor >= events.length) return false;
    const ev = events[cursor];
    apply(ev);
    cursor += 1;
    render(true);
    if (ev.type === 'BlockBroadcast') sendPackets(ev);
    return true;
  }

  function durationOf(ev) {
    let d = DURATION[ev.type] ?? 900;
    if (ev.type === 'ChainValidated') d += DOMINO_STEP * ev.statuses.length;
    return d / speed;
  }

  function tick() {
    if (!playing) return;
    if (!step()) { pause(); return; }
    if (cursor >= events.length) { pause(); return; }
    timer = setTimeout(tick, durationOf(events[cursor - 1]));
  }

  function play() {
    if (cursor >= events.length) seek(0);
    playing = true;
    $('#btn-play').textContent = 'pausar';
    tick();
  }
  function pause() {
    playing = false;
    clearTimeout(timer);
    $('#btn-play').textContent = 'reproducir';
  }

  // ------------------------------------------------------------------ carga y controles

  function parseJsonl(text) {
    return text.split(/\r?\n/).filter((l) => l.trim()).map((l) => JSON.parse(l));
  }

  function load(list) {
    events = list;
    allNames = new Map(events.filter((e) => e.type === 'WalletCreated').map((e) => [e.address, e.name]));
    $('#empty').hidden = true;
    $('#scrub').max = events.length;
    buildLog();
    // index.html#120 abre directamente en el evento 120 (útil para preparar la exposición).
    const start = Number(location.hash.slice(1));
    seek(Number.isFinite(start) ? start : 0);
  }

  function bind() {
    $('#btn-play').addEventListener('click', () => (playing ? pause() : play()));
    $('#btn-step').addEventListener('click', () => { pause(); step(); });
    $('#btn-back').addEventListener('click', () => { pause(); seek(cursor - 1); });
    $('#btn-restart').addEventListener('click', () => { pause(); seek(0); });
    $('#scrub').addEventListener('input', (e) => { pause(); seek(Number(e.target.value)); });
    for (const b of document.querySelectorAll('[data-speed]')) {
      b.addEventListener('click', () => {
        speed = Number(b.dataset.speed);
        for (const o of document.querySelectorAll('[data-speed]')) o.classList.toggle('on', o === b);
      });
    }
    document.addEventListener('keydown', (e) => {
      if (e.target.tagName === 'INPUT' && e.target.type !== 'range') return;
      if (e.code === 'Space') { e.preventDefault(); playing ? pause() : play(); }
      else if (e.key === 'ArrowRight') { e.preventDefault(); pause(); step(); }
      else if (e.key === 'ArrowLeft') { e.preventDefault(); pause(); seek(cursor - 1); }
      else if (e.key === 'r' || e.key === 'R') { pause(); seek(0); }
    });

    const readFile = (file) => file.text().then((t) => load(parseJsonl(t))).catch((err) => alert('No se pudo leer el archivo: ' + err.message));
    $('#file').addEventListener('change', (e) => e.target.files[0] && readFile(e.target.files[0]));
    const drop = $('#drop');
    drop.addEventListener('dragover', (e) => { e.preventDefault(); drop.classList.add('over'); });
    drop.addEventListener('dragleave', () => drop.classList.remove('over'));
    drop.addEventListener('drop', (e) => {
      e.preventDefault();
      drop.classList.remove('over');
      if (e.dataTransfer.files[0]) readFile(e.dataTransfer.files[0]);
    });
  }

  bind();
  if (Array.isArray(window.MINICHAIN_EVENTS) && window.MINICHAIN_EVENTS.length) {
    load(window.MINICHAIN_EVENTS);
  } else {
    // Con un servidor estático también vale el JSONL de la raíz del proyecto.
    fetch('../events.jsonl')
      .then((r) => (r.ok ? r.text() : Promise.reject()))
      .then((t) => load(parseJsonl(t)))
      .catch(() => { $('#empty').hidden = false; });
  }
})();
