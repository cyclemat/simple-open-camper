// Simulator fuer GitHub Pages (simulator/index.html, erzeugt von tools/make_simulator.py aus web/editor.html).
// Laeuft im Demo-Modus des Editors (kein Panel erreichbar) und fuellt alle Seiten mit Beispieldaten, die sich
// bewegen: Victron-Uebersicht, Heizung, Wasserwaage, Wetter, Grundriss, E-Block, Alarmanlage. Nichts wird gespeichert.
// Wird VOR dem Editor-Skript geladen; der Editor ruft SIM_setup() nach loadDemo() auf.
(function () {
  const q = new URLSearchParams(location.search);
  // Ohne Angabe startet die Panel-Ansicht (Live); ?editor zeigt den Web-Editor
  if (!q.has('live') && !q.has('editor')) { q.set('live', ''); history.replaceState(null, '', location.pathname + '?' + q.toString().replace(/=(&|$)/g, '$1')); }
})();

window.SIM = {t0: Date.now(), soc: 82.0, heatTarget: 21, heatOn: true, water: 'eco', level: {pitch: 0.6, roll: -1.1}};

window.SIM_setup = function () {
  const EN = LANG !== 'de';
  const N = (de, en) => EN ? en : de;
  S.info = Object.assign({}, S.info, {fw: SIM_VERSION, lang: LANG, time_valid: true,
    feat: {gxov: true, heatpage: true, levelpage: true, ebpage: true, wxpage: true, weather: true, alpage: true, alarm: true,
      planpage: true, gps: true, rules: true, mqttuser: true, gxout: true}});
  // Werte an den Victron GX (Einstellungen -> Victron): Beispiel-Auswahl kommt aus loadDemo (Tanks, Schalter, Heizung,
  // Melder, GPS); auf Englisch Namen und Werte uebersetzen (Sperrgruende liefert die Firmware schon uebersetzt)
  if (EN && S.demoGxOut) {
    const tx = {'Gasflasche': 'Gas bottle', 'Frischwasser': 'Fresh water', 'Innen': 'Inside', 'Bordakku': 'House battery',
      'Wasserpumpe': 'Water pump', '12-V-Verbraucher': '12 V loads', 'Licht Küche': 'Kitchen light', 'Alarm Abwesend': 'Alarm away',
      'Heizung': 'Heater', 'Tür Kontakt': 'Door contact', 'Tür Kontakt Akku schwach': 'Door contact battery low',
      'Wassermelder Bad': 'Water sensor bathroom', 'Innen Feuchte': 'Inside humidity', 'Sensoren': 'Sensors', 'Alarmanlage': 'Alarm system',
      'An': 'On', 'Aus': 'Off', 'zu': 'closed', 'Nein': 'No', 'An  ·  21,0 °C': 'On  ·  21.0 °C',
      'Am Panel nur mit Rückfrage': 'Needs a confirmation on the panel', 'Alarmanlage – nur am Panel': 'Alarm system – panel only',
      'GPS-Position': 'GPS position', 'GPS des Panels': 'Panel GPS', '51,12345° / 10,45678°': '51.12345° / 10.45678°'};
    for (const c of S.demoGxOut.cands.concat(S.demoGxOut.hums)) for (const f of ['name', 'src', 'val', 'why']) if (tx[c[f]]) c[f] = tx[c[f]];
  }

  const list = S.devices.slice();
  const add = d => { d.ieee = d.ieee || d.key; d.online = d.online !== false; list.push(d); return d.key; };
  // Heizung (Truma Combi am CP Plus)
  const HK = add({key: 'trumaheat:cpplus', ieee: 'LIN', name: N('Heizung', 'Heater'), vendor: 'Truma', model: 'Combi', kind: 'heat', state: {}});
  // E-Block (CBE DS-300) – Schalter, Tanks, Spannungen
  const sio = (id, name, kind, st) => add({key: 'satio:CBE/' + id, ieee: 'CBE/' + id, name, model: kind, vendor: 'Satellit', kind: 'satio', sio: kind,
    eb: 'CBE DS-300', sat: 'CBE DS-300', state: Object.assign({ok: true}, st)});
  const EB = [
    sio('switch1', N('12-V-Verbraucher', '12 V loads'), 'switch', {on: true, confirm: true}),
    sio('switch2', N('Wasserpumpe', 'Water pump'), 'switch', {on: true}),
    sio('switch3', N('Licht Wohnraum', 'Living light'), 'switch', {on: false}),
    sio('tank1', N('Frischwasser', 'Fresh water'), 'tank', {value: 72, n: 4, probes: 0b0111}),
    sio('tank2', N('Abwasser', 'Grey water'), 'tank', {value: 35, n: 4, probes: 0b0001}),
    sio('analog1', N('Bordbatterie', 'House battery'), 'analog', {value: 13.32, unit: 'V'}),
    sio('analog2', N('Starterbatterie', 'Starter battery'), 'analog', {value: 12.61, unit: 'V'}),
    sio('temp1', N('Innen', 'Inside'), 'temp', {value: 19.4})];
  // Alarmanlage als Kacheln
  const alsio = (id, name, kind, st) => add({key: 'satio:Alarmanlage/' + id, ieee: 'Alarmanlage/' + id, name, model: kind, vendor: 'Satellit',
    kind: 'satio', sio: kind, sat: N('Alarmanlage', 'Alarm system'), state: Object.assign({ok: true}, st)});
  const AL = [alsio('switch1', N('Alarm Abwesend', 'Alarm away'), 'switch', {on: false}), alsio('switch2', N('Alarm Nacht', 'Alarm night'), 'switch', {on: false})];
  setDevices(list);
  SIM.HK = HK;
  const k = n => list[n].key;   // Demo-Liste aus loadDemo (0 Decke, 1 Stehlampe, 2 Lightstrip, 3 Esstisch, 4 Kueche, 5 Flur, 6 Nachttisch, 7 Kaffee, 9 Bad, 10 Arbeitszimmer)
  const VIC = id => 'cerbo:' + id;

  // Grundriss: Wohnmobil, Lichter als Symbol-Kacheln mitten in den Bereichen
  const pl = normPlan({v: 'mh', l: 700, b: 232});
  const g = planGeo(pl);
  const zoneTile = (name, key) => {
    const z = pl.z.find(q => q.n === T(name)) || pl.z[0];
    const [cx, cy] = planPt(g, z.x + z.w / 2, z.y + z.h / 2);
    return {key, x: Math.round(cx - 32), y: Math.round(cy - 32), w: 64, h: 64, style: 'icon'};
  };
  const planTiles = [zoneTile('Sitzgruppe', k(0)), zoneTile('Küche', k(4)), zoneTile('Bad', k(9)), zoneTile('Bett', k(6)), zoneTile('Eingang', k(5))];

  S.layout = normLayout({rev: 1, grid: 8, names: {[k(0)]: N('Deckenlicht', 'Ceiling light')}, pages: [
    {id: 'p1', name: N('Wohnraum', 'Living'), tiles: [
      {key: k(0), x: 20, y: 16, w: 384, h: 248, icon: 'pendant'}, {key: k(1), x: 420, y: 16, w: 184, h: 116, icon: 'lamp'},
      {key: k(2), x: 620, y: 16, w: 384, h: 116, icon: 'strip'}, {key: HK, x: 420, y: 148, w: 184, h: 116},
      {key: VIC('battery'), x: 620, y: 148, w: 184, h: 116}, {key: VIC('solar'), x: 820, y: 148, w: 184, h: 116},
      {key: 'truma:d4:12:7f:30:5c:e1', x: 20, y: 280, w: 184, h: 116}, {key: EB[3], x: 220, y: 280, w: 184, h: 116},
      {key: k(7), x: 420, y: 280, w: 184, h: 116, icon: 'coffee'}, {key: AL[0], x: 620, y: 280, w: 184, h: 116},
      {key: EB[7], x: 820, y: 280, w: 184, h: 116}]},
    {id: 'gx', name: 'Victron', kind: 'gx', tiles: []},
    {id: 'heat', name: N('Heizung', 'Heating'), kind: 'heat', tiles: []},
    {id: 'lev', name: N('Wasserwaage', 'Level'), kind: 'level', tiles: []},
    {id: 'wx', name: N('Wetter', 'Weather'), kind: 'weather', tiles: []},
    {id: 'plan', name: N('Grundriss', 'Floor plan'), kind: 'plan', plan: pl, tiles: planTiles},
    {id: 'eb', name: 'E-Block', kind: 'eblock', tiles: []},
    {id: 'al', name: N('Alarm', 'Alarm'), kind: 'alarm', tiles: []}]});

  // Wasserwaage: eigene Werte statt der festen Demo-Werte
  levelTick = async function () {
    levelPoll = null;
    if (!LIVE || !isLevelPage(page())) return;
    S.liveLevel = simLevel();
    const box = document.querySelector('#content .levlive');
    if (box) {
      const h = levelPageHTML(S.liveLevel, false, (page() || {}).lrot || 0);
      if (box.dataset.h !== h) { box.innerHTML = h; box.dataset.h = h; }
    }
    levelPoll = setTimeout(levelTick, 1000);
  };
  // Kacheln in der Live-Ansicht schalten (statt „Demo: kein Panel verbunden“)
  liveAct = function (key, a, v) {
    const d = S.dev.get(key);
    if (!d) return;
    const st = d.state = d.state || {};
    if (a === 'b') { st.bri = v; st.on = v > 0; }
    else st.on = !st.on;
    if (key === AL[0] || key === AL[1]) simAlarm(key === AL[0] ? 'away' : 'night', st.on);
    renderCanvas();
  };
  simTick();
  setInterval(() => { if (!document.hidden && !S.drag) { simTick(); if (LIVE || !S.drag) renderCanvas(); } }, 2000);
  simBar();
};

// Heizung bedienen (heatBind ruft das im Simulator statt der Demo-Meldung auf)
window.SIM_heat = function (data) {
  if (data.heat) { SIM.heatOn = !!data.heat.on; if (data.heat.target != null) SIM.heatTarget = data.heat.target; }
  if (data.water) SIM.water = data.water;
  simTick();
  renderCanvas();
  toast(T('Gesendet.'));
};

function simAlarm(mode, on) {
  const st = AL_PAGE_DEMO.st;
  if (on) Object.assign(st, {mode, phase: 'exit', left: 30});
  else Object.assign(st, {mode: 'off', phase: 'idle', left: 0});
  SIM.alT = on ? Date.now() : 0;
}

function simLevel() {
  const t = (Date.now() - SIM.t0) / 1000;
  const pitch = SIM.level.pitch + 0.35 * Math.sin(t / 7), roll = SIM.level.roll + 0.5 * Math.sin(t / 11 + 1);
  const side = Math.round(-roll * 2.3 * 10) / 10, jack = Math.round(pitch * 2.0 * 10) / 10;
  const ok = Math.abs(pitch) < 0.3 && Math.abs(roll) < 0.3;
  const de = LANG === 'de';
  const note = ok ? (de ? 'Waagerecht' : 'Level') : side > 0 ? (de ? `Rechts ${String(side).replace('.', ',')} cm anheben` : `Raise right by ${side} cm`)
    : (de ? `Links ${String(-side).replace('.', ',')} cm anheben` : `Raise left by ${-side} cm`);
  return {on: true, type: 0, ramp: 10, now: {has: true, state: ok ? 0 : 1, note, pitch: Math.round(pitch * 10) / 10, roll: Math.round(roll * 10) / 10, side, jack}};
}

function simTick() {
  const t = (Date.now() - SIM.t0) / 1000;
  const de = LANG === 'de';
  const nf = (v, d) => de ? v.toFixed(d).replace('.', ',') : v.toFixed(d);
  const solar = Math.max(0, Math.round(230 + 70 * Math.sin(t / 23) + 25 * Math.sin(t / 5)));
  const dc = Math.round(58 + 12 * Math.sin(t / 9)), ac = Math.round(140 + 90 * Math.max(0, Math.sin(t / 31)));
  const v = 13.2 + solar / 1500, battW = solar - dc - ac, battA = battW / v;
  SIM.soc = Math.max(20, Math.min(100, SIM.soc + battA * 2 / 3600 / 2.0));
  const soc = SIM.soc;
  const set = (key, st) => { const d = S.dev.get(key); if (d) Object.assign(d.state = d.state || {}, st); };
  set('cerbo:solar', {pv: solar, i: solar / v, v, state: 3, state_text: 'Bulk', yield: 1.12 + t / 3600 * solar / 1000});
  set('cerbo:battery', {soc: Math.round(soc), v, i: Math.round(battA * 10) / 10, w: battW});
  set('cerbo:dc', {w: dc, v, i: dc / v});
  set('cerbo:charger', {w: ac, v, i: 0});
  set('victron:c4:5e:11:aa:bb:01', {v, i: Math.round(battA * 10) / 10, soc});
  set('victron:c4:5e:11:aa:bb:02', {pv: solar, v, i: solar / v});
  set('satio:CBE/analog1', {value: v});
  set('satio:CBE/temp1', {value: 19.4 + 0.3 * Math.sin(t / 40)});
  set('satio:CBE/tank1', {value: Math.max(5, 72 - t / 60)});
  // Victron-Seite (Format wie /api/live "gx", ui_gxov.cpp)
  // 200-Ah-Akku: Stunden bis voll bzw. leer
  const hh = battA >= 0 ? (100 - soc) * 2 / Math.max(0.5, battA) : soc * 2 / Math.max(0.5, -battA);
  const hm = `${Math.floor(hh)}\u202Fh ${Math.round((hh % 1) * 60)}\u202Fmin`;
  const rem = battA >= 0 ? (de ? 'Voll in ' : 'Full in ') + hm : (de ? 'Restzeit ' : 'Time left ') + hm;
  const W_ = n => Math.round(n) + ' W';
  const lv = [
    {k: 'gx:tank0', n: de ? 'Frischwasser' : 'Fresh water', v: Math.round(Math.max(5, 72 - t / 60)) + ' %', f: Math.max(5, 72 - t / 60), c: 0x3C8DFF, tank: true, ic: 0},
    {k: 'gx:tank1', n: de ? 'Grauwasser' : 'Grey water', v: '35 %', f: 35, c: 0x8A7B66, tank: true, ic: 0},
    {k: 'truma:d4:12:7f:30:5c:e1', n: de ? 'Gasflasche' : 'Gas bottle', v: '62 %', f: 62, c: 0xF3A43B, tank: true, ic: 1},
    {k: 'gx:temp0', n: de ? 'Kühlschrank' : 'Fridge', v: nf(5.1 + 0.4 * Math.sin(t / 30), 1) + ' °C', sub: '', ic: 4}];
  S.liveGx = {any: true, gxok: true, om: 0, nun: 1,
    fl: [false, ac > 0, battA > 0.2 || battA < -0.2, solar > 0, dc > 0, false],
    ov: [
      {t: de ? 'Netz' : 'Grid', v: '–', s1: de ? 'nicht verbunden' : 'not connected', d: true},
      {t: 'MultiPlus-II', v: W_(ac + 18), s1: de ? 'Wechselrichter' : 'Inverter', sc: 'g', p: de ? 'Ein' : 'On', pa: true},
      {t: de ? 'AC-Verbraucher' : 'AC loads', v: W_(ac), s1: '230 V'},
      {t: 'Solar', v: W_(solar), s1: 'Bulk', sc: 'a', s2: (de ? 'Heute ' : 'Today ') + nf(1.12 + t / 3600 * solar / 1000, 2) + ' kWh',
        rows: [['SmartSolar 100/30', W_(solar * 0.62), 'cerbo:solar'], ['Solar Dach', W_(solar * 0.38), 'victron:c4:5e:11:aa:bb:02']]},
      {t: de ? 'Batterie' : 'Battery', v: Math.round(soc) + ' %', f: soc, lo: soc < 15, s1: battA > 0.2 ? (de ? 'Lädt' : 'Charging') : battA < -0.2 ? (de ? 'Entlädt' : 'Discharging') : (de ? 'Ruht' : 'Idle'),
        sc: battA > 0.2 ? 'g' : battA < -0.2 ? 'a' : '', s2: `${nf(v, 2)} V  ·  ${nf(battA, 1)} A  ·  ${W_(battW)}`, st: [rem], k: 'cerbo:battery'},
      {t: de ? 'DC-Verbraucher' : 'DC loads', v: W_(dc), s1: nf(v, 1) + ' V'},
      {t: 'Orion XS', v: '0 W', s1: de ? 'Aus' : 'Off', d: true}],
    br: {ring: {f: soc, v: Math.round(soc) + ' %', st: battA > 0.2 ? (de ? 'Lädt' : 'Charging') : (de ? 'Entlädt' : 'Discharging'), sc: battA > 0.2 ? 'g' : 'a',
      ln: `${nf(v, 2)} V  ·  ${nf(battA, 1)} A`, rem, lo: soc < 15},
      cards: [{t: 'Solar', side: 'Bulk', v: W_(solar), bar: solar / 400, sub: (de ? 'Heute ' : 'Today ') + nf(1.12 + t / 3600 * solar / 1000, 2) + ' kWh', k: 'cerbo:solar'},
        {t: de ? 'Netz' : 'Grid', side: '', v: '–', bar: 0, sub: de ? 'nicht verbunden' : 'not connected', d: true},
        {t: de ? 'AC-Verbraucher' : 'AC loads', side: '230 V', v: W_(ac), bar: ac / 3000, sub: 'MultiPlus-II'},
        {t: de ? 'DC-Verbraucher' : 'DC loads', side: nf(v, 1) + ' V', v: W_(dc), bar: dc / 300, sub: ''}]},
    lv,
    nt: [{i: 1, ty: 2, d: 'SmartSolar 100/30', s: de ? 'Bulk-Laden gestartet' : 'Bulk charging started', q: false, a: true}]};
  // Heizung (heat_state-Format)
  const hd = S.dev.get(SIM.HK);
  if (hd) {
    const room = 19.0 + (SIM.heatOn ? 1.6 * (1 - Math.exp(-t / 300)) : -0.8 * (1 - Math.exp(-t / 600))) + 0.1 * Math.sin(t / 13);
    hd.online = true;
    hd.state = {has: true, connected: true, on: SIM.heatOn, running: SIM.heatOn && room < SIM.heatTarget, room, target: SIM.heatTarget, outdoor: 3.5 + Math.sin(t / 90),
      water: SIM.water, water_temp: SIM.water === 'off' ? 18 : SIM.water === 'eco' ? 40 : 60, has_water: true, energy: 'gas', el_power: 0, energy_writable: true,
      battery_v: v, status: 'OK', mode: 0, tstep: 1};
  }
  S.liveHk = SIM.HK;
  // Alarm: Verlassen-Zeit herunterzaehlen
  const st = AL_PAGE_DEMO.st;
  if (st.phase === 'exit' && SIM.alT) {
    st.left = Math.max(0, 30 - Math.round((Date.now() - SIM.alT) / 1000));
    if (!st.left) st.phase = 'armed';
  }
}

function simBar() {
  const de = LANG === 'de', live = LIVE, lang = de ? 'en' : 'de';
  const q = l => '?' + (live ? 'live' : 'editor') + (l !== 'de' ? '&lang=' + l : '');
  const b = document.createElement('div');
  b.id = 'simbar';
  b.className = live ? 'top' : '';
  b.setAttribute('data-notr', '');
  b.innerHTML = `<b>${de ? 'Simulator' : 'Simulator'}</b><span>${de ? 'Beispieldaten – nichts wird gespeichert' : 'Sample data – nothing is saved'}</span>
    <a href="${live ? '?editor' : '?live'}${de ? '' : '&lang=' + LANG}">${live ? (de ? 'Web-Editor ansehen' : 'Open web editor') : (de ? 'Panel-Ansicht' : 'Panel view')}</a>
    <a href="${q(lang)}">${de ? 'English' : 'Deutsch'}</a>
    <a href="https://github.com/cyclemat/simple-open-camper" target="_blank" rel="noopener">GitHub</a>`;
  document.body.appendChild(b);
}
