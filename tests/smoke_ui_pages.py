#!/usr/bin/env python3
"""Static assertions for 1-6-zone customer layout, debug separation and API wiring."""
from html.parser import HTMLParser
from pathlib import Path
import re

class IDs(HTMLParser):
    def __init__(self):super().__init__();self.ids=[]
    def handle_starttag(self,tag,attrs):
        attrs=dict(attrs)
        if 'id' in attrs:self.ids.append(attrs['id'])

root=Path(__file__).resolve().parents[1]
html=(root/'docs/web_preview.html').read_text(encoding='utf8')
web=(root/'src/platform/web_ui.h').read_text(encoding='utf8')
network=(root/'src/platform/network.cpp').read_text(encoding='utf8')
assert 'server.on("/debug", HTTP_GET' in network
assert 'server.on("/api/v1/zones", HTTP_POST' in network
assert '"zone_count"' in network and '"zones"' in network or '\\"zone_count\\"' in network
assert html.count('<main')==2 and 'id="pageCustomer"' in html and 'id="pageDebug"' in html
assert 'id="zoneCount"' in html and all(f'value="{n}"' in html for n in range(1,7))
assert 'value="0">Aus' not in html
assert all(f'id="zoneRow{i}"' in html and f'id="zoneSpeed{i}"' in html for i in range(1,7))
assert all(f'id="zoneBoundary{i}"' in html and f'id="zonePause{i}"' in html for i in range(1,6))
assert 'function zonePoint(deg,r=120)' in html and 'zoneArcPath(safetyMin,safetyMax)' in html
assert 'id="zoneArcSvg"' in html and html.count('id="zoneArcSvg"')==1
assert 'id="position"' not in html and 'id="needle"' not in html
assert '<h2>Strömungsprofil</h2>' not in html and '<h2>Meine Positionen</h2>' not in html
assert 'id="liveLeft"' not in html and 'id="liveRight"' not in html and 'id="liveSpeed"' not in html
assert 'id="toggleAutoBtn"' in html and 'aria-pressed="false"' in html
assert 'function updateButtons(s)' in html and 'lastStatus=s;updateButtons(s)' in html
assert 'id="debugGrid"' in html and "['Freier Heap'" in html
assert 'id="wifiSelect"' in html and '(net.aps||1)' in html
assert 'if (!strongest) continue;' in network and 'WiFi.SSID(j)==ssid.c_str()' in network
assert 'reef_settings_set_autostart(false);' in network
assert 'if (app->mode==REEF_MODE_STOPPED && !app->armed)' in network
assert "call('zones',values)" in html
assert "call('action',{cmd:'stop'})" not in html
ids=IDs();ids.feed(html)
assert len(ids.ids)==len(set(ids.ids)), 'Duplicate HTML IDs'
# These two SVG nodes are built by drawZoneArc at runtime; they must be in
# that template instead of the static document (or lookup would fail).
dynamic_svg_ids = set(re.findall(r"svg\+='[^\n]*?id=\"([^\"]+)\"", html))
for elem in re.findall(r"\$\('([^']+)'\)", html):
    assert elem in ids.ids or elem in dynamic_svg_ids, f'missing element ID: {elem}'
assert web.count('static const char REEF_INDEX_HTML')==1
assert html in web, 'The preview must exactly match the embedded web interface'
print('PASS: 1..6 zones, dynamic mechanical arc, customer/debug separation, no duplicate control, live API')

# UI regression for M6: zone editor precedes movement; default -90/+90
# input may recover from a previously invalid draft while stepper ranges can expand.
assert web.index('<h2>Zonensteuerung</h2>') < web.index('<h2>Bewegung</h2>'), 'zone editor must be above movement controls'
assert "#zoneLeft, #zoneRight" in web, 'validation must clear stale invalid class from both angles'
assert 'id="fwVersion"' in html, 'Browser firmware version must come from API'
assert "$('fwVersion').textContent=s.firmware||'unbekannt'" in html
assert 'Firmware 0.6.4-dev' not in html, 'Old hard-coded firmware version must not return'
print('M6 layout/order and invalid marker reset: OK')
