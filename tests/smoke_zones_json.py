#!/usr/bin/env python3
"""Parse the REAL formatter's JSON; the older JS mock missed a missing brace."""
import json
import subprocess
from pathlib import Path

root=Path(__file__).resolve().parents[1]
executable=root/'build/native/reef_zone_json_contract_tests'
result=subprocess.check_output([str(executable)],text=True)
for prefix,count in [('JSON_ONE ',1),('JSON_SIX ',6)]:
    line=next(x[len(prefix):] for x in result.splitlines() if x.startswith(prefix))
    doc=json.loads(line)
    assert doc['ok'] is True
    assert doc['zones']['count']==count
    assert len(doc['zones']['speeds'])==6
    assert len(doc['zones']['boundaries'])==5
    assert len(doc['zones']['pauses'])==5
    assert doc['safety_min_deg']==-90.0
    assert doc['safety_max_deg']==90.0
    if count==6:
        assert doc['zones']['boundaries'][:5]==[-8.0,-5.0,-2.0,1.0,4.0]
        assert doc['zones']['speeds'][:6]==[1,2,3,4,5,6]
    else:
        assert doc['zones']['speeds'][0]==12.0
print('PASS: actual HTTP zone JSON parses for 1 and 6 zones; full envelope maintained')
