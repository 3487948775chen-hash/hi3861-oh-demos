"""Verify paths and exercise the portable ADC decoder, without the vendor SDK."""
import os
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
manifest = (root / 'root_BUILD.gn').read_text(encoding='utf-8')
targets = re.findall(r'"(demos/[^:"]+):(\w+)"', manifest)
if len(targets) != 8 or len(re.findall(r'^\s*"demos/', manifest, re.M)) != 1:
    raise SystemExit('Expected eight selectable targets with exactly one active')
for folder, target in targets:
    source = (root / folder / 'BUILD.gn').read_text(encoding='utf-8')
    if f'("{target}")' not in source:
        raise SystemExit(f'Missing target: {folder}:{target}')
for file in (root / 'demos').rglob('BUILD.gn'):
    for path in re.findall(r'"([^"]+\.c)"', file.read_text(encoding='utf-8')):
        if not (file.parent / path).is_file():
            raise SystemExit(f'Missing source: {path}')
print(f'PASS  GN      {len(targets)} local targets and their C paths', flush=True)
with tempfile.TemporaryDirectory() as folder:
    exe = Path(folder) / 'check.exe'
    subprocess.run([os.getenv('CC', 'gcc'), '-std=c11', '-Wall', '-Wextra',
                    '-Werror', '-pedantic', 'tests/test_adc.c', '-o', str(exe)],
                   cwd=root, check=True)
    subprocess.run([str(exe)], check=True)
