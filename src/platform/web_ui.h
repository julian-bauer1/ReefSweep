#pragma once
#if defined(REEFSWEEP_BOARD_D1_MINI)
static const char REEF_INDEX_HTML[] PROGMEM = R"REEFUI(<!doctype html>
<html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>ReefSweep · Dreheinheit</title><style>
:root{font-family:system-ui,-apple-system,Segoe UI,Arial,sans-serif;color-scheme:dark}
*{box-sizing:border-box}body{margin:0;background:#0b1620;color:#eaf0f5}header{background:#132735;padding:20px max(18px,calc((100% - 1060px)/2));border-bottom:1px solid #254453}
h1{margin:0;font-size:1.65rem;font-weight:700}header p{margin:6px 0 0;color:#a4c0cb;font-size:.88rem}
main{max-width:1060px;margin:22px auto;padding:0 16px;display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:17px}
.card{background:#142835;border:1px solid #2d4855;border-radius:16px;padding:19px;box-shadow:0 12px 28px #0002}
.full{grid-column:1/-1}.muted,.hint{color:#a9c0cb;font-size:.86rem}.hint{line-height:1.45}
h2{margin:0 0 14px;font-size:1.13rem}.big{font-size:3.3rem;font-weight:750;line-height:1.1;letter-spacing:-.04em;font-variant-numeric:tabular-nums}
.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}.fields{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}
label{display:block;color:#b8cdd6;font-size:.87rem;margin-bottom:5px}input,select{width:100%;background:#0d1f29;border:1px solid #385463;color:#fff;border-radius:10px;padding:11px;font-size:1rem}
input[type=range]{padding:0;accent-color:#2bd0bb;cursor:pointer;height:38px}.angle{font-weight:700;font-size:1.15rem;color:#85efdc}
button{border:1px solid #396071;background:#26485a;color:#fff;border-radius:11px;padding:12px 13px;font-size:.92rem;font-weight:700;cursor:pointer;min-height:45px}button:hover{filter:brightness(1.13)}button:active{transform:translateY(1px)}button:disabled{opacity:.42;cursor:not-allowed}.primary{background:#006b63;border-color:#069b89}.danger{background:#702e3b;border-color:#a15163}.ghost{background:#172d3a}
.pills{display:flex;gap:8px;flex-wrap:wrap;margin:12px 0}.pill{background:#254452;border-radius:30px;padding:6px 10px;font-size:.78rem;color:#d7f0ef}
.notice{padding:10px 12px;background:#183b43;border-radius:8px;margin-top:12px;min-height:38px;color:#bdfce9;font-size:.87rem}
.row{display:flex;align-items:center;gap:10px}.row>*{flex:1}.compact{padding:8px}.setup-note{font-size:.8rem;color:#b4cdda}.small{font-size:.85rem} @media(max-width:510px){}.mini{padding:8px 9px;min-height:37px}
[hidden]{display:none!important}
.tabnav{max-width:1060px;margin:16px auto 0;padding:0 16px;display:flex;gap:8px}
.tabnav a{flex:1;text-align:center;padding:13px 12px;border:1px solid #355361;border-radius:12px;text-decoration:none;color:#c5d9e0;background:#132735;font-weight:700}
.tabnav a.current{background:#006b63;border-color:#34d0b9;color:#fff;box-shadow:inset 0 0 0 1px #34d0b9}
button.pressed{background:#087b70!important;border-color:#73e2cd!important;color:#fff!important;box-shadow:inset 0 0 0 2px #b5fff0,0 0 0 2px #087b7060}
button.pressed.danger,button.pressed.subtle-danger{background:#733442!important;border-color:#f7a0af!important;box-shadow:inset 0 0 0 2px #f7a0af}
button.pressed:disabled{opacity:.65}
.announcer{max-width:1060px;margin:12px auto 0;padding:0 16px}
.announcer .notice{margin:0}


.stats{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}
.stat{padding:11px;border-radius:10px;background:#0e202b;border:1px solid #294855;overflow-wrap:anywhere}
.stat .key{color:#9ebcc8;font-size:.76rem;margin-bottom:5px}
.stat .val{font-size:1rem;font-weight:650;font-variant-numeric:tabular-nums}
.subtle-danger{background:#402632;border-color:#8c4e5d}
/* Dynamic zone editor: visible rows exactly match selected count. */
.zone-editor{display:flex;flex-direction:column;gap:11px;margin-top:12px}
.zone-row{border:1px solid #355665;background:#10232e;border-radius:12px;padding:12px}
.zone-row h3{margin:0 0 10px;font-size:.95rem;color:#d3f6ee}
.zone-row .fields{grid-template-columns:repeat(3,minmax(0,1fr))}
.zone-row .fields label{font-size:.78rem}
.zone-view{border:1px solid #355665;border-radius:13px;background:#0d202b;padding:9px 12px;margin:14px 0 8px}
.zone-view svg{width:100%;height:auto;max-height:340px;display:block}
#livePositionMarker{transition:cx .25s linear,cy .25s linear}
.zone-legend{display:flex;flex-wrap:wrap;gap:7px;margin-top:7px}
.zone-legend span{font-size:.79rem;padding:6px 9px;border-radius:8px;background:#1b3643}
.zone-validation{border-radius:9px;padding:10px 12px;background:#173f38;color:#baffdf;margin-top:9px;font-size:.88rem}
.zone-validation.bad{background:#5a2b37;color:#ffd4d9}
input.invalid{border-color:#f28b95!important;box-shadow:0 0 0 1px #f28b95}
@media(max-width:620px){.zone-row .fields{grid-template-columns:1fr 1fr}}
footer{max-width:1060px;margin:0 auto 24px;padding:0 18px;color:#9db5bf;font-size:.8rem}

@media(max-width:760px){main{grid-template-columns:1fr;margin-top:14px}.full{grid-column:auto}header{padding:16px}.card{padding:16px}.big{font-size:2.6rem}}

/* User profiles intentionally use a calm, light surface like the native app. */
.flow-section{background:linear-gradient(145deg,#f6fbff,#eaf5fa);color:#132d40;border-color:#d4e5eb;padding:22px}
.flow-section h2{font-size:1.5rem;margin-bottom:6px}.flow-section h3{margin:0 0 8px;font-size:1.08rem}
.flow-section .hint,.flow-section label{color:#526d81}.flow-section input,.flow-section select{background:#fff;color:#16364a;border-color:#c8dbe4;color-scheme:light}
.flow-section button{background:#edf5fa;color:#214558;border-color:#c7dce7}.flow-section button.primary{background:#008b99;color:#fff;border-color:#008b99}
.flow-section button:focus-visible,.flow-section input:focus-visible,.flow-section select:focus-visible{outline:3px solid #2483e1;outline-offset:3px}
.flow-eyebrow{color:#258b9a;font-size:.7rem;letter-spacing:.15em;font-weight:800;margin-bottom:6px}.flow-head{display:flex;align-items:center;justify-content:space-between;gap:12px}
.flow-badge{border-radius:16px;background:#d3f4ef;color:#006b69;padding:6px 10px;font-size:.76rem;font-weight:750;white-space:nowrap}
.flow-tabs{display:flex;padding:4px;background:#dfeaf1;border-radius:12px;gap:4px;margin:18px 0}.flow-tabs button{border:0;background:transparent;flex:1;min-height:42px}.flow-tabs button.selected{background:#008e9c;color:#fff;box-shadow:0 3px 7px #08798a30}
.profile-cards{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}.profile-card{background:#ffffffc7;border:1px solid #dbe7ed;border-left:4px solid var(--profile-color);border-radius:15px;padding:17px;box-shadow:0 5px 12px #133d5410;min-width:0}.profile-card h3{overflow-wrap:anywhere}.profile-card .flow-head>div{flex:1;min-width:0}.profile-card p{margin:8px 0 12px}.profile-card.unconfigured{opacity:.85;background:#f8fbfd}.profile-card .flow-badge{background:#edf3f7;color:#47617a}.profile-card.active .flow-badge{background:#c4f3e9;color:#007769}.profile-icon{width:43px;height:43px;display:flex;align-items:center;justify-content:center;border-radius:50%;font-size:1.6rem;color:var(--profile-color);background:#edf8fb;flex-shrink:0}
.profile-stats{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin:15px 0}.profile-stat span{display:block;color:#61798a;font-size:.73rem}.profile-stat strong{font-size:.91rem}.profile-card-actions{display:flex;gap:8px;flex-wrap:wrap}.profile-card-actions button{flex:1;min-height:38px;font-size:.8rem;padding:8px}.profile-meta{margin-top:14px;font-size:.8rem;color:#56758a;line-height:1.45}
.profile-editor{margin-top:17px;padding:20px;background:#fff;border:1px solid #cfdee7;border-radius:15px}.profile-editor .fields{margin:14px 0}
.profile-zone-buttons{display:flex;gap:8px;flex-wrap:wrap;margin:13px 0}.profile-zone-buttons button{min-width:49px;flex:1;max-width:76px;padding:8px}.profile-zone-buttons button.selected{background:#009ca6;border-color:#008f9b;color:#fff}.profile-zone-arc{width:100%;max-height:300px;display:block;margin:8px 0}.flow-advanced{margin:14px 0;border-top:1px solid #d9e5ec;padding-top:12px}.flow-advanced summary{cursor:pointer;color:#315e76;font-weight:650}.profile-zone-row{padding:12px;margin:10px 0;background:#f2f7fa;border-radius:10px}.profile-zone-row .fields{margin:7px 0;grid-template-columns:repeat(3,minmax(0,1fr))}
.flow-validation{background:#ddf4eb;color:#156b56;padding:11px 13px;border-radius:10px;font-size:.82rem;line-height:1.45;margin:12px 0}.flow-validation.bad{background:#ffe8e9;color:#963345}.flow-validation.warn{background:#fff3d8;color:#805e1a}.flow-actions{display:flex;gap:10px;flex-wrap:wrap}.flow-actions button{flex:1}.flow-actions .primary{flex:2}.flow-switch{display:flex;align-items:center;gap:12px;padding:13px;background:#fff;border:1px solid #d6e4ec;border-radius:12px;font-weight:650}.flow-switch input{width:22px;height:22px;accent-color:#008e9c}.flow-switch span{flex:1}
.schedule-visual{background:#fff9;border:1px solid #d7e5eb;border-radius:14px;margin:14px 0;padding:14px}.schedule-clock{width:100%;max-height:355px;display:block}.schedule-visual .flow-tabs{max-width:320px;margin:0 auto 7px}.schedule-entry{display:grid;grid-template-columns:1fr 1fr 1.15fr auto;gap:9px;align-items:end;background:#fff;border:1px solid #dbe6ed;border-left:4px solid var(--profile-color);padding:12px;border-radius:11px;margin:10px 0}.schedule-entry label{font-size:.73rem}.schedule-entry input,.schedule-entry select{padding:9px;font-size:.89rem}.schedule-entry button{min-height:40px;padding:7px 12px}.schedule-entry-note{grid-column:1/-1;color:#6c8190;font-size:.72rem}.schedule-legend{display:flex;gap:8px;flex-wrap:wrap;margin-top:15px}.schedule-legend span{flex:1;min-width:110px;border-radius:9px;border-top:4px solid var(--profile-color);background:#fff;padding:9px;font-size:.8rem;overflow-wrap:anywhere}.schedule-timeline{padding:22px 8px 10px}.schedule-track{height:76px;position:relative;background:#d9e3eb;border-radius:10px;overflow:hidden}.schedule-track span{position:absolute;height:100%;display:flex;justify-content:center;align-items:center;color:#fff;font-size:.8rem;font-weight:750;overflow:hidden;border-right:2px solid white}.schedule-hours{display:flex;justify-content:space-between;color:#586f82;font-size:.75rem;margin:10px 0}
@media(max-width:620px){.flow-section{padding:15px}.profile-cards{grid-template-columns:1fr}.flow-head{align-items:flex-start}.profile-editor{padding:14px}.profile-zone-row .fields{grid-template-columns:1fr 1fr}.schedule-entry{grid-template-columns:1fr 1fr 40px}.schedule-entry .schedule-profile-field{grid-column:1/3;grid-row:2}.schedule-entry .schedule-remove{grid-column:3;grid-row:1/3;align-self:center}.flow-head h2{font-size:1.3rem}.flow-badge{white-space:normal;text-align:right}.tabnav a{padding:11px 6px}}
</style></head><body>
<header><h1>🌊 ReefSweep</h1><p>Lokale Strömungs-Dreheinheit · Firmware <span id="fwVersion">wird gelesen…</span> · ESP8266</p></header>
<nav class="tabnav" aria-label="Ansicht wählen"><a href="/" id="navCustomer">Steuerung</a><a href="/debug" id="navDebug">Service &amp; Debug</a></nav>
<div class="announcer"><div id="message" class="notice" role="status" aria-live="polite" hidden></div></div>
<main id="pageCustomer" class="page">
<section class="card full"><h2>Schwenkbereich</h2>
<div class="row"><div class="muted">Grau: ±90° · Farben: aktive Zonen</div><div style="text-align:right"><span class="pill" id="mode">Bereit</span><div class="muted" id="netstatus" style="margin-top:10px">Verbinde…</div></div></div>
<div class="zone-view"><svg id="zoneArcSvg" viewBox="0 0 360 360" role="img" aria-label="Dynamischer Schwenkbogen mit Zonen und aktueller Sollposition"></svg><div class="zone-legend" id="zoneLegend">Zonen werden geladen…</div></div>
<div class="hint">Punkt = Sollposition (nicht gemessen).</div>
</section>

<section class="card full flow-section" id="flowWorkspace" aria-label="Profile und täglicher Zeitplan">
<div class="flow-head"><div><div class="flow-eyebrow">DEIN TAGESRHYTHMUS</div><h2>Profile &amp; Zeitplan</h2><p class="hint" style="margin:0">Bis zu vier Strömungsprofile – für Tag, Nacht und individuelle Szenen.</p></div><span class="flow-badge" id="profilesActive">Wird geladen…</span></div>
<div class="flow-tabs" role="tablist" aria-label="Profile oder Zeitplan"><button id="profilesTab" role="tab" aria-selected="true" aria-controls="profilesPanel" class="selected" onclick="showFlowPane('profiles')">☀ Profile</button><button id="scheduleTab" role="tab" aria-selected="false" aria-controls="schedulePanel" onclick="showFlowPane('schedule')">◷ Zeitplan</button></div>
<div id="profilesUnavailable" class="flow-validation warn" hidden></div>
<div id="profilesPanel" role="tabpanel" aria-labelledby="profilesTab">
<div class="profile-card" style="--profile-color:#009eaa;margin-bottom:16px"><h3>Gemeinsamer Zonenplan</h3><p id="sharedPlanSummary">Ein Plan für alle vier Profile: Grenzen und Zonensymbole gemeinsam; aktive Zonen und Geschwindigkeiten individuell.</p><button id="sharedPlanOpen" onclick="openSharedPlan()">Gemeinsamen Zonenplan bearbeiten</button><p id="sharedPlanReview" class="flow-validation warn" hidden></p></div>
<div id="sharedPlanEditor" class="profile-editor" hidden>
<div class="flow-head"><h3>Gemeinsamer Zonenplan</h3><button onclick="closeSharedPlan()">Schließen</button></div>
<p class="hint">Gilt für alle Profile. Vorhandene Werte bleiben nach Zonennummer erhalten. Neue Zonen sind in allen Profilen inaktiv und starten mit 12 °/s.</p>
<div class="fields"><div><label for="sharedPlanLeft">Linke Grenze (°)</label><input id="sharedPlanLeft" type="number" step="0.1" oninput="sharedPlanInputs()"></div><div><label for="sharedPlanRight">Rechte Grenze (°)</label><input id="sharedPlanRight" type="number" step="0.1" oninput="sharedPlanInputs()"></div><div><label for="sharedPlanCount">Anzahl gemeinsamer Zonen</label><select id="sharedPlanCount" onchange="sharedPlanCountChanged()"><option value="1">1</option><option value="2">2</option><option value="3">3</option><option value="4">4</option><option value="5">5</option><option value="6">6</option></select></div></div>
<div id="sharedPlanRow1" class="profile-zone-row"><h3>Zone 1</h3><div class="fields"><div><label for="sharedPlanIcon1">Zonensymbol für alle Profile</label><select id="sharedPlanIcon1" onchange="sharedPlanInputs()"></select></div><div id="sharedPlanBoundaryRow1"><label for="sharedPlanBoundary1">Grenze nach Zone 1 (°)</label><input id="sharedPlanBoundary1" type="number" step="0.1" oninput="sharedPlanInputs()"></div></div></div><div id="sharedPlanRow2" class="profile-zone-row"><h3>Zone 2</h3><div class="fields"><div><label for="sharedPlanIcon2">Zonensymbol für alle Profile</label><select id="sharedPlanIcon2" onchange="sharedPlanInputs()"></select></div><div id="sharedPlanBoundaryRow2"><label for="sharedPlanBoundary2">Grenze nach Zone 2 (°)</label><input id="sharedPlanBoundary2" type="number" step="0.1" oninput="sharedPlanInputs()"></div></div></div><div id="sharedPlanRow3" class="profile-zone-row"><h3>Zone 3</h3><div class="fields"><div><label for="sharedPlanIcon3">Zonensymbol für alle Profile</label><select id="sharedPlanIcon3" onchange="sharedPlanInputs()"></select></div><div id="sharedPlanBoundaryRow3"><label for="sharedPlanBoundary3">Grenze nach Zone 3 (°)</label><input id="sharedPlanBoundary3" type="number" step="0.1" oninput="sharedPlanInputs()"></div></div></div><div id="sharedPlanRow4" class="profile-zone-row"><h3>Zone 4</h3><div class="fields"><div><label for="sharedPlanIcon4">Zonensymbol für alle Profile</label><select id="sharedPlanIcon4" onchange="sharedPlanInputs()"></select></div><div id="sharedPlanBoundaryRow4"><label for="sharedPlanBoundary4">Grenze nach Zone 4 (°)</label><input id="sharedPlanBoundary4" type="number" step="0.1" oninput="sharedPlanInputs()"></div></div></div><div id="sharedPlanRow5" class="profile-zone-row"><h3>Zone 5</h3><div class="fields"><div><label for="sharedPlanIcon5">Zonensymbol für alle Profile</label><select id="sharedPlanIcon5" onchange="sharedPlanInputs()"></select></div><div id="sharedPlanBoundaryRow5"><label for="sharedPlanBoundary5">Grenze nach Zone 5 (°)</label><input id="sharedPlanBoundary5" type="number" step="0.1" oninput="sharedPlanInputs()"></div></div></div><div id="sharedPlanRow6" class="profile-zone-row"><h3>Zone 6</h3><div class="fields"><div><label for="sharedPlanIcon6">Zonensymbol für alle Profile</label><select id="sharedPlanIcon6" onchange="sharedPlanInputs()"></select></div></div></div>
<div id="sharedPlanValidation" class="flow-validation" role="status"></div><button id="sharedPlanSave" class="primary" onclick="saveSharedPlan()">Gemeinsamen Zonenplan speichern</button>
</div>
<div id="profileCards" class="profile-cards"></div>
<div id="profileEditor" class="profile-editor" hidden>
<div class="flow-head"><h3 id="profileEditorTitle">Profil bearbeiten</h3><button class="mini" onclick="closeProfileEditor()" aria-label="Profilbearbeitung schließen">Schließen</button></div>
<label for="profileName">Profilname</label><input id="profileName" maxlength="32" autocomplete="off" oninput="profileInputs()">
<div style="margin-top:17px"><label for="profileIcon">Profilsymbol</label><select id="profileIcon" onchange="profileInputs()"></select><p class="hint">Frei wählbare Kennzeichnung, ohne Einfluss auf Bewegung oder Zeitplan.</p></div>
<h3 style="margin-top:18px">Aktive Zonen</h3><p class="hint">Wähle einen zusammenhängenden Bereich. Zwischen getrennten Zonen müsste die Dreheinheit eine ausgeschaltete Zone durchfahren.</p>
<div class="profile-zone-buttons" id="profileZoneButtons"></div><svg class="profile-zone-arc" id="profileZoneArc" viewBox="0 0 360 360" role="img" aria-label="Aktive Zonen des Profils"></svg>
<div class="flow-advanced" id="profileGeometry"><h3>Individuelle Werte je Zone</h3><p class="hint">Geschwindigkeit und Pausen gelten nur für dieses Profil. Grenzen und Zonensymbole stammen aus dem gemeinsamen Zonenplan.</p><p id="profileReviewHint" class="flow-validation warn" hidden>Nach der Umstellung bitte alle Zonenzuordnungen prüfen. Erst Speichern gibt dieses Profil wieder frei.</p>
<input id="profileLeft" type="hidden"><input id="profileRight" type="hidden"><input id="profileCount" type="hidden">
<div id="profileZoneRow1" class="profile-zone-row"><h3>Zone 1</h3><div class="fields"><select id="profileZoneIcon1" hidden aria-hidden="true"></select><div><label for="profileZoneSpeed1">Geschwindigkeit (°/s)</label><input id="profileZoneSpeed1" type="number" min="0.2" max="90" step="0.1" oninput="profileInputs()"></div><div id="profileBoundaryRow1" hidden><input id="profileBoundary1" type="hidden"></div><div id="profilePauseRow1"><label for="profilePause1">Pause am Übergang (ms)</label><input id="profilePause1" type="number" min="0" max="120000" step="100" oninput="profileInputs()"></div></div></div><div id="profileZoneRow2" class="profile-zone-row"><h3>Zone 2</h3><div class="fields"><select id="profileZoneIcon2" hidden aria-hidden="true"></select><div><label for="profileZoneSpeed2">Geschwindigkeit (°/s)</label><input id="profileZoneSpeed2" type="number" min="0.2" max="90" step="0.1" oninput="profileInputs()"></div><div id="profileBoundaryRow2" hidden><input id="profileBoundary2" type="hidden"></div><div id="profilePauseRow2"><label for="profilePause2">Pause am Übergang (ms)</label><input id="profilePause2" type="number" min="0" max="120000" step="100" oninput="profileInputs()"></div></div></div><div id="profileZoneRow3" class="profile-zone-row"><h3>Zone 3</h3><div class="fields"><select id="profileZoneIcon3" hidden aria-hidden="true"></select><div><label for="profileZoneSpeed3">Geschwindigkeit (°/s)</label><input id="profileZoneSpeed3" type="number" min="0.2" max="90" step="0.1" oninput="profileInputs()"></div><div id="profileBoundaryRow3" hidden><input id="profileBoundary3" type="hidden"></div><div id="profilePauseRow3"><label for="profilePause3">Pause am Übergang (ms)</label><input id="profilePause3" type="number" min="0" max="120000" step="100" oninput="profileInputs()"></div></div></div><div id="profileZoneRow4" class="profile-zone-row"><h3>Zone 4</h3><div class="fields"><select id="profileZoneIcon4" hidden aria-hidden="true"></select><div><label for="profileZoneSpeed4">Geschwindigkeit (°/s)</label><input id="profileZoneSpeed4" type="number" min="0.2" max="90" step="0.1" oninput="profileInputs()"></div><div id="profileBoundaryRow4" hidden><input id="profileBoundary4" type="hidden"></div><div id="profilePauseRow4"><label for="profilePause4">Pause am Übergang (ms)</label><input id="profilePause4" type="number" min="0" max="120000" step="100" oninput="profileInputs()"></div></div></div><div id="profileZoneRow5" class="profile-zone-row"><h3>Zone 5</h3><div class="fields"><select id="profileZoneIcon5" hidden aria-hidden="true"></select><div><label for="profileZoneSpeed5">Geschwindigkeit (°/s)</label><input id="profileZoneSpeed5" type="number" min="0.2" max="90" step="0.1" oninput="profileInputs()"></div><div id="profileBoundaryRow5" hidden><input id="profileBoundary5" type="hidden"></div><div id="profilePauseRow5"><label for="profilePause5">Pause am Übergang (ms)</label><input id="profilePause5" type="number" min="0" max="120000" step="100" oninput="profileInputs()"></div></div></div><div id="profileZoneRow6" class="profile-zone-row"><h3>Zone 6</h3><div class="fields"><select id="profileZoneIcon6" hidden aria-hidden="true"></select><div><label for="profileZoneSpeed6">Geschwindigkeit (°/s)</label><input id="profileZoneSpeed6" type="number" min="0.2" max="90" step="0.1" oninput="profileInputs()"></div></div></div>
</div>
<div class="fields"><div><label for="profileAccel">Sanfte Beschleunigung (°/s²)</label><input id="profileAccel" type="number" min="1" max="1000" step="1" oninput="profileInputs()"></div><div><label for="profileDwell">Pause an den Endlagen (ms)</label><input id="profileDwell" type="number" min="0" max="120000" step="100" oninput="profileInputs()"></div></div>
<div id="profileValidation" class="flow-validation" role="status"></div><button id="profileSaveBtn" class="primary" style="width:100%" onclick="saveProfile()">Profil speichern</button><button id="profileDeleteBtn" class="mini" style="width:100%;margin-top:10px" onclick="deleteProfile()">Profil löschen</button>
</div>
<p class="profile-meta">Jedes Profil speichert eigene Geschwindigkeiten, aktive Zonen, Beschleunigung und Pausen im gemeinsamen Zonenplan. Ein Profilwechsel startet einen ausgeschalteten Motor nicht. Motor AUS und Pause bleiben bestehen. Im Handbetrieb, während der Fütterungspause oder Kalibrierung wird der Wechsel vorgemerkt.</p>
</div>
<div id="schedulePanel" role="tabpanel" aria-labelledby="scheduleTab" hidden>
<label class="flow-switch" for="scheduleEnabled"><input type="checkbox" id="scheduleEnabled" onchange="scheduleInputs(true)"><span>Täglichen Zeitplan aktivieren</span><span class="hint" style="flex:0;white-space:nowrap">24 Stunden</span></label>
<div id="scheduleClockState" class="flow-validation warn">Die Geräteuhr wird gelesen…</div><button id="scheduleClockRefresh" class="mini" onclick="loadProfiles(false)">Gerätezeit aktualisieren</button>
<div class="schedule-visual"><div class="flow-tabs" role="tablist" aria-label="Zeitplanansicht"><button id="scheduleCircleBtn" class="selected" role="tab" aria-selected="true" onclick="scheduleView('circle')">24-Stunden-Kreis</button><button id="scheduleTimelineBtn" role="tab" aria-selected="false" onclick="scheduleView('timeline')">Zeitstrahl</button></div><svg id="scheduleClock" class="schedule-clock" viewBox="0 0 360 360" role="img" aria-label="Täglicher 24-Stunden-Zeitplan"></svg><div id="scheduleTimeline" class="schedule-timeline" hidden><div id="scheduleTrack" class="schedule-track"></div><div class="schedule-hours"><span>00:00</span><span>06:00</span><span>12:00</span><span>18:00</span><span>24:00</span></div></div></div>
<div class="flow-head"><h3>Zeitfenster</h3><button id="scheduleAddBtn" class="mini" onclick="addScheduleEntry()">+ Zeitfenster</button></div><div id="scheduleEntries"></div>
<button id="scheduleExampleBtn" class="mini" onclick="scheduleExample()">Vorlage: 08–20 Uhr / 20–08 Uhr</button>
<div id="scheduleValidation" class="flow-validation" role="status"></div><div class="flow-actions"><button onclick="reloadFlowDraft()">Neu laden</button><button id="scheduleSaveBtn" class="primary" onclick="saveSchedule()">Zeitplan speichern</button></div>
<div id="scheduleLegend" class="schedule-legend"></div>
<p class="profile-meta">Der Zeitplan läuft im Gerät, auch bei geschlossener App. Zeitzone: Europa/Berlin mit automatischer Sommerzeit. Anfang inklusive, Ende exklusive; z. B. 20:00–08:00 geht über Mitternacht. Gleiche Anfangs- und Endzeit bedeutet einen ganzen Tag und ist nur als einzelnes Zeitfenster möglich.</p>
</div>
<div class="profile-meta" id="profilesSaveState"></div><button id="profilesSaveRefresh" class="mini" style="margin-top:8px" onclick="refreshProfileSaveStatus()">Speicherstatus prüfen</button>
</section>
<section class="card full"><h2>Zonensteuerung</h2>
<p class="hint" id="activeProfileZonesHint">Die folgenden Einstellungen bearbeiten die aktuell angewendete Drehung.</p><button id="profileZoneEditActive" class="mini" onclick="editActiveProfile()" hidden>Aktives Profil bearbeiten</button>

<div class="fields">
 <div><label for="zoneCount">Anzahl Zonen</label><select id="zoneCount" onchange="zoneCountChanged()"><option value="1">1 Zone</option><option value="2">2 Zonen</option><option value="3">3 Zonen</option><option value="4">4 Zonen</option><option value="5">5 Zonen</option><option value="6">6 Zonen</option></select></div>
 <div><label>Aktive Zone</label><div class="notice" id="zoneState">Wird geladen…</div></div>
 <div><label for="zoneLeft">Linker Schwenkwinkel (°)</label><input id="zoneLeft" type="number" min="-90" max="89" step="0.5" value="-90" oninput="zoneInputs(true)"></div>
 <div><label for="zoneRight">Rechter Schwenkwinkel (°)</label><input id="zoneRight" type="number" min="-89" max="90" step="0.5" value="90" oninput="zoneInputs(true)"></div>
 
</div>
<div id="zoneValidation" class="zone-validation" role="status" aria-live="polite">Zonen werden geprüft…</div>
<div class="zone-editor" id="zoneFields"><div class="zone-row" id="zoneRow1" hidden><h3>Zone 1 <span class="hint" id="zoneSpan1"></span></h3><div class="fields">
<div><label for="zoneSpeed1">Geschwindigkeit (°/s)</label><input id="zoneSpeed1" type="number" min="0.2" max="90" step="0.5" value="12" oninput="zoneInputs(true)"></div><div id="zoneBoundaryRow1"><label for="zoneBoundary1">Ende Zone 1 / Beginn Zone 2 (°)</label><input id="zoneBoundary1" type="number" min="-44" max="44" step="0.5" value="0" oninput="zoneInputs(true)"></div>
<div id="zonePauseRow1"><label for="zonePause1">Pause am Übergang (ms)</label><input id="zonePause1" type="number" min="0" max="120000" step="100" value="0" oninput="zoneInputs(true)"></div></div></div><div class="zone-row" id="zoneRow2" hidden><h3>Zone 2 <span class="hint" id="zoneSpan2"></span></h3><div class="fields">
<div><label for="zoneSpeed2">Geschwindigkeit (°/s)</label><input id="zoneSpeed2" type="number" min="0.2" max="90" step="0.5" value="12" oninput="zoneInputs(true)"></div><div id="zoneBoundaryRow2"><label for="zoneBoundary2">Ende Zone 2 / Beginn Zone 3 (°)</label><input id="zoneBoundary2" type="number" min="-44" max="44" step="0.5" value="0" oninput="zoneInputs(true)"></div>
<div id="zonePauseRow2"><label for="zonePause2">Pause am Übergang (ms)</label><input id="zonePause2" type="number" min="0" max="120000" step="100" value="0" oninput="zoneInputs(true)"></div></div></div><div class="zone-row" id="zoneRow3" hidden><h3>Zone 3 <span class="hint" id="zoneSpan3"></span></h3><div class="fields">
<div><label for="zoneSpeed3">Geschwindigkeit (°/s)</label><input id="zoneSpeed3" type="number" min="0.2" max="90" step="0.5" value="12" oninput="zoneInputs(true)"></div><div id="zoneBoundaryRow3"><label for="zoneBoundary3">Ende Zone 3 / Beginn Zone 4 (°)</label><input id="zoneBoundary3" type="number" min="-44" max="44" step="0.5" value="0" oninput="zoneInputs(true)"></div>
<div id="zonePauseRow3"><label for="zonePause3">Pause am Übergang (ms)</label><input id="zonePause3" type="number" min="0" max="120000" step="100" value="0" oninput="zoneInputs(true)"></div></div></div><div class="zone-row" id="zoneRow4" hidden><h3>Zone 4 <span class="hint" id="zoneSpan4"></span></h3><div class="fields">
<div><label for="zoneSpeed4">Geschwindigkeit (°/s)</label><input id="zoneSpeed4" type="number" min="0.2" max="90" step="0.5" value="12" oninput="zoneInputs(true)"></div><div id="zoneBoundaryRow4"><label for="zoneBoundary4">Ende Zone 4 / Beginn Zone 5 (°)</label><input id="zoneBoundary4" type="number" min="-44" max="44" step="0.5" value="0" oninput="zoneInputs(true)"></div>
<div id="zonePauseRow4"><label for="zonePause4">Pause am Übergang (ms)</label><input id="zonePause4" type="number" min="0" max="120000" step="100" value="0" oninput="zoneInputs(true)"></div></div></div><div class="zone-row" id="zoneRow5" hidden><h3>Zone 5 <span class="hint" id="zoneSpan5"></span></h3><div class="fields">
<div><label for="zoneSpeed5">Geschwindigkeit (°/s)</label><input id="zoneSpeed5" type="number" min="0.2" max="90" step="0.5" value="12" oninput="zoneInputs(true)"></div><div id="zoneBoundaryRow5"><label for="zoneBoundary5">Ende Zone 5 / Beginn Zone 6 (°)</label><input id="zoneBoundary5" type="number" min="-44" max="44" step="0.5" value="0" oninput="zoneInputs(true)"></div>
<div id="zonePauseRow5"><label for="zonePause5">Pause am Übergang (ms)</label><input id="zonePause5" type="number" min="0" max="120000" step="100" value="0" oninput="zoneInputs(true)"></div></div></div><div class="zone-row" id="zoneRow6" hidden><h3>Zone 6 <span class="hint" id="zoneSpan6"></span></h3><div class="fields">
<div><label for="zoneSpeed6">Geschwindigkeit (°/s)</label><input id="zoneSpeed6" type="number" min="0.2" max="90" step="0.5" value="12" oninput="zoneInputs(true)"></div></div></div></div>
<div class="grid" style="margin-top:12px"><button class="primary" id="zoneApplyBtn" onclick="applyZones(false)">Live übernehmen</button><button id="zoneSaveBtn" onclick="applyZones(true)">Übernehmen &amp; speichern</button></div>

</section>
<section class="card"><h2>Bewegung</h2>
<div class="grid"><button id="toggleAutoBtn" class="primary" aria-pressed="false" onclick="toggleAuto()">▶ Pendeln starten</button><button id="offCustomer" class="subtle-danger" aria-pressed="true" onclick="motorOff()">■ Motor AUS</button></div>
<button id="feedBtn" class="ghost" style="width:100%;margin-top:10px" aria-pressed="false" onclick="toggleFeed()">🐟 Fütterungspause · 5 Min.</button>
<p class="hint">Pause hält die Position. Motor AUS beendet das PWM-Signal.</p></section>
<section class="card"><h2>Manuelle Positionierung</h2><label for="manual">Zielwinkel <span class="angle" id="manualVal">0°</span></label><input id="manual" type="range" min="-90" max="90" step="1" value="0" oninput="document.getElementById('manualVal').textContent=this.value+'°'">
<div class="grid"><button class="mini" onclick="manualSet(-10)">−10°</button><button class="mini" onclick="manualSet(0)">Mitte 0°</button><button class="mini" onclick="manualSet(10)">+10°</button><button class="primary mini" id="manualGoBtn" aria-pressed="false" onclick="manualGo()">Ziel anfahren</button></div>
<p class="hint">Manueller Zielwinkel mit Bewegungsrampe.</p></section>

</main>
<main id="pageDebug" class="page" hidden>
<section class="card full" id="sgCard" hidden>
<h2>Schrittmotor · SG115</h2>
<p class="hint">Nur am trockenen Prüfstand. Suche aus aktueller Lage, zuerst nach links. Beide Anschläge müssen montiert sein. Danach hält der Motor die Mitte. AUS löscht die Positionsreferenz.</p>
<div id="sgState" class="notice" role="status"></div>
<div class="grid"><button id="sgHome" class="primary" onclick="sgHome()">Beide Anschläge kalibrieren</button>
<button onclick="sgRequest({cmd:'cancel'})">Motor AUS</button><button onclick="sgRequest()">Status lesen</button></div>
<h3>Nachreferenzierung im Automatikbetrieb</h3>
<label for="sgInterval">Minuten (0 = aus)</label><input id="sgInterval" type="number" min="0" max="1440" value="60">
<label for="sgSpeed">Annäherung und Rückweg · maximal °/s</label><input type="number" id="sgSpeed" min="1" max="10" value="5">
<label for="sgSide">Seite</label><select id="sgSide"><option value="-1">Links</option><option value="1">Rechts</option></select>
<button id="sgSet" onclick="sgOptions()">Bis zum Neustart übernehmen</button>
<p id="sgTiming"></p><p id="sgDiag"></p>
<p class="hint">Nach Ablauf der Frist fährt die Achse am nächsten geeigneten Umkehrpunkt über die Profilgrenze bis zum Anschlag. Bei kurzem Anlauf fährt sie davor kurz nach innen. Nach Neustart gelten 60 min, links, höchstens 5 °/s. HTTP kann während der Suche verzögert sein. Motorversorgung zum Abschalten erreichbar halten.</p>
</section>
<section class="card full"><h2>Diagnose</h2><p class="hint">Status beim Öffnen geladen; anschließend nur auf Anforderung aktualisiert. Die Position ist ein Sollwert, keine gemessene Motorposition.</p><button class="mini" onclick="refresh()">Diagnose aktualisieren</button><div id="debugGrid" class="stats"></div>
<div class="pills"><span class="pill" id="armed">Servo AUS</span><span class="pill" id="debugMode">STOPPED</span></div><div id="details" class="hint" style="margin-top:10px"></div></section>
<section id="bootOptions" class="card"><h2>Start nach Neustart</h2><div class="notice" id="autoBootState">Wiederanlauf-Einstellung wird geladen…</div>
<div class="grid" style="margin-top:8px"><button id="bootOnBtn" aria-pressed="false" onclick="setBootAuto(true)">Automatik EIN</button><button id="bootOffBtn" aria-pressed="false" onclick="setBootAuto(false)">Automatik AUS</button></div></section>
<section class="card full"><h2>Technische Bewegungsparameter</h2>
<p class="hint">Beschleunigung und äußere Endlagenpause – live änderbar.</p>
<div class="fields">
<div><label for="accel">Beschleunigung (°/s²)</label><input id="accel" type="number" min="1" max="1000" step="5"></div>
<div><label for="dwell">Pause an äußerer Endlage (ms)</label><input id="dwell" type="number" min="0" max="120000" step="100"></div></div>
<div class="grid" style="margin-top:12px"><button class="primary" id="configApplyBtn" onclick="applyConfig(false)">Live übernehmen</button><button id="configSaveBtn" onclick="applyConfig(true)">Übernehmen &amp; speichern</button></div>
<div class="hint" id="saveStatus">Flash-Speicherstatus wird geladen…</div>
</section>
<section id="servoCal" class="card"><h2>Kalibrierassistent (180-Grad-Servo)</h2>
<p class="hint">Nur bei freier Mechanik kalibrieren. Position ist beim Servo ein Sollwert, keine Messung.</p>
<div class="grid"><button class="primary" onclick="calib('begin')">Kalibrierung starten</button><button class="danger" onclick="calib('abort')">Abbrechen / Servo AUS</button></div>
<div class="grid" style="margin-top:10px"><button onclick="calib('jog',-1)">-1 Grad</button><button onclick="calib('jog',-0.2)">-0.2 Grad</button><button onclick="calib('jog',0.2)">+0.2 Grad</button><button onclick="calib('jog',1)">+1 Grad</button></div>
<div class="grid" style="margin-top:10px"><button onclick="calib('center')">Mitte als 0 setzen</button><button onclick="calib('left')">Linke Grenze setzen</button><button onclick="calib('right')">Rechte Grenze setzen</button><button class="primary" onclick="calib('finish')">Kalibrierung übernehmen</button></div>
<div class="notice" id="calInfo"></div>
<p class="hint">Mitte optional zuerst (max. ±8°), dann links/rechts setzen. Abschluss speichert die Grenzen und erhält gültige Zonen.</p>
</section>
<section class="card full"><h2>Netzwerk & Gerät</h2><p class="hint">Nach jedem Neustart 10 Minuten offenes Setup-WLAN ohne Passwort. Der Webserver benötigt keine Anmeldung. Nur im vertrauenswürdigen Umfeld verwenden.</p>
<div class="pills"><span class="pill" id="ssid">WLAN: –</span><span class="pill" id="ip">IP: –</span></div>
<div class="notice" id="localTime">Zeit über Fritzbox/NTP: noch nicht synchronisiert</div>
<div class="notice" id="wifiConnection">Verbindungsstatus wird geladen…</div>
<div class="notice" id="apWindow">Setup-AP: Verfügbarkeit wird geprüft…</div>
<div id="wifiAddress" class="hint" style="margin:10px 0"></div>
<div><label for="wifiSelect">Verfügbare WLAN-Netze (2,4 GHz)</label><select id="wifiSelect" onchange="wifiSelected()"><option value="">Netze werden gesucht…</option></select></div>
<div class="grid" style="margin:8px 0"><button class="mini" onclick="scanWifi(true)">Netze neu suchen</button><span class="hint" id="wifiScanStatus">Scan wird vorbereitet…</span></div>
<div><label for="wifiSsid">SSID (automatisch ausgewählt; manuell nur bei verborgenem WLAN)</label><input id="wifiSsid" placeholder="2,4-GHz-WLAN" maxlength="32" autocomplete="off"></div>
<div style="margin-top:10px"><label for="wifiPass">WLAN-Passwort</label><input id="wifiPass" type="password" placeholder="Mindestens 8 Zeichen" maxlength="64" autocomplete="new-password"></div>
<div class="grid" style="margin-top:12px"><button class="primary" onclick="saveWifi()">WLAN verbinden</button><button class="danger" onclick="resetWifi()">WLAN zurücksetzen</button></div>
<p class="hint">Der ReefSweep-AP bleibt ohne erfolgreiche Heim-WLAN-Einrichtung erreichbar; nach erfolgreicher Einrichtung schließt er nach Bestätigung oder Ablauf des Einrichtungsfensters. Danach schaltet nur der AP ab; der Motorbetrieb läuft unabhängig weiter. Für erneuten AP-Zugriff das Gerät neu starten. Wenn eine Heimnetz-IP angezeigt wird, das Smartphone zuerst mit dem Heim-WLAN verbinden und dann auf den Link tippen. Android kann das Einrichtungs-WLAN ohne Internet kurz verlassen: mobile Daten testweise deaktivieren und erneut mit ReefSweep verbinden.</p>
</section>
<section class="card full"><h2>Firmwareupdate (Prototyp)</h2>
<p class="hint">Firmwareupdate nur nach Freigabe über USB-Seriell: <code>off</code>, danach <code>ota</code>. Die Freigabe gilt 5 Minuten für einen Upload. Heim-WLAN muss verbunden und der 10-Minuten-Setup-AP bereits ausgeschaltet sein. Nur vom Gerät verifizierte signierte Firmware-Images sind über OTA zulässig.</p>
<div class="fields"><div><label for="firmwareFile">Firmwaredatei: reefsweep-d1-mini-v*-signed.bin</label><input id="firmwareFile" type="file" accept=".bin"></div>
<div style="display:flex;align-items:end"><button id="firmwareUploadBtn" class="primary" style="width:100%" onclick="uploadFirmware()" disabled>Firmware hochladen und neu starten</button></div></div>
<p class="hint" id="otaAvailability">OTA wird geprüft...</p>
<p class="hint">Eine unterbrochene Übertragung soll die aktive Firmware nicht ersetzen; dennoch bei diesem ESP8266-Prototyp USB als Wiederherstellungsweg aufbewahren. Die Firmware wird nicht automatisch aus GitHub geladen.</p>
</section>
</main><footer>ReefSweep Prototyp · lokale Steuerung · Sollposition, keine Positionsmessung · <a href="/debug" style="color:#85efdc">Service &amp; Debug</a> · API /api/v1/*</footer>
<script>
'use strict';
const $=id=>document.getElementById(id);
let notificationTimer=null;
const notify=(message,error=false)=>{
 const el=$('message');
 if(notificationTimer!==null){clearTimeout(notificationTimer);notificationTimer=null;}
 el.textContent=message;el.hidden=false;
 el.style.background=error?'#59313e':'#183b43';
 if(!error)notificationTimer=setTimeout(()=>{el.hidden=true;el.textContent='';notificationTimer=null;},10000);
};
let first=true, busy=false, uploadingFirmware=false,commandBusy=false,lastStatus=null,lastZones=null;
let liveBusy=false, liveFailures=0, nextLiveAttempt=0;
const debugPage=location.pathname.replace(/\/$/,'')==='/debug';
$('pageCustomer').hidden=debugPage;
$('pageDebug').hidden=!debugPage;
$('navCustomer').classList.toggle('current',!debugPage);
$('navDebug').classList.toggle('current',debugPage);
$('navCustomer').setAttribute('aria-current',debugPage?'false':'page');
$('navDebug').setAttribute('aria-current',debugPage?'page':'false');
function setPressed(element,active){element.classList.toggle('pressed',!!active);element.setAttribute('aria-pressed',active?'true':'false');}
function updateButtons(s){
 const auto=s.mode==='AUTO',feed=s.mode==='FEED_PAUSE',cal=s.mode==='CALIBRATION';
 const play=$('toggleAutoBtn');setPressed(play,auto);
 play.textContent=auto?'⏸ Pendeln pausieren':feed?'▶ Pendeln fortsetzen':'▶ Pendeln starten';
 play.disabled=cal||commandBusy;
 const f=$('feedBtn');setPressed(f,feed);f.textContent=feed?'↩ Fütterung beenden · '+Math.ceil((s.feed_remaining_ms||0)/1000)+' s':'🐟 Fütterungspause · 5 Min.';
 f.disabled=(!auto&&!feed)||commandBusy;
 const man=$('manualGoBtn');setPressed(man,s.mode==='MANUAL');man.disabled=cal||commandBusy;
 setPressed($('offCustomer'),!s.armed);$('offCustomer').disabled=commandBusy;
 setPressed($('bootOnBtn'),!!s.autostart);setPressed($('bootOffBtn'),!s.autostart);
 $('mode').textContent=!s.armed?'Motor aus':({AUTO:'Pendelbetrieb',STOPPED:'Pausiert',MANUAL:'Manuell',FEED_PAUSE:'Fütterungspause',CALIBRATION:'Kalibrierung'})[s.mode]||s.mode;
 $('debugMode').textContent=s.mode;

}
function updateDebug(s){
 const stats=[['Firmware',s.firmware],['Hostname',s.hostname+'.local'],['Betrieb',s.mode+' / '+s.motion_state],['Winkel (Soll)',Number(s.position_deg).toFixed(2)+'°'],['Manuelles Ziel',Number(s.manual_target_deg).toFixed(2)+'°'],['Winkelgeschwindigkeit',Number(s.velocity_deg_s).toFixed(2)+'°/s'],['Servo-PWM',s.armed?s.pulse_us+' µs':'aus'],['Freier Heap',s.free_heap+' B'],['Uptime',Math.floor(s.uptime_ms/1000)+' s'],['WLAN-Modus',s.network_mode],['Heimnetz-IP',s.sta_ip||'nicht verbunden'],['Signal',s.sta_connected?s.wifi_rssi_dbm+' dBm':'–'],['AP-Clients',String(s.ap_clients)],['Verbindung',s.connection_state],['WLAN-Statuscode',String(s.wifi_status_code)],['Aktive Zone',s.zone_count?(s.zone_index+1)+' / '+s.zone_count:'keine'],['Settings',s.save_failed?'Fehler':s.save_pending?'Speichern ausstehend':'gesichert']];
 const holder=$('debugGrid');holder.replaceChildren();for(const [key,value] of stats){const cell=document.createElement('div');cell.className='stat';const k=document.createElement('div'),v=document.createElement('div');k.className='key';v.className='val';k.textContent=key;v.textContent=String(value);cell.append(k,v);holder.append(cell);}
}

// The ESP8266 handles HTTP cooperatively. Serialize browser requests,
// including POSTs, so the live position poll cannot race a motor command.
let httpTail=Promise.resolve();
let sgTimer,sgLoaded=false;
function sgOptions(){
 if(Number($('sgInterval').value)>0 && !confirm('Anschlagfahrt über den Profilbereich hinaus zulassen?'))return;
 sgLoaded=false;
 sgRequest({cmd:'interval',minutes:$('sgInterval').value,speed:$('sgSpeed').value,side:$('sgSide').value});
}
async function sgRequest(values){
 clearTimeout(sgTimer);
 try{
  const d=await call('service',values);
  if(d.motor_kind!==2)return;
  $('sgCard').hidden=false;$('servoCal').hidden=true;$('bootOptions').hidden=true;
  $('sgState').textContent=d.driver_state+' · '+(d.referenced?'Referenziert':'Position unbekannt')+
    ' · Weg '+(d.span||'–')+' · gespeichert '+(d.saved_span||'–')+' Pulse · SG '+d.sg_result+
    ' · Abweichung '+d.residual+' · frühe Interrupts '+d.early;
  $('sgHome').disabled=d.referenced||d.referencing;
  $('sgSet').disabled=d.referencing;
  if(!sgLoaded){
    $('sgInterval').value=d.reference_minutes;$('sgSpeed').value=d.ref_speed;
    $('sgSide').value=String(d.ref_side);sgLoaded=true;
  }
  $('sgTiming').textContent=!d.reference_minutes?'Aus':(d.ref_side===1?'Rechts':'Links')+' · '+d.reference_minutes+' min · max. '+d.ref_speed+' °/s · '+(d.referencing?'Referenzfahrt':!d.referenced?'wartet auf Kalibrierung':d.due_s+' s bis fällig');
  $('sgDiag').textContent='Mechanik '+d.travel_deg+'° · Betrieb ±'+d.limit_deg+'° · Schritte (geschätzt/Ziel) '+d.steps+'/'+d.target_steps+' · letzter Fehler '+d.last_stop+' · DRV '+d.drv+' · GSTAT '+d.gstat+' · UART fehlerhaft/Timeout '+d.uart_bad+'/'+d.uart_timeouts;

  if(debugPage)sgTimer=setTimeout(()=>{if(!document.hidden)sgRequest();},d.referencing?1500:5000);
 }catch(e){notify(e.message);if(debugPage)sgTimer=setTimeout(()=>sgRequest(),3000);}
}
function sgHome(){
 if(confirm('Motor AUS, gesamter Weg frei und beide Anschläge montiert? Der Motor startet sofort.'))sgRequest({cmd:'home',free_start:1});
}
async function call(path,values){
 let release;
 const slot=new Promise(resolve=>{release=resolve;});
 const previous=httpTail;httpTail=slot;
 await previous;
 try{
  const options={credentials:'same-origin',cache:'no-store'};
  if(values!==undefined){options.method='POST';options.headers={'Content-Type':'application/x-www-form-urlencoded'};options.body=new URLSearchParams(values).toString();}
  const response=await fetch('/api/v1/'+path,options);
  const j=await response.json().catch(()=>({ok:false,error:'Ungültige Antwort'}));
  if(!response.ok||j.ok===false)throw Error(j.error||('HTTP '+response.status));
  return j;
 }finally{release();}
}
async function act(cmd,extra={}){
 try{await call('action',{cmd,...extra});notify('Aktion ausgeführt: '+cmd);await refresh();}
 catch(e){notify('Fehler: '+e.message,true);}
}
async function toggleAuto(){
 if(commandBusy||!lastStatus)return;
 commandBusy=true;updateButtons(lastStatus);
 try{const cmd=lastStatus.mode==='AUTO'?'stop':'start';await call('action',{cmd});notify(cmd==='start'?'Pendelbetrieb läuft.':'Pendelbetrieb pausiert; Servo hält die Position.');}
 catch(e){notify('Start/Pause: '+e.message,true);}finally{commandBusy=false;await refresh();}
}
async function toggleFeed(){
 if(commandBusy||!lastStatus)return;
 const cmd=lastStatus.mode==='FEED_PAUSE'?'start':'feed';
 if(cmd==='feed'&&lastStatus.mode!=='AUTO')return;
 commandBusy=true;try{await call('action',cmd==='feed'?{cmd,seconds:300}:{cmd});notify(cmd==='feed'?'Fütterungspause läuft.':'Fütterungspause beendet.');}
 catch(e){notify('Fütterungspause: '+e.message,true);}finally{commandBusy=false;await refresh();}
}
async function motorOff(){
 if(!lastStatus?.armed)return;
 if(!confirm('Motor AUS trennt das PWM-Signal und hält die Position nicht mehr. Wirklich ausschalten?'))return;
 await act('off');
}
function manualSet(v){$('manual').value=v;$('manualVal').textContent=v+'°';}
async function manualGo(){await act('manual',{angle:$('manual').value});}
let zonesLoaded=false;
let zoneFetchBusy=false, zoneNextRetryAt=0;
// A failed GET must never leave writable, fake-default zone controls active.
$('zoneApplyBtn').disabled=true;
$('zoneSaveBtn').disabled=true;
const ZONE_COLORS=['#25c2ae','#59aafa','#efb55e','#b590f0','#f284a9','#bed667'];
let previousZoneCount=0;
function finiteField(id){const e=$(id);if(!e||String(e.value).trim()==='')return NaN;const n=Number(e.value);return Number.isFinite(n)?n:NaN;}
function zoneDraft(){
 const n=Number($('zoneCount').value);
 const left=finiteField('zoneLeft'),right=finiteField('zoneRight');
 const data={count:n,left,right,bounds:[],speeds:[],pauses:[],error:'',invalid:[]};
 const fail=(msg,id)=>{data.error=msg;if(id)data.invalid.push(id);return data;};
 if(!Number.isInteger(n)||n<1||n>6)return fail('Es sind 1 bis 6 Zonen möglich.','zoneCount');
 const safetyMin=Number(lastZones?.safety_min_deg ?? -90);
 const safetyMax=Number(lastZones?.safety_max_deg ?? 90);
 if(!Number.isFinite(left)||!Number.isFinite(right)||left<safetyMin||right>safetyMax||right-left<1)
  return fail('Schwenkgrenzen: links und rechts müssen innerhalb '+safetyMin.toFixed(1)+'°…'+safetyMax.toFixed(1)+'° liegen; mindestens 1° Gesamtbreite.','zoneLeft');
 if(right-left<n-0.0001)return fail('Der Schwenkbereich ist zu klein: Jede Zone braucht mindestens 1° Breite.','zoneCount');
 let from=left;
 for(let i=1;i<=n;i++){
  const speed=finiteField('zoneSpeed'+i);
  if(!Number.isFinite(speed)||speed<0.2||speed>90)return fail('Zone '+i+': Geschwindigkeit muss zwischen 0,2 und 90 °/s liegen.','zoneSpeed'+i);
  data.speeds.push(speed);
  const to=i===n?right:finiteField('zoneBoundary'+i);
  if(!Number.isFinite(to))return fail('Zone '+i+': Grenzwinkel fehlt oder ist ungültig.','zoneBoundary'+i);
  if(to-from<1-0.00001)return fail('Zone '+i+' beginnt bei '+from.toFixed(1)+'° und endet bei '+to.toFixed(1)+'°. Grenzen ueberlappen oder der Bereich ist kleiner als 1°.','zoneBoundary'+Math.min(i,n-1));
  if(to>right+0.00001)return fail('Zone '+i+': Grenze liegt ausserhalb der rechten Schwenkgrenze.','zoneBoundary'+Math.min(i,n-1));
  if(i<n){
   const pause=finiteField('zonePause'+i);
   if(!Number.isInteger(pause)||pause<0||pause>120000)return fail('Grenze '+i+': Pause muss eine ganze Millisekundenzahl zwischen 0 und 120000 sein.','zonePause'+i);
   data.bounds.push(to);data.pauses.push(pause);
  }
  from=to;
 }
 // Proactive safety check: runtime also checks atomically at commit time.
 const pos=Number(lastStatus?.position_deg);
 if(lastStatus && Number.isFinite(pos) && (pos<left-0.001||pos>right+0.001))
  return fail('Die aktuelle Sollposition '+pos.toFixed(1)+'° liegt außerhalb des neuen Bereichs. Warte beim Pendeln, bis sie darin liegt.','zoneLeft');
 return data;
}
/* Mechanical overview follows the configured stepper safety range. */
function zonePoint(deg,r=120){const theta=(270+deg)*Math.PI/180;return [180+r*Math.cos(theta),180+r*Math.sin(theta)];}
function zoneArcPath(from,to){
 const span=to-from,a=zonePoint(from),b=zonePoint(to);
 if(span>=359.999){const m=zonePoint(from+180);return 'M'+a[0].toFixed(2)+' '+a[1].toFixed(2)+' A120 120 0 1 1 '+m[0].toFixed(2)+' '+m[1].toFixed(2)+' A120 120 0 1 1 '+a[0].toFixed(2)+' '+a[1].toFixed(2);}
 return 'M'+a[0].toFixed(2)+' '+a[1].toFixed(2)+' A120 120 0 '+(span>180?1:0)+' 1 '+b[0].toFixed(2)+' '+b[1].toFixed(2);
}
function drawZoneArc(d){
 const chart=$('zoneArcSvg'),legend=$('zoneLegend');
 const safetyMin=Number(lastZones?.safety_min_deg ?? -90),safetyMax=Number(lastZones?.safety_max_deg ?? 90),span=safetyMax-safetyMin;
 let svg='<path d="'+zoneArcPath(safetyMin,safetyMax)+'" stroke="#526372" stroke-width="19" fill="none" stroke-linecap="butt"/>';
 const valid=!d.error&&Number.isFinite(d.left)&&Number.isFinite(d.right)&&d.right>d.left;
 const count=valid?d.count:0;
 if(valid){
  const edges=[d.left,...d.bounds,d.right];
  for(let i=0;i<count;i++){
   const active=lastStatus?.zone_count===count&&lastStatus?.zone_index===i;
   svg+='<path d="'+zoneArcPath(edges[i],edges[i+1])+'" stroke="'+ZONE_COLORS[i]+'" stroke-width="'+(active?24:17)+'" fill="none"/>';
   if(i>0){const q=zonePoint(edges[i]);svg+='<circle cx="'+q[0].toFixed(1)+'" cy="'+q[1].toFixed(1)+'" r="4" fill="#f3fbfc"/>';}
  }
  for(const edge of [d.left,d.right]){const q=zonePoint(edge);svg+='<circle cx="'+q[0].toFixed(1)+'" cy="'+q[1].toFixed(1)+'" r="4" fill="#ebf1f4"/>';}
 }
 const tickStep=span<=190?30:(span<=280?45:90),ticks=new Set([safetyMin,safetyMax,0]);
 for(let t=Math.ceil(safetyMin/tickStep)*tickStep;t<safetyMax;t+=tickStep)ticks.add(t);
 [...ticks].filter(t=>t>=safetyMin&&t<=safetyMax).sort((a,b)=>a-b).forEach(deg=>{
  const q=zonePoint(deg,120),q2=zonePoint(deg,132),label=zonePoint(deg,148);
  svg+='<line x1="'+q[0].toFixed(1)+'" y1="'+q[1].toFixed(1)+'" x2="'+q2[0].toFixed(1)+'" y2="'+q2[1].toFixed(1)+'" stroke="#bcd0d9" stroke-width="1.5"/>';
  svg+='<text x="'+label[0].toFixed(1)+'" y="'+(label[1]+4).toFixed(1)+'" text-anchor="middle" fill="#bcd0d9" font-size="11">'+Math.round(deg)+'°</text>';
 });
 const pos=Number(lastStatus?.position_deg);
 if(Number.isFinite(pos)&&pos>=safetyMin&&pos<=safetyMax){const q=zonePoint(pos);svg+='<circle id="livePositionMarker" cx="'+q[0].toFixed(1)+'" cy="'+q[1].toFixed(1)+'" r="8" stroke="#07313b" stroke-width="3" fill="#ffffff"/>';}
 svg+='<text id="livePositionLabel" x="180" y="176" text-anchor="middle" font-size="26" font-weight="700" fill="#ffffff">'+(Number.isFinite(pos)?pos.toFixed(1)+'°':'–')+'</text>';
 svg+='<text x="180" y="196" text-anchor="middle" font-size="11" fill="#a9cbd1">Sollposition</text>';
 svg+='<text x="180" y="345" font-size="12" text-anchor="middle" fill="#d8eeee">'+(valid?d.left.toFixed(1)+'° bis '+d.right.toFixed(1)+'°':'Konfiguration prüfen')+'</text>';
 chart.innerHTML=svg;legend.replaceChildren();
 if(valid){const edges=[d.left,...d.bounds,d.right];for(let i=0;i<count;i++){const el=document.createElement('span');el.textContent='Zone '+(i+1)+': '+edges[i].toFixed(1)+'° bis '+edges[i+1].toFixed(1)+'° · '+d.speeds[i].toFixed(1)+'°/s';el.style.borderLeft='4px solid '+ZONE_COLORS[i];legend.appendChild(el);}}
 else legend.textContent='Grauer Bogen = mechanischer Bereich '+safetyMin.toFixed(1)+'° bis '+safetyMax.toFixed(1)+'°; bitte Zoneneingaben prüfen.';
 chart.setAttribute('aria-label','Mechanischer Bereich '+safetyMin.toFixed(1)+' bis '+safetyMax.toFixed(1)+' Grad; '+(valid?count+' konfigurierte Zonen':'ungültige Eingaben')+(Number.isFinite(pos)?'; Sollposition '+pos.toFixed(1)+' Grad':''));
}
let zoneValidMessageTimer=null;
let zoneValidationDismissed=false;
function zoneInputs(userEdited=false){
 if(userEdited){
  zoneValidationDismissed=false;
  if(zoneValidMessageTimer!==null){clearTimeout(zoneValidMessageTimer);zoneValidMessageTimer=null;}
 }
 const count=Number($('zoneCount').value)||0;
 for(let i=1;i<=6;i++){
  $('zoneRow'+i).hidden=i>count;
  $('zoneSpeed'+i).disabled=i>count;
  if(i<6){$('zoneBoundaryRow'+i).hidden=i>=count;$('zonePauseRow'+i).hidden=i>=count;
   $('zoneBoundary'+i).disabled=i>=count;$('zonePause'+i).disabled=i>=count;}
 }
 for(const input of document.querySelectorAll('#zoneFields input, #zoneCount, #zoneLeft, #zoneRight'))input.classList.toggle('invalid',false);
 const d=zoneDraft();
 const message=$('zoneValidation');message.classList.toggle('bad',!!d.error);
 message.hidden=!!(!d.error && zoneValidationDismissed);
 if(d.error){message.textContent='Nicht uebernehmbar: '+d.error;for(const id of d.invalid){const e=$(id);if(e)e.classList.toggle('invalid',true);}}
 else message.textContent='Gueltig: '+count+' Zone(n) ohne Ueberlappung, lueckenlos innerhalb der Schwenkgrenzen.';
 $('zoneApplyBtn').disabled=!!d.error||commandBusy||profileGeometryLocked();
 $('zoneSaveBtn').disabled=!!d.error||commandBusy||profileGeometryLocked();
 let from=d.left;
 if(!d.error)for(let i=1;i<=count;i++){
  const to=i===count?d.right:d.bounds[i-1];$('zoneSpan'+i).textContent='('+from.toFixed(1)+'° bis '+to.toFixed(1)+'°)';from=to;
 }
 drawZoneArc(d);
 return d;
}
function zoneCountChanged(){
 const n=Number($('zoneCount').value)||1;
 if(n>0 && n!==previousZoneCount){
  const left=finiteField('zoneLeft'),right=finiteField('zoneRight');
  if(Number.isFinite(left)&&Number.isFinite(right)&&right-left>=n){
   for(let i=1;i<n;i++)$('zoneBoundary'+i).value=(left+(right-left)*i/n).toFixed(2);
  }
  for(let i=1;i<n;i++){if(!Number.isFinite(finiteField('zonePause'+i)))$('zonePause'+i).value='0';}
  for(let i=1;i<=n;i++){
   const el=$('zoneSpeed'+i);
   if(!Number.isFinite(Number(el.value))||Number(el.value)<0.2)el.value=$('zoneSpeed1').value||12;
  }
 }
 previousZoneCount=n;zoneInputs(true);
}
async function getZones(){
 if(zoneFetchBusy)return false;
 zoneFetchBusy=true;
 try{
  const p=await call('zones');lastZones=p;
  $('manual').min=String(p.safety_min_deg);$('manual').max=String(p.safety_max_deg);
  $('zoneLeft').min=String(p.safety_min_deg);
  $('zoneLeft').max=String(p.safety_max_deg-1);
  $('zoneRight').min=String(p.safety_min_deg+1);
  $('zoneRight').max=String(p.safety_max_deg);
  const z=p.zones;
  const count=z.count||1;
  $('zoneCount').value=String(count);
  for(let i=1;i<=6;i++){
   $('zoneSpeed'+i).value=(i<=count&&Number.isFinite(Number(z.speeds[i-1])))?z.speeds[i-1]:(z.speeds?.[0]||lastStatus?.config?.speed_deg_s||12);
  }
  // /zones supplies geometry and zone definitions from the same firmware snapshot.
  const geometry=p.config||lastStatus?.config||{};
  const left=Number(geometry.left_deg??-90),right=Number(geometry.right_deg??90);
  if(p.config&&lastStatus){lastStatus.config={...lastStatus.config,...p.config};syncTuningFields(lastStatus.config);}
  $('zoneLeft').value=left;$('zoneRight').value=right;
  for(let i=1;i<=5;i++){
   $('zoneBoundary'+i).value=(i<count&&Number.isFinite(Number(z.boundaries[i-1])))?z.boundaries[i-1]:(left+(right-left)*i/6).toFixed(2);
   $('zonePause'+i).value=(i<count&&Number.isInteger(Number(z.pauses[i-1])))?z.pauses[i-1]:0;
  }
  previousZoneCount=count;zoneInputs();zonesLoaded=true;zoneNextRetryAt=0;return true;
 }catch(e){
  zonesLoaded=false;zoneNextRetryAt=Date.now()+4000;
  $('zoneApplyBtn').disabled=true;$('zoneSaveBtn').disabled=true;
  $('zoneValidation').textContent='Zonendaten nicht verfügbar. Automatischer Neuversuch läuft.';
  notify('Zonen konnten nicht geladen werden: '+e.message,true);return false;
 }finally{zoneFetchBusy=false;}
}
async function applyZones(saveAfter=false){
 if(commandBusy)return;
 if(profileGeometryLocked()){notify('Zeitplan, Profilwechsel oder eingeschränkte Zonenauswahl aktiv. Bitte das gewünschte Profil oben direkt bearbeiten.',true);return;}
 const d=zoneInputs();
 if(d.error){notify('Zonen: '+d.error,true);return;}
 const c=lastStatus?.config||{};
 const values={count:d.count,left:$('zoneLeft').value,right:$('zoneRight').value,
  accel:Number.isFinite(finiteField('accel'))?finiteField('accel'):c.accel_deg_s2,dwell:Number.isFinite(finiteField('dwell'))?finiteField('dwell'):c.dwell_ms};
 for(let i=1;i<=d.count;i++)values['speed'+i]=$('zoneSpeed'+i).value;
 for(let i=1;i<d.count;i++){
  values['boundary'+i]=$('zoneBoundary'+i).value;
  values['pause'+i]=$('zonePause'+i).value;
 }
 commandBusy=true;
 let applied=false;
 try{
  /* One atomic API request applies BOTH geometry and zone definitions. */
  await call('zones',values);applied=true;
  if(saveAfter)await call('save',{});
  notify('Zonen im laufenden Betrieb übernommen'+(saveAfter?' und Flash-Speichern vorgemerkt.':'. Bei Bedarf jetzt speichern.'));
  await refresh();await getZones();
  if(saveAfter){
   if(zoneValidMessageTimer!==null)clearTimeout(zoneValidMessageTimer);
   zoneValidMessageTimer=setTimeout(()=>{
    zoneValidationDismissed=true;
    const e=$('zoneValidation');
    if(!e.classList.contains('bad'))e.hidden=true;
    zoneValidMessageTimer=null;
   },10000);
  }
 }catch(e){notify(applied?'Zonen live aktiv, aber Speichern fehlgeschlagen: '+e.message:
   'Ungültige Zonen: '+e.message+'; die aktive Drehung laeuft unveraendert weiter.',true);
 }finally{commandBusy=false;zoneInputs();}
}
async function calib(cmd,delta){
 if(cmd==='begin'&&!confirm('Kalibrierung unterbricht eine laufende Bewegung aus Sicherheitsgruenden automatisch und laesst das PWM aktiv. Hindernisfreien Weg sicherstellen. Kalibrierung starten?'))return;
 if(cmd==='finish'&&!confirm('Endlagen mit Abstand zum mechanischen Anschlag gewählt? Gültige vorhandene Zonen bleiben erhalten. Kalibrierung übernehmen?'))return;
 try{
  const values={cmd};if(cmd==='jog')values.delta=delta;
  await call('calibration',values);
  if(cmd==='finish'){
   try{await call('save',{});notify('Kalibrierung übernommen; Flash-Speicherung vorgemerkt. Zonen bei Bedarf neu einstellen.');}
   catch(saveError){notify('Kalibrierung übernommen, aber Flash-Speichern fehlgeschlagen: '+saveError.message,true);}
  }else notify('Kalibrierung: '+cmd+' ausgefuehrt.');
  if(cmd==='finish'||cmd==='abort'||cmd==='center')await getZones();
  await refresh();
 }catch(e){notify('Kalibrierung: '+e.message,true);}
}
function syncTuningFields(c){
 $('accel').value=c.accel_deg_s2;
 $('dwell').value=c.dwell_ms;
 if(!zonesLoaded){$('zoneLeft').value=c.left_deg;$('zoneRight').value=c.right_deg;}
}
async function applyConfig(saveAfter=false){
 if(commandBusy||!lastStatus)return;
 if(profileLegacyLocked()){notify('Bei aktivem Zeitplan oder vorgemerktem Wechsel die Parameter im jeweiligen Profil bearbeiten.',true);return;}
 const c=lastStatus.config;
 commandBusy=true;
 try{
  await call('config',{accel:$('accel').value,dwell:$('dwell').value});
  if(saveAfter)await call('save',{});
  notify('Beschleunigung/Endlagenpause live übernommen'+(saveAfter?' und Speichern vorgemerkt.':'.'));
 }catch(e){notify('Technische Bewegungsparameter abgelehnt: '+e.message,true);}
 finally{commandBusy=false;await refresh();}
}
async function setBootAuto(enable){try{await call('boot',{auto:enable?1:0});notify('Neustart-Automatik '+(enable?'aktiviert':'deaktiviert')+'; Speichern ausstehend.');await refresh();}catch(e){notify('Neustart-Einstellung fehlgeschlagen: '+e.message,true);}}
let wifiScanBusy=false;
function wifiSelected(){
 const s=$('wifiSelect').value;
 if(s) $('wifiSsid').value=s;
}
async function scanWifi(force=false){
 if(wifiScanBusy)return;
 wifiScanBusy=true;
 $('wifiScanStatus').textContent='Suche 2,4-GHz-Netze…';
 let fetchErrors=0;
 try{
   for(let retry=0;retry<16;retry++){
     try{
       const path='wifi/scan'+(force&&retry===0?'?refresh=1':'');
       const response=await fetch('/api/v1/'+path,{cache:'no-store'});
       const result=await response.json();
       if(!response.ok||result.ok===false)throw Error(result.error||'Scanfehler');
       if(result.paused){
         $('wifiScanStatus').textContent='WLAN-Verbindung läuft; Suche pausiert. Bitte kurz warten…';
       }else if(!result.scanning){
         const list=$('wifiSelect');list.replaceChildren();
         const empty=document.createElement('option');empty.value='';empty.textContent='Bitte WLAN wählen';list.appendChild(empty);
         (result.networks||[]).sort((a,b)=>b.rssi-a.rssi).forEach(net=>{
           const o=document.createElement('option');o.value=net.ssid;
           o.textContent=net.ssid+' ('+(net.aps||1)+' AP'+((net.aps||1)>1?'s':'')+', bestes '+net.rssi+' dBm'+(net.open?', offen':', geschützt')+')';list.appendChild(o);
         });
         $('wifiScanStatus').textContent=(result.networks||[]).length+' verschiedene WLAN-Netze gefunden (gleiche SSIDs zusammengefasst)';
         return;
       }
       fetchErrors=0;
     }catch(e){
       if(++fetchErrors>=3){
         $('wifiScanStatus').textContent='ReefSweep momentan nicht erreichbar. Android-WLAN prüfen; weiterhin mit ReefSweep-xxxxxx verbinden und erneut suchen.';
         return;
       }
       $('wifiScanStatus').textContent='Verbindung kurz unterbrochen; WLAN-Suche wird wiederholt…';
     }
     await new Promise(resolve=>setTimeout(resolve,1400));
   }
   $('wifiScanStatus').textContent='Keine Ergebnisse. Suche erneut starten oder SSID von Hand eintragen.';
 }finally{wifiScanBusy=false;}
}
async function saveWifi(){const ssid=$('wifiSsid').value.trim(),pass=$('wifiPass').value;if(!ssid){notify('Bitte WLAN-Name eingeben',true);return;}if(!confirm('Mit diesem WLAN verbinden und IP hier anzeigen?'))return;
 try{await call('wifi',{ssid,password:pass});notify('WLAN-Zugangsdaten angenommen. Sie werden erst nach erfolgreicher Verbindung gespeichert. Android kann den ReefSweep-AP kurz trennen.');$('wifiConnection').textContent='Verbindung wird nach kurzer Verzögerung gestartet…';await refresh();}
 catch(e){notify('WLAN-Einrichtung fehlgeschlagen: '+e.message,true);}}
async function resetWifi(){if(!confirm('Gespeicherte WLAN-Zugangsdaten löschen und in den Setup-Modus wechseln?'))return;
 try{await call('wifi/reset',{});notify('WLAN zurückgesetzt. Das Gerät startet den eigenen Access Point.');}catch(e){notify('Zurücksetzen fehlgeschlagen: '+e.message,true);}}
async function uploadFirmware(){
 const f=$('firmwareFile').files[0];
 if(!f || !/^reefsweep-d1-mini-[^/\\]+\.bin$/.test(f.name)){notify('Passende reefsweep-d1-mini-*.bin-Datei auswählen',true);return;}
 if(!confirm('Servo AUS? Heimnetz verbunden? Firmwareupdate starten und Gerät neu starten?'))return;
 uploadingFirmware=true;
 try{
   const form=new FormData();form.append('firmware',f,f.name);
   notify('Firmware wird übertragen. Browser geöffnet lassen, Versorgung nicht trennen.');
   const response=await fetch('/api/v1/firmware',{method:'POST',credentials:'same-origin',body:form});
   const result=await response.json().catch(()=>({ok:false,error:'Keine gültige Serverantwort'}));
   if(!response.ok||!result.ok)throw Error(result.error||('HTTP '+response.status));
   notify('Update empfangen. ReefSweep startet neu. Danach Verbindung und Firmwareversion prüfen.');
 }catch(e){uploadingFirmware=false;notify('Firmwareupdate fehlgeschlagen: '+e.message,true);}
}
// Browser uses the same 4 Hz lightweight position route as Flutter. Never
// request configuration/diagnostics continuously. The marker is updated in
// place; the entire zone SVG and legend are not re-rendered on each tick.
function updateLiveMarker(position){
 if(!Number.isFinite(position)||!lastStatus)return;
 lastStatus.position_deg=position;
 const marker=$('livePositionMarker'),label=$('livePositionLabel');
 if(marker&&label&&position>=-90&&position<=90){
  const pt=zonePoint(position);
  marker.setAttribute('cx',pt[0].toFixed(2));
  marker.setAttribute('cy',pt[1].toFixed(2));
  label.textContent=position.toFixed(1)+'°';
 }
}
async function liveRefresh(){
 if(debugPage||document.hidden||busy||liveBusy||commandBusy||profileReloadBusy||uploadingFirmware||!lastStatus||Date.now()<nextLiveAttempt)return;
 liveBusy=true;
 try{
  const data=await call('live');
  const position=data.position_deg;
  if(typeof position!=='number'||!Number.isFinite(position))throw Error('Ungueltige Sollposition');
  updateLiveMarker(position);
  if(Number.isInteger(data.profile_revision)){
   if(lastProfileRevision===null)lastProfileRevision=data.profile_revision;
   else if(data.profile_revision!==lastProfileRevision)void reloadProfileRevision(data.profile_revision);
  }
  if(liveFailures>=3)$('netstatus').textContent=lastStatus.sta_connected?'Heim-WLAN verbunden':'Direktverbindung aktiv';
  liveFailures=0;nextLiveAttempt=0;
  if(!zonesLoaded&&!zoneFetchBusy&&!profileReloadBusy&&Date.now()>=zoneNextRetryAt)void getZones();
 }catch(_){
  nextLiveAttempt=Date.now()+1200;
  if(++liveFailures===3)$('netstatus').textContent='Live-Position veraltet – Verbindung prüfen';
 }finally{liveBusy=false;}
}
async function refresh(skipZoneFetch=false){if(busy||uploadingFirmware)return false;busy=true;try{
 const s=await call('status');lastStatus=s;updateButtons(s);$('fwVersion').textContent=s.firmware||'unbekannt';if(debugPage)updateDebug(s);const p=Number(s.position_deg)||0;
 if(zonesLoaded)drawZoneArc(zoneDraft());
 else {
  // Show the live commanded position even if the zone endpoint is unavailable.
  // Do NOT invent zone boundaries: the arc stays grey until a valid GET.
  drawZoneArc({error:'Zonen nicht geladen',left:NaN,right:NaN,count:0,bounds:[],speeds:[]});
  if(!skipZoneFetch&&!zoneFetchBusy && Date.now()>=zoneNextRetryAt)void getZones();
 }
 $('mode').textContent=s.mode;$('armed').textContent=s.armed?'Motor aktiv':'Motor AUS';
 $('zoneState').textContent=s.zone_count>0?'Zone '+(s.zone_index+1)+' von '+s.zone_count:'Keine Zone';
 if(zonesLoaded)zoneInputs();
 $('calInfo').textContent=s.mode==='CALIBRATION' ? ('Kalibriermodus: '+p.toFixed(1)+' Grad'+(s.calibration_settled?' (stillstehend)':' (faehrt)')) : 'Kalibrierung nicht aktiv';
 $('details').textContent=`Bewegung: ${s.motion_state} · Ziel: ${Number(s.manual_target_deg).toFixed(1)}° · PWM: ${s.pulse_us} µs · Freier RAM: ${s.free_heap} B`+(s.feed_remaining_ms>0?' · Fütterungspause: '+Math.ceil(s.feed_remaining_ms/1000)+' s':'');
 $('ssid').textContent='WLAN: '+(s.wifi_ssid||'Einrichtung');$('ip').textContent='IP: '+(s.sta_ip||s.ip);
 $('netstatus').textContent=s.sta_connected?'Heim-WLAN verbunden':s.ap_active?'Direktverbindung aktiv':'Offline';
 $('localTime').textContent=s.time_valid ? ('NTP/Fritzbox-Zeit: '+s.local_time) : 'Fritzbox/NTP: Zeit noch nicht synchronisiert';
 $('saveStatus').textContent=s.save_failed?'Flash-Schreiben FEHLGESCHLAGEN – erneut speichern':
   (s.save_pending?'Flash-Schreibvorgang vorgemerkt (wartet auf geeigneten Moment)':'Flash-Speicher: kein Schreibvorgang offen');
 $('autoBootState').textContent=s.autostart ?
   ('Nach Neustart: automatisches Pendeln ab Sollposition '+Number(s.last_saved_position_deg).toFixed(1)+'°'):
   'Nach Neustart: Servo bleibt aus (bis Automatik gestartet wird)';
 const otaReady=!!s.ota_ready;
 $('firmwareUploadBtn').disabled=!otaReady;
 $('otaAvailability').textContent=otaReady ?
   ('Update freigegeben: '+Math.ceil((s.ota_window_remaining_ms||0)/1000)+' s verbleibend. Servo muss AUS bleiben.') :
   ('Update gesperrt. USB: erst Motor AUS, dann Befehl ota eingeben. '+
    (s.ap_active?'Setup-AP noch '+Math.ceil((s.ap_remaining_ms||0)/60000)+' Min. aktiv. ':'')+
    (s.sta_connected?'Heim-WLAN verbunden.':'Heim-WLAN nicht verbunden.'));
 const apSeconds=Math.ceil((s.ap_remaining_ms||0)/1000);
 const setupWaiting=!!(s.wifi_join_pending||s.wifi_provisioning||!s.sta_connected||s.wifi_join_error);
 $('apWindow').textContent=s.ap_active ?
   ('ReefSweep-Einrichtungs-WLAN aktiv: '+(setupWaiting ?
     'bleibt bis zur erfolgreichen Heimnetz-Einrichtung erreichbar' :
     Math.floor(apSeconds/60)+':'+String(apSeconds%60).padStart(2,'0')+' min verbleiben')+
     ' · http://192.168.4.1') :
   'ReefSweep-Einrichtungs-WLAN aus. Zum erneuten Einrichten Gerät neu starten.';
 const info=$('wifiConnection'),address=$('wifiAddress');
 if(s.sta_connected && s.sta_ip){
   info.textContent='Heimnetz verbunden – IP: '+s.sta_ip;
   address.replaceChildren();
   const link=document.createElement('a');link.href='http://'+s.sta_ip+'/';link.textContent='ReefSweep über Heimnetz öffnen: http://'+s.sta_ip+'/';link.style.color='#85efdc';
   const m=document.createElement('a');m.href='http://'+s.hostname+'.local/';m.textContent='Alternativ per mDNS: '+m.href;m.style.color='#85efdc';m.style.display='block';
   const hint=document.createElement('div');hint.textContent='Falls du noch mit ReefSweep-WLAN verbunden bist: zuerst ins Heim-WLAN wechseln.';
   address.append(link,m,hint);
 }else{
   const messages={queued:'WLAN-Zugangsdaten angenommen. Verbindungsstart folgt in Kürze.',
     connecting:'Verbindung zur Fritzbox wird hergestellt…',
     auth_failed:'Anmeldung fehlgeschlagen. WLAN-Passwort und WPA2-Einstellungen prüfen.',
     ssid_not_found:'WLAN nicht gefunden. 2,4 GHz und SSID prüfen.',
     timeout:'Keine Verbindung zum Heim-WLAN. Passwort, 2,4 GHz und Reichweite prüfen.',
     not_configured:'Kein Heim-WLAN eingerichtet – lokale Einrichtung über ReefSweep-AP möglich.',
     idle:'Heim-WLAN noch nicht verbunden.'};
   info.textContent=messages[s.connection_state]||'Noch keine Heim-WLAN-Verbindung.';
   address.replaceChildren();
 }
 if(first){first=false;syncTuningFields(s.config);getZones();if(debugPage){sgRequest();scanWifi();}void loadProfiles(true);}
 return true;
 }catch(e){
   $('netstatus').textContent='ReefSweep momentan nicht erreichbar';
   $('wifiConnection').textContent='Keine Verbindung zur Geräte-API. Prüfe, ob dein Smartphone noch mit ReefSweep-xxxxxx verbunden ist (Android: ohne Internet verbunden bleiben).';
 return false;
 }finally{busy=false;}}
// Profiles and schedules share the firmware's one-based IDs and minute-of-day
// contract. Only explicit loads and actual /live revision changes fetch them.
const PROFILE_COLORS=['#009eaa','#3975eb','#ed972b','#7d91a7'];
const PROFILE_ICONS=['≈','☀','☾','🌿','💧','≋','🐟','☆'];
const PROFILE_ICON_NAMES=['Wellen','Sonne','Mond','Blatt','Tropfen','Strömung','Fisch','Stern'];
function profileIcon(id){return PROFILE_ICONS[Number.isInteger(id)&&id>=0&&id<PROFILE_ICONS.length?id:0];}
function fillProfileIconSelect(id,value){const select=$(id);select.replaceChildren();for(let i=0;i<PROFILE_ICONS.length;i++){const option=flowElement('option',PROFILE_ICONS[i]+' '+PROFILE_ICON_NAMES[i]);option.value=String(i);select.append(option);}select.value=String(value??0);}
let profilesState=null,profilesBusy=false,profileEditId=0,profileMask=1;
let sharedEditRevision=0,profileEditPlanRevision=0,profileEditReview=false;
let scheduleRows=[],scheduleDirty=false,flowPane='profiles',flowRevision=null;
let profileSaveWatch=0,profileWriteUnconfirmed=false;
let lastProfileRevision=null,profileReloadBusy=false,profileReloadAfter=0;
function flowElement(tag,text,className){const n=document.createElement(tag);if(text!==undefined)n.textContent=text;if(className)n.className=className;return n;}
function flowButton(text,handler,className=''){const n=flowElement('button',text,className);n.type='button';n.onclick=handler;return n;}
function profileLegacyLocked(){return !!(profilesState?.schedule.enabled||profilesState?.pending_profile);}
function profileGeometryLocked(){const p=profileById(profilesState?.active_profile);return !!profilesState?.shared_zone_plan||profileLegacyLocked()||!!(p?.configured&&p.active_mask!==((1<<p.zones.count)-1));}
function editActiveProfile(){if(!profilesState)return;showFlowPane('profiles');openProfileEditor(profilesState.active_profile);}
function configuredProfiles(){return profilesState?.profiles.filter(p=>p.configured)||[];}
function profileById(id){return profilesState?.profiles.find(p=>p.id===Number(id));}
function profileName(id){return profileById(id)?.name||('Profil '+id);}
function profileColor(id){return PROFILE_COLORS[Math.max(0,Math.min(3,Number(id)-1))];}
function activeZoneNumbers(p){return Array.from({length:p?.zones?.count||0},(_,i)=>i+1).filter(n=>(p.active_mask&(1<<(n-1)))!==0);}
function minuteLabel(v){return String(Math.floor(v/60)).padStart(2,'0')+':'+String(v%60).padStart(2,'0');}
function timeMinute(value){if(!/^\d{2}:\d{2}$/.test(value))return NaN;const [h,m]=value.split(':').map(Number);return h<24&&m<60?h*60+m:NaN;}
function escapeSvg(text){return String(text).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));}
function profileSpeedLabel(p){const selected=activeZoneNumbers(p).map(n=>Number(p.zones.speeds[n-1]));if(!selected.length)return '–';const low=Math.min(...selected),high=Math.max(...selected);return (low===high?low.toFixed(1):low.toFixed(1)+'–'+high.toFixed(1))+' °/s';}
function renderProfileCards(){
 const list=$('profileCards');list.replaceChildren();
 if(!profilesState)return;
 for(const p of profilesState.profiles){
  const active=p.configured&&p.id===profilesState.active_profile;
  const card=flowElement('article',undefined,'profile-card'+(active?' active':'')+(!p.configured?' unconfigured':''));card.style.setProperty('--profile-color',profileColor(p.id));
  const heading=flowElement('div',undefined,'flow-head'),name=flowElement('div');
  name.append(flowElement('h3',p.name||('Profil '+p.id)),flowElement('span',p.review_required?'Zonen prüfen':active?'Aktiv':p.configured?'Konfiguriert':'Noch nicht konfiguriert','flow-badge'));
  heading.append(flowElement('span',profileIcon(p.icon_id),'profile-icon'),name);card.append(heading);
  const stats=flowElement('div',undefined,'profile-stats');
  for(const [key,value] of [['Geschwindigkeit',p.configured?profileSpeedLabel(p):'–'],['Aktive Zonen',p.configured?activeZoneNumbers(p).join(', '):'–']]){
   const col=flowElement('div',undefined,'profile-stat');col.append(flowElement('span',key),flowElement('strong',value));stats.append(col);
  }
  card.append(stats);
  const actions=flowElement('div',undefined,'profile-card-actions');
  actions.append(flowButton(p.configured?'Bearbeiten':'+ Profil einrichten',()=>openProfileEditor(p.id),p.configured?'':'primary'));
  if(p.configured){const activate=flowButton('Manuell wählen',()=>selectProfile(p.id));activate.disabled=commandBusy||!!p.review_required||(active&&!profilesState.schedule.enabled);actions.append(activate);}
  card.append(actions);list.append(card);
 }
 $('sharedPlanOpen').disabled=!profilesState.shared_zone_plan||commandBusy;
 const review=profilesState.profiles.filter(p=>p.review_required);
 $('sharedPlanReview').hidden=!review.length;
 $('sharedPlanReview').textContent='Nach der Vereinheitlichung prüfen und speichern: '+review.map(p=>p.name).join(', ')+'. Der Zeitplan wurde ausgeschaltet.';
 const pending=profilesState.pending_profile;
 $('profilesActive').textContent=(profilesState.schedule.enabled?'Zeitplan · ':'Manuell · ')+profileName(profilesState.active_profile)+(pending?' · Wechsel vorgemerkt':'');
 $('activeProfileZonesHint').textContent='Aktuell: '+profileName(profilesState.active_profile)+(profileGeometryLocked()?'. Zeitplan, Profilwechsel oder Zonenauswahl aktiv: Einstellungen direkt im Profil bearbeiten.':'. Änderungen hier gelten für das aktive Profil. Ganze Profile und erreichbare Zonen oben bearbeiten.');
 $('profileZoneEditActive').hidden=false;
 $('configApplyBtn').disabled=profileLegacyLocked()||commandBusy;$('configSaveBtn').disabled=profileLegacyLocked()||commandBusy;
 if(zonesLoaded)zoneInputs();
 renderProfileSaveStatus();
 renderScheduleStatus();
}
function renderProfileSaveStatus(){
 if(!profilesState)return;
 $('profilesSaveState').textContent=profilesState.save_failed?'Speichern fehlgeschlagen. Einstellungen erneut speichern.':(profileWriteUnconfirmed||profilesState.save_pending)?'Einstellungen angenommen; dauerhafte Speicherung im Gerät noch ausstehend / nicht bestätigt.':'Im Gerät gespeichert; kein Schreibvorgang ausstehend.';
 $('profilesSaveState').style.color=profilesState.save_failed?'#963345':'#56758a';
}
function markProfileWriteAccepted(){profileWriteUnconfirmed=true;if(profilesState){profilesState.save_pending=true;profilesState.save_failed=false;}renderProfileSaveStatus();}
async function refreshProfileSaveStatus(silent=false){
 if(!profilesState)return false;
 try{
  const data=await call('schedule');
  if(typeof data.save_pending!=='boolean'||typeof data.save_failed!=='boolean')throw Error('Speicherstatus fehlt in Geräteantwort.');
  profilesState.save_pending=data.save_pending;profilesState.save_failed=data.save_failed;profileWriteUnconfirmed=data.save_pending;renderProfileSaveStatus();
  if(data.save_failed&&!silent)notify('Dauerhafte Speicherung im Gerät fehlgeschlagen. Bitte erneut speichern.',true);
  return !data.save_pending;
 }catch(e){if(!silent)notify('Speicherstatus konnte nicht geprüft werden: '+e.message,true);return false;}
}
function watchProfileSave(){
 const token=++profileSaveWatch;
 if(!profileWriteUnconfirmed&&!profilesState?.save_pending)return;
 const check=attempt=>setTimeout(async()=>{
  if(token!==profileSaveWatch)return;
  if(await refreshProfileSaveStatus(true))return;
  if(attempt<18)check(attempt+1);
  else $('profilesSaveState').textContent='Dauerhafte Speicherung noch nicht bestätigt. „Speicherstatus prüfen“ erneut wählen, bevor die Versorgung getrennt wird.';
 },1000);
 check(1);
}
async function loadProfiles(replaceDraft=false){
 if(profilesBusy||uploadingFirmware)return false;
 profilesBusy=true;
 try{
  const p=await call('profiles');
  if(!Array.isArray(p.profiles)||p.profiles.length!==4||!p.schedule||!Array.isArray(p.schedule.entries))throw Error('Profile werden von dieser Firmware nicht unterstützt oder die Antwort ist unvollständig.');
  if(!p.profiles.every((q,i)=>q.id===i+1))throw Error('Ungültige Profil-IDs in Geräteantwort.');
  if(typeof p.save_pending!=='boolean'||typeof p.save_failed!=='boolean')throw Error('Speicherstatus fehlt in Geräteantwort.');
  if(p.shared_zone_plan){
   const z=p.zone_plan;
   if(!Number.isInteger(p.plan_revision)||p.plan_revision<1||p.plan_revision>0xffffffff||!z||!Number.isInteger(z.count)||z.count<1||z.count>6||
      !Number.isFinite(z.left_deg)||!Number.isFinite(z.right_deg)||!Array.isArray(z.boundaries)||z.boundaries.length!==z.count-1||
      !Array.isArray(z.zone_icon_ids)||z.zone_icon_ids.length!==6||z.zone_icon_ids.some(v=>!Number.isInteger(v)||v<0||v>=8))throw Error('Gemeinsamer Zonenplan ist unvollständig.');
   const edges=[z.left_deg,...z.boundaries,z.right_deg];
   if(!Number.isFinite(p.safety_min_deg)||!Number.isFinite(p.safety_max_deg)||z.left_deg<p.safety_min_deg||z.right_deg>p.safety_max_deg||
      edges.some((v,i)=>!Number.isFinite(v)||(i>0&&v-edges[i-1]<1-0.00001)))throw Error('Gemeinsame Zonengrenzen sind ungültig.');
   if(p.profiles.some(q=>q.configured&&(!q.motion||!q.zones||q.motion.left_deg!==z.left_deg||q.motion.right_deg!==z.right_deg||q.zones.count!==z.count||
      JSON.stringify(q.zones.boundaries)!==JSON.stringify(z.boundaries)||JSON.stringify(q.zone_icon_ids)!==JSON.stringify(z.zone_icon_ids))))throw Error('Profil weicht vom gemeinsamen Zonenplan ab.');
  }
  profilesState=p;profileWriteUnconfirmed=p.save_pending;flowRevision=p.revision;
  if(lastProfileRevision===null)lastProfileRevision=p.revision;
  $('profilesUnavailable').hidden=true;
  if(replaceDraft||!scheduleDirty){scheduleRows=p.schedule.entries.map(e=>({...e}));$('scheduleEnabled').checked=!!p.schedule.enabled;scheduleDirty=false;renderScheduleRows();}
  renderProfileCards();drawSchedule();return true;
 }catch(e){$('profilesUnavailable').hidden=false;$('profilesUnavailable').textContent='Profile nicht verfügbar: '+e.message;return false;}
 finally{profilesBusy=false;}
}
function showFlowPane(pane){
 flowPane=pane==='schedule'?'schedule':'profiles';
 $('profilesPanel').hidden=flowPane!=='profiles';$('schedulePanel').hidden=flowPane!=='schedule';
 for(const [id,selected] of [['profilesTab',flowPane==='profiles'],['scheduleTab',flowPane==='schedule']]){$(id).classList.toggle('selected',selected);$(id).setAttribute('aria-selected',selected?'true':'false');}
 if(!profilesState)void loadProfiles(true);else if(flowPane==='schedule'){scheduleInputs();void loadProfiles(false);}
}
function openSharedPlan(){
 if(!profilesState?.shared_zone_plan||commandBusy)return;
 closeProfileEditor();
 const p=profilesState.zone_plan;sharedEditRevision=profilesState.plan_revision;
 $('sharedPlanLeft').value=p.left_deg;$('sharedPlanRight').value=p.right_deg;$('sharedPlanCount').value=String(p.count);
 for(let i=1;i<=6;i++){fillProfileIconSelect('sharedPlanIcon'+i,p.zone_icon_ids[i-1]);if(i<6)$('sharedPlanBoundary'+i).value=p.boundaries[i-1]??0;}
 $('sharedPlanEditor').hidden=false;sharedPlanInputs();$('sharedPlanEditor').scrollIntoView?.({behavior:'smooth',block:'nearest'});
}
function closeSharedPlan(){$('sharedPlanEditor').hidden=true;}
function sharedPlanCountChanged(){
 const n=finiteField('sharedPlanCount'),l=finiteField('sharedPlanLeft'),r=finiteField('sharedPlanRight');
 if(Number.isInteger(n)&&n>=1&&n<=6&&Number.isFinite(l)&&Number.isFinite(r))
  for(let i=1;i<n;i++)$('sharedPlanBoundary'+i).value=Number((l+(r-l)*i/n).toFixed(3));
 sharedPlanInputs();
}
function sharedPlanDraft(){
 const d={left:finiteField('sharedPlanLeft'),right:finiteField('sharedPlanRight'),count:finiteField('sharedPlanCount'),plan_revision:sharedEditRevision,confirmed:1,error:''};
 const fail=m=>{d.error=m;return d;};
 if(!Number.isInteger(d.count)||d.count<1||d.count>6)return fail('1 bis 6 gemeinsame Zonen erforderlich.');
 if(!Number.isFinite(d.left)||!Number.isFinite(d.right)||d.left<profilesState.safety_min_deg||d.right>profilesState.safety_max_deg||d.right-d.left<d.count)return fail('Winkel innerhalb der Kalibrierung und mindestens 1 Grad je Zone erforderlich.');
 let from=d.left;
 for(let i=1;i<=6;i++){
  const icon=finiteField('sharedPlanIcon'+i);if(!Number.isInteger(icon)||icon<0||icon>=8)return fail('Ungueltiges Zonensymbol.');d['zone_icon'+i]=icon;
  if(i<d.count){const b=finiteField('sharedPlanBoundary'+i);if(!Number.isFinite(b)||b-from<1||d.right-b<1)return fail('Zonengrenzen müssen aufsteigend mit mindestens 1 Grad Abstand sein.');d['boundary'+i]=b;from=b;}
 }
 for(const p of configuredProfiles())if(!(p.active_mask&((1<<d.count)-1)))return fail('Profil '+p.id+': Die letzte aktive Zone würde entfernt. Zuerst das Profil anpassen.');
 return d;
}
function sharedPlanInputs(){
 const n=Number($('sharedPlanCount').value)||1;
 for(let i=1;i<=6;i++){$('sharedPlanRow'+i).hidden=i>n;if(i<6)$('sharedPlanBoundaryRow'+i).hidden=i>=n;}
 const d=sharedPlanDraft();$('sharedPlanValidation').textContent=d.error||'Gemeinsamer Plan gültig. Änderungen betreffen alle Profile.';
 $('sharedPlanValidation').classList.toggle('bad',!!d.error);$('sharedPlanSave').disabled=!!d.error||commandBusy;return d;
}
async function saveSharedPlan(){
 if(commandBusy)return;const d=sharedPlanInputs();if(d.error)return;
 if(!confirm('Gemeinsamen Zonenplan für '+configuredProfiles().map(p=>p.name).join(', ')+' übernehmen? Bestehende Geschwindigkeiten und Aktivierungen bleiben nach Zonennummer erhalten; neue Zonen sind inaktiv.'))return;
 const values={...d};delete values.error;commandBusy=true;sharedPlanInputs();
 try{await call('zone-plan',values);markProfileWriteAccepted();const loaded=await loadProfiles(false);if(loaded)closeSharedPlan();notify(loaded?'Gemeinsamer Zonenplan angenommen; Speicherung vorgemerkt.':'Angenommen; Rücklesen noch nicht möglich.',!loaded);await refresh();await getZones();}
 catch(e){notify('Zonenplan nicht gespeichert: '+e.message,true);}
 finally{commandBusy=false;if(!$('sharedPlanEditor').hidden)sharedPlanInputs();renderProfileCards();watchProfileSave();}
}
function openProfileEditor(id){
 if(!profilesState||commandBusy)return;
 if(!profilesState.shared_zone_plan){notify('Firmware 0.9.0 oder neuer für gemeinsame Zonen erforderlich.',true);return;}
 closeSharedPlan();
 const slot=profileById(id),base=slot?.configured?slot:profileById(profilesState.active_profile)||configuredProfiles()[0];
 if(!base?.motion||!base.zones){notify('Zuerst gültige Drehparameter vom Gerät laden.',true);return;}
 profileEditId=Number(id);profileMask=base.active_mask;
 profileEditPlanRevision=profilesState.plan_revision;profileEditReview=!!slot.review_required;
 $('profileReviewHint').hidden=!profileEditReview;
 $('profileEditor').hidden=false;$('profileEditorTitle').textContent='Profil '+id+' bearbeiten';$('profileDeleteBtn').hidden=!slot.configured||configuredProfiles().length<=1;
 $('profileName').value=slot.configured?slot.name:'Profil '+id;
 const m=base.motion,z=base.zones;
 $('profileLeft').value=m.left_deg;$('profileRight').value=m.right_deg;$('profileCount').value=String(z.count);
 fillProfileIconSelect('profileIcon',slot.configured?slot.icon_id:0);
 $('profileAccel').value=m.accel_deg_s2;$('profileDwell').value=m.dwell_ms;
 for(let i=1;i<=6;i++){fillProfileIconSelect('profileZoneIcon'+i,base.zone_icon_ids?.[i-1]??0);$('profileZoneSpeed'+i).value=z.speeds[i-1]??12;if(i<6){$('profileBoundary'+i).value=z.boundaries[i-1]??(m.left_deg+(m.right_deg-m.left_deg)*i/z.count);$('profilePause'+i).value=z.pauses[i-1]||0;}}
 profileInputs();$('profileEditor').scrollIntoView?.({behavior:'smooth',block:'nearest'});
}
function closeProfileEditor(){profileEditId=0;$('profileEditor').hidden=true;}
function profileZoneToggle(index){profileMask^=1<<index;profileInputs();}
function contiguousMask(mask,count){if(!Number.isInteger(mask)||mask<=0||(mask&~((1<<count)-1)))return false;while((mask&1)===0)mask>>=1;return (mask&(mask+1))===0;}
function profileDraft(){
 const count=finiteField('profileCount'),left=finiteField('profileLeft'),right=finiteField('profileRight'),speed=finiteField('profileZoneSpeed1'),icon_id=finiteField('profileIcon'),accel=finiteField('profileAccel'),dwell=finiteField('profileDwell');
 const d={id:profileEditId,configured:1,name:$('profileName').value.trim(),left,right,speed,icon_id,accel,dwell,count,active_mask:profileMask,plan_revision:profileEditPlanRevision,review_confirmed:profileEditReview?1:0,error:''};
 const fail=message=>{d.error=message;return d;};
 if(profilesState?.shared_zone_plan&&profileEditPlanRevision!==profilesState.plan_revision)return fail('Gemeinsamer Zonenplan wurde geändert. Profil schließen und neu öffnen.');
 let bytes=0;try{bytes=encodeURIComponent(d.name).replace(/%[A-F\d]{2}/gi,'x').length;}catch(_){return fail('Der Profilname enthält ungültige Zeichen.');}
 if(!d.name||bytes>32||/[\x00-\x1f\x7f]/.test(d.name))return fail('Name: 1 bis 32 UTF-8-Bytes, ohne Steuerzeichen. Umlaute belegen mehr als ein Byte.');
 if(!Number.isInteger(count)||count<1||count>6)return fail('Bitte 1 bis 6 Zonen auswählen.');
 if(!Number.isFinite(left)||!Number.isFinite(right)||left<Number(profilesState?.safety_min_deg??-90)||right>Number(profilesState?.safety_max_deg??90)||right-left<count)return fail('Die Winkel müssen innerhalb der kalibrierten Grenzen liegen; jede Zone benötigt mindestens 1°.');
 if(!Number.isInteger(icon_id)||icon_id<0||icon_id>=PROFILE_ICONS.length)return fail('Bitte ein gültiges Profilsymbol auswählen.');
 for(let i=1;i<=6;i++){const icon=finiteField('profileZoneIcon'+i);if(!Number.isInteger(icon)||icon<0||icon>=PROFILE_ICONS.length)return fail('Zone '+i+': ungültiges Symbol.');d['zone_icon'+i]=icon;}
 if(!Number.isFinite(accel)||accel<1||accel>1000)return fail('Beschleunigung: 1 bis 1000 °/s².');
 if(!Number.isInteger(dwell)||dwell<0||dwell>120000)return fail('Endlagenpause: 0 bis 120000 ganze Millisekunden.');
 if(!contiguousMask(profileMask,count))return fail('Mindestens eine Zone aktivieren. Aktive Zonen müssen direkt nebeneinander liegen.');
 let from=left;
 for(let i=1;i<=count;i++){
  const v=finiteField('profileZoneSpeed'+i);d['speed'+i]=v;
  if(!Number.isFinite(v)||v<0.2||v>90)return fail('Zone '+i+': Geschwindigkeit 0,2 bis 90 °/s.');
  const to=i===count?right:finiteField('profileBoundary'+i);
  if(!Number.isFinite(to)||to-from<1-0.00001||to>right)return fail('Zone '+i+': Grenzen müssen aufsteigend sein und mindestens 1° Abstand haben.');
  if(i<count){const pause=finiteField('profilePause'+i);d['boundary'+i]=to;d['pause'+i]=pause;if(!Number.isInteger(pause)||pause<0||pause>120000)return fail('Übergang '+i+': Pause 0 bis 120000 ganze Millisekunden.');}
  from=to;
 }
 return d;
}
function profileInputs(){
 if(!profileEditId)return null;
 const n=Number($('profileCount').value)||1;
 for(let i=1;i<=6;i++){$('profileZoneRow'+i).hidden=i>n;if(i<6){$('profileBoundaryRow'+i).hidden=true;$('profilePauseRow'+i).hidden=i>=n;}}
 const buttons=$('profileZoneButtons');buttons.replaceChildren();
 for(let i=0;i<n&&i<6;i++){const on=(profileMask&(1<<i))!==0;const b=flowButton(profileIcon(finiteField('profileZoneIcon'+(i+1)))+' '+String(i+1),()=>profileZoneToggle(i),on?'selected':'');b.setAttribute('aria-pressed',on?'true':'false');b.setAttribute('aria-label','Zone '+(i+1)+(on?' aktiv':' inaktiv'));buttons.append(b);}
 const d=profileDraft();$('profileValidation').classList.toggle('bad',!!d.error);$('profileValidation').textContent=d.error||'Gültiges Profil. Speichern ändert die Profildaten; „Manuell wählen“ aktiviert es bei ausgeschaltetem Zeitplan.';
 $('profileSaveBtn').disabled=!!d.error||commandBusy;$('profileDeleteBtn').disabled=commandBusy;drawProfileArc(d);return d;
}
function drawProfileArc(d){
 const min=Number(profilesState?.safety_min_deg??-90),max=Number(profilesState?.safety_max_deg??90);
 let svg='<path d="'+zoneArcPath(min,max)+'" fill="none" stroke="#d8e3ea" stroke-width="28"/>';
 if(Number.isFinite(d.left)&&Number.isFinite(d.right)&&d.right>d.left&&d.left>=min&&d.right<=max){
  const count=d.count,edges=[d.left];for(let i=1;i<count;i++)edges.push(finiteField('profileBoundary'+i));edges.push(d.right);
  for(let i=0;i<count;i++)if(Number.isFinite(edges[i])&&Number.isFinite(edges[i+1])&&edges[i+1]>edges[i]){
   const selected=(profileMask&(1<<i))!==0;
   svg+='<path d="'+zoneArcPath(edges[i],edges[i+1])+'" fill="none" stroke="'+(selected?profileColor(profileEditId):'#bdccd7')+'" stroke-width="27"/>';
   const q=zonePoint((edges[i]+edges[i+1])/2,84);svg+='<text x="'+q[0].toFixed(1)+'" y="'+(q[1]+5).toFixed(1)+'" text-anchor="middle" font-size="14" font-weight="700" fill="'+(selected?'#fff':'#415f72')+'">'+(i+1)+'</text>';
  }
 }
 svg+='<text x="180" y="176" text-anchor="middle" fill="#5c7687" font-size="12">Aktive Zonen '+Array.from({length:d.count},(_,i)=>i+1).filter(i=>profileMask&(1<<(i-1))).join(', ')+'</text>';
 svg+='<text x="180" y="196" text-anchor="middle" fill="#526d81" font-size="12">'+min+'° … '+max+'°</text>';
 $('profileZoneArc').innerHTML=svg;
}
async function saveProfile(){
 if(commandBusy)return;const d=profileInputs();if(!d||d.error){notify(d?.error||'Kein Profil gewählt.',true);return;}
 const values={...d};delete values.error;
 commandBusy=true;profileInputs();
 try{await call('profiles',values);markProfileWriteAccepted();const loaded=await loadProfiles(false);if(loaded)closeProfileEditor();notify(loaded?'Profil angenommen; dauerhafte Speicherung im Gerät vorgemerkt.':'Profil angenommen, Rücklesen noch nicht möglich. Entwurf bleibt geöffnet; dauerhafte Speicherung noch nicht bestätigt.',!loaded);await refresh();await getZones();}
 catch(e){notify('Profil konnte nicht gespeichert werden: '+e.message,true);}
 finally{commandBusy=false;if(profileEditId)profileInputs();renderProfileCards();watchProfileSave();}
}
async function deleteProfile(){
 if(commandBusy||!profileEditId)return;
 const p=profileById(profileEditId);
 if(!p?.configured||configuredProfiles().length<=1)return;
 if(!confirm('„'+p.name+'“ löschen? Der Profilplatz wird wieder als nicht konfiguriert angezeigt. Falls der Zeitplan dieses Profil verwendet, wird der Zeitplan gelöscht.'))return;
 commandBusy=true;profileInputs();
 try{await call('profiles',{id:profileEditId,configured:0,plan_revision:profilesState.plan_revision});markProfileWriteAccepted();const loaded=await loadProfiles(true);if(loaded)closeProfileEditor();notify(loaded?'Profil gelöscht; Profilplatz ist wieder frei.':'Profil gelöscht, Rücklesen noch nicht möglich.',!loaded);await refresh();await getZones();}
 catch(e){notify('Profil konnte nicht gelöscht werden: '+e.message,true);}
 finally{commandBusy=false;if(profileEditId)profileInputs();renderProfileCards();watchProfileSave();}
}
async function selectProfile(id){
 if(commandBusy||!profileById(id)?.configured||profileById(id)?.review_required)return;
 if(profilesState.schedule.enabled&&!confirm('„'+profileName(id)+'“ manuell wählen und den täglichen Zeitplan ausschalten?'))return;
 commandBusy=true;
 try{await call('profiles/select',{id});markProfileWriteAccepted();const loaded=await loadProfiles(true);if(loaded)scheduleDirty=false;await refresh();await getZones();notify('Profil gewählt. '+(profilesState?.pending_profile?'Der Wechsel ist vorgemerkt und wird im Automatikbetrieb ausgeführt.':'Ein ausgeschalteter Motor bleibt ausgeschaltet.'));}
 catch(e){notify('Profilwechsel fehlgeschlagen: '+e.message,true);}
 finally{commandBusy=false;renderProfileCards();watchProfileSave();}
}
function renderScheduleStatus(){
 if(!profilesState)return;
 const s=profilesState,pending=s.pending_profile;
 let text=s.time_valid?'Gerätezeit beim Abruf '+minuteLabel(s.local_minute)+' · Europa/Berlin.':'Geräteuhr noch nicht synchronisiert. Bis dahin gilt das manuell gewählte Profil „'+profileName(s.selected_profile)+'“.';
 if(pending)text+=' Wechsel auf „'+profileName(pending)+'“ vorgemerkt.';
 if(s.schedule.enabled)text+=' Zeitplan im Gerät eingeschaltet.';else text+=' Zeitplan im Gerät ausgeschaltet.';
 $('scheduleClockState').textContent=text;$('scheduleClockState').classList.toggle('warn',!s.time_valid||!!pending);
}
function renderScheduleRows(){
 const holder=$('scheduleEntries');holder.replaceChildren();
 scheduleRows.forEach((entry,index)=>{
  const row=flowElement('div',undefined,'schedule-entry');row.style.setProperty('--profile-color',profileColor(entry.profile_id));
  const note=flowElement('div',undefined,'schedule-entry-note');
  const updateNote=()=>{note.textContent=Number.isInteger(entry.start_minute)&&Number.isInteger(entry.end_minute)?minuteLabel(entry.start_minute)+'–'+minuteLabel(entry.end_minute)+(entry.start_minute===entry.end_minute?' · ganzer Tag':entry.end_minute<entry.start_minute?' · über Mitternacht':''):'Gültige Uhrzeiten auswählen.';};updateNote();
  for(const [label,key] of [['Von','start_minute'],['Bis','end_minute']]){
   const field=flowElement('div'),caption=flowElement('label',label),input=flowElement('input');
   input.type='time';input.step='60';input.setAttribute('lang','de-DE');input.value=Number.isFinite(entry[key])?minuteLabel(entry[key]):'';input.setAttribute('aria-label','Zeitfenster '+(index+1)+' '+label);
   input.oninput=()=>{entry[key]=timeMinute(input.value);updateNote();scheduleInputs(true);};caption.append(input);field.append(caption);row.append(field);
  }
  const field=flowElement('div',undefined,'schedule-profile-field'),caption=flowElement('label','Profil'),select=flowElement('select');select.setAttribute('aria-label','Zeitfenster '+(index+1)+' Profil');
  for(const p of configuredProfiles()){const option=flowElement('option',p.name);option.value=String(p.id);select.append(option);}select.value=String(entry.profile_id);
  select.onchange=()=>{entry.profile_id=Number(select.value);row.style.setProperty('--profile-color',profileColor(entry.profile_id));scheduleInputs(true);};caption.append(select);field.append(caption);row.append(field);
  const remove=flowButton('×',()=>{scheduleRows.splice(index,1);scheduleDirty=true;renderScheduleRows();},'schedule-remove');remove.setAttribute('aria-label','Zeitfenster '+(index+1)+' entfernen');row.append(remove);
  row.append(note);holder.append(row);
 });
 scheduleInputs();
}
function scheduleDraft(){
 const d={enabled:!!$('scheduleEnabled').checked,entries:scheduleRows.map(e=>({...e})),error:'',covered:0};
 const fail=message=>{d.error=message;return d;};
 if(d.entries.length>8)return fail('Maximal acht Zeitfenster sind möglich.');
 const coverage=new Array(1440).fill(0);
 for(let i=0;i<d.entries.length;i++){
  const e=d.entries[i];
  if(!Number.isInteger(e.start_minute)||!Number.isInteger(e.end_minute)||e.start_minute<0||e.end_minute<0||e.start_minute>=1440||e.end_minute>=1440)return fail('Zeitfenster '+(i+1)+': gültige Uhrzeiten auswählen.');
  if(!profileById(e.profile_id)?.configured)return fail('Zeitfenster '+(i+1)+': ein eingerichtetes Profil auswählen.');
  if(d.enabled&&profileById(e.profile_id)?.review_required)return fail('Profil '+e.profile_id+' zuerst prüfen und speichern.');
  if(e.start_minute===e.end_minute&&d.entries.length!==1)return fail('Gleiche Start- und Endzeit bedeutet 24 Stunden und ist nur als einziges Zeitfenster erlaubt.');
  const duration=(e.end_minute-e.start_minute+1440)%1440||1440;
  for(let t=0;t<duration;t++){const minute=(e.start_minute+t)%1440;if(++coverage[minute]>1)return fail('Zeitfenster überlappen bei '+minuteLabel(minute)+'. Jeder Zeitpunkt darf nur einem Profil gehören.');}
 }
 d.covered=coverage.filter(Boolean).length;
 if(d.enabled&&d.covered!==1440)return fail('Der aktivierte Zeitplan muss alle 24 Stunden abdecken. Es fehlen '+(1440-d.covered)+' Minuten.');
 return d;
}
function scheduleInputs(edited=false){
 if(edited)scheduleDirty=true;
 const d=scheduleDraft();
 $('scheduleValidation').classList.toggle('bad',!!d.error);$('scheduleValidation').classList.toggle('warn',!d.error&&d.covered!==1440);
 $('scheduleValidation').textContent=d.error||(d.covered===1440?'24 Stunden lückenlos und ohne Überlappung abgedeckt.':d.entries.length?'Entwurf: '+d.covered+' von 1440 Minuten belegt. Vor dem Aktivieren die Lücken schließen.':'Noch keine Zeitfenster. Ein Profil kann auch den ganzen Tag gelten.')+(scheduleDirty?' Änderungen noch nicht gespeichert.':'');
 $('scheduleSaveBtn').disabled=!!d.error||commandBusy||!profilesState;
 $('scheduleAddBtn').disabled=scheduleRows.length>=8||!configuredProfiles().length||commandBusy;
 $('scheduleExampleBtn').disabled=configuredProfiles().length<2||commandBusy;
 drawSchedule(d);return d;
}
function addScheduleEntry(){
 if(scheduleRows.length>=8||!configuredProfiles().length)return;
 const previous=scheduleRows[scheduleRows.length-1];
 scheduleRows.push({start_minute:previous?.end_minute??0,end_minute:previous?((previous.end_minute+360)%1440):0,profile_id:configuredProfiles()[Math.min(scheduleRows.length,configuredProfiles().length-1)].id});
 scheduleDirty=true;renderScheduleRows();
}
function scheduleExample(){
 const p=configuredProfiles();if(p.length<2)return;
 if(scheduleDirty&&!confirm('Den ungespeicherten Entwurf durch 08:00–20:00 / 20:00–08:00 ersetzen?'))return;
 scheduleRows=[{start_minute:480,end_minute:1200,profile_id:p[0].id},{start_minute:1200,end_minute:480,profile_id:p[1].id}];scheduleDirty=true;renderScheduleRows();
}
function scheduleSegments(entry){
 const s=entry.start_minute,e=entry.end_minute;
 if(!Number.isInteger(s)||!Number.isInteger(e)||s<0||e<0||s>=1440||e>=1440)return [];
 if(s===e)return [[0,1440]];
 return e>s?[[s,e]]:[[s,1440],[0,e]].filter(v=>v[1]>v[0]);
}
function drawSchedule(d=scheduleDraft()){
 const cx=180,cy=180,r=117;
 const pt=(minute,radius=r)=>{const a=minute/1440*2*Math.PI-Math.PI/2;return [cx+radius*Math.cos(a),cy+radius*Math.sin(a)];};
 const arc=(start,end)=>{if(end-start===1440)return arc(0,720)+' '+arc(720,1440);const a=pt(start),b=pt(end);return 'M'+a[0].toFixed(2)+' '+a[1].toFixed(2)+' A'+r+' '+r+' 0 '+(end-start>720?'1':'0')+' 1 '+b[0].toFixed(2)+' '+b[1].toFixed(2);};
 let svg='<circle cx="180" cy="180" r="117" fill="#f1f8fc" stroke="#dbe6ed" stroke-width="32"/>';
 for(const e of d.entries)for(const [start,end] of scheduleSegments(e))svg+='<path d="'+arc(start,end)+'" fill="none" stroke="'+profileColor(e.profile_id)+'" stroke-width="32"/>';
 for(let hour=0;hour<24;hour++){const a=pt(hour*60,143),b=pt(hour*60,hour%6===0?152:148);svg+='<line x1="'+a[0].toFixed(1)+'" y1="'+a[1].toFixed(1)+'" x2="'+b[0].toFixed(1)+'" y2="'+b[1].toFixed(1)+'" stroke="#8ca8b9" stroke-width="'+(hour%6===0?2:1)+'"/>';}
 for(const [minute,text] of [[0,'00:00'],[360,'06:00'],[720,'12:00'],[1080,'18:00']]){const q=pt(minute,165);svg+='<text x="'+q[0].toFixed(1)+'" y="'+(q[1]+4).toFixed(1)+'" text-anchor="middle" fill="#426277" font-size="12">'+text+'</text>';}
 const validTime=profilesState?.time_valid&&Number.isInteger(profilesState.local_minute)&&profilesState.local_minute>=0;
 if(validTime){const q=pt(profilesState.local_minute);svg+='<circle cx="'+q[0].toFixed(2)+'" cy="'+q[1].toFixed(2)+'" r="8" fill="#fff" stroke="#183d52" stroke-width="3"/>';}
 svg+='<text x="180" y="157" text-anchor="middle" fill="#497587" font-size="11">'+(scheduleDirty?'VORSCHAU · UNGESPEICHERT':'GERÄTEZEIT BEIM ABRUF')+'</text>';
 svg+='<text x="180" y="188" text-anchor="middle" fill="#163b50" font-size="28" font-weight="700">'+(validTime?minuteLabel(profilesState.local_minute):'––:––')+'</text>';
 const active=profilesState?.active_profile;
 svg+='<text x="180" y="214" text-anchor="middle" fill="'+profileColor(active||1)+'" font-size="12">'+escapeSvg(active?'Aktiv: '+([...profileName(active)].length>22?[...profileName(active)].slice(0,21).join('')+'…':profileName(active)):'Gerät wird geladen')+'</text>';
 $('scheduleClock').innerHTML=svg;$('scheduleClock').setAttribute('aria-label','24-Stunden-Zeitplan: '+d.entries.map(e=>minuteLabel(e.start_minute)+' bis '+minuteLabel(e.end_minute)+' '+profileName(e.profile_id)).join('; ')+(d.error?'. Ungültiger Entwurf.':''));
 const track=$('scheduleTrack');track.replaceChildren();
 for(const e of d.entries)for(const [start,end] of scheduleSegments(e)){const segment=flowElement('span',end-start>=100?'P'+e.profile_id:'');segment.style.left=(start/14.4)+'%';segment.style.width=((end-start)/14.4)+'%';segment.style.background=profileColor(e.profile_id);segment.title=minuteLabel(start)+'–'+(end===1440?'24:00':minuteLabel(end))+' · '+profileName(e.profile_id);track.append(segment);}
 const legend=$('scheduleLegend');legend.replaceChildren();for(const p of configuredProfiles()){const item=flowElement('span',p.name+' · Zonen '+activeZoneNumbers(p).join(', '));item.style.setProperty('--profile-color',profileColor(p.id));legend.append(item);}
}
function scheduleView(view){const circle=view==='circle';$('scheduleClock').hidden=!circle;$('scheduleTimeline').hidden=circle;for(const [id,on] of [['scheduleCircleBtn',circle],['scheduleTimelineBtn',!circle]]){$(id).classList.toggle('selected',on);$(id).setAttribute('aria-selected',on?'true':'false');}}
async function reloadFlowDraft(){if(scheduleDirty&&!confirm('Ungespeicherten Zeitplan verwerfen und den Gerätestand laden?'))return;await loadProfiles(true);}
async function saveSchedule(){
 if(commandBusy)return;const d=scheduleInputs();if(d.error||!profilesState){notify(d.error||'Gerätedaten fehlen.',true);return;}
 const values={enabled:d.enabled?1:0,count:d.entries.length};d.entries.forEach((e,i)=>{values['start'+i]=e.start_minute;values['end'+i]=e.end_minute;values['profile'+i]=e.profile_id;});
 commandBusy=true;scheduleInputs();
 try{await call('schedule',values);markProfileWriteAccepted();const loaded=await loadProfiles(true);if(loaded)scheduleDirty=false;await refresh();await getZones();notify(!loaded?'Zeitplan angenommen, Rücklesen noch nicht möglich. Entwurf bleibt erhalten; dauerhafte Speicherung noch nicht bestätigt.':d.enabled?'Täglicher Zeitplan aktiviert. Der ESP führt ihn selbstständig aus.':'Zeitplan als ausgeschalteter Entwurf angenommen.',!loaded);}
 catch(e){notify('Zeitplan konnte nicht gespeichert werden: '+e.message,true);}
 finally{commandBusy=false;scheduleInputs();renderProfileCards();watchProfileSave();}
}
async function reloadProfileRevision(revision){
 if(profileReloadBusy||Date.now()<profileReloadAfter)return;
 profileReloadBusy=true;
 try{const statusLoaded=await refresh(true);const zonesLoadedNow=statusLoaded?await getZones():false;const loaded=await loadProfiles(false);if(statusLoaded&&zonesLoadedNow&&loaded){lastProfileRevision=revision;profileReloadAfter=0;}else profileReloadAfter=Date.now()+4000;}
 finally{profileReloadBusy=false;}
}

// Only the visible customer overview polls, and only one compact position
// request can be in flight. /debug is a snapshot with a manual refresh button.
refresh();
if(!debugPage)setInterval(liveRefresh,250);
</script></body></html>
)REEFUI";
#endif
