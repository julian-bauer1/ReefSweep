#!/usr/bin/env python3
"""Generate PROGMEM header from the single HTML source, preserving UTF-8."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
html=(root/'web/index.html').read_text(encoding='utf-8')
assert ')REEFUI"' not in html
header='#pragma once\n#if defined(REEFSWEEP_BOARD_D1_MINI)\nstatic const char REEF_INDEX_HTML[] PROGMEM = R"REEFUI('+html+')REEFUI";\n#endif\n'
(root/'src/platform/web_ui.h').write_text(header,encoding='utf-8')
(root/'docs/web_preview.html').write_text(html,encoding='utf-8')
