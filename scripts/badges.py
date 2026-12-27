"""Refresh local coverage badges from llvm-cov's core-only totals."""
import json
from pathlib import Path
import sys

totals = json.loads(Path(sys.argv[1]).read_text())['data'][0]['totals']
for key in ('lines', 'branches'):
    metric = totals[key]
    percent = round(metric['percent'])
    label = f'core {key}'
    color = '#267849' if percent >= 80 else '#996000'
    print(f'{label}: {metric["covered"]}/{metric["count"]} ({percent}%)')
    Path(f'docs/{key}.svg').write_text(f'''<svg xmlns="http://www.w3.org/2000/svg" width="146" height="20" role="img" aria-label="{label} {percent}%">
  <title>{label} {percent}%</title>
  <rect width="146" height="20" rx="3" fill="#424950"/>
  <path fill="{color}" d="M103 0h40q3 0 3 3v14q0 3-3 3h-40z"/>
  <g fill="white" font-family="Verdana, sans-serif" font-size="11" text-anchor="middle">
    <text x="51" y="14">{label}</text><text x="124" y="14">{percent}%</text>
  </g>
</svg>
''')
