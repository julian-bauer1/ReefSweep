#!/usr/bin/env python3
"""Prevent implicit cp1252/default-text decoding in repository Python files."""
import ast
from pathlib import Path

root = Path(__file__).resolve().parents[1]
locations = [root / 'scripts', root / 'tests',
             root / 'apps/reefsweep_flutter/scripts',
             root / 'apps/reefsweep_flutter/tests']
checked = 0
for directory in locations:
    for path in directory.glob('*.py'):
        content = path.read_bytes().decode('utf-8')
        module = ast.parse(content, filename=str(path))
        checked += 1
        for node in ast.walk(module):
            if (isinstance(node, ast.Call) and
                isinstance(node.func, ast.Attribute) and
                node.func.attr in ('read_text', 'write_text')):
                assert any(k.arg == 'encoding' for k in node.keywords), (
                    f'{path.relative_to(root)}:{node.lineno}: '
                    f'Path.{node.func.attr} missing explicit encoding')
print(f'PASS: {checked} Python scripts/tests use explicit UTF-8 for text files')
