#!/bin/bash
# Render pikchr source to SVG and trim blank margins.
# Usage: ./render.sh [input.pikchr] [output.svg]
#
# Defaults to system_overview.pikchr -> system_overview.svg

set -euo pipefail

DIR="$(cd "$(dirname "$0")" && pwd)"
INPUT="${1:-$DIR/system_overview.pikchr}"
OUTPUT="${2:-${INPUT%.pikchr}.svg}"

# Find pikchr binary
PIKCHR="${PIKCHR:-$(command -v pikchr 2>/dev/null || echo /tmp/pikchr)}"
if [ ! -x "$PIKCHR" ]; then
    echo "pikchr not found. Run pikchr_build.sh first." >&2
    exit 1
fi

# Render
"$PIKCHR" --svg-only "$INPUT" > "$OUTPUT"

# Trim blank margins (pikchr often leaves unused space)
python3 -c "
import re, sys

with open('$OUTPUT') as f:
    svg = f.read()

# Find all coordinate values in paths, text, and polygons
path_coords = re.findall(r'[ML]([0-9.]+),([0-9.]+)', svg)
text_coords = re.findall(r'<text x=\"([0-9.]+)\" y=\"([0-9.]+)\"', svg)
poly_points = re.findall(r'points=\"([^\"]+)\"', svg)
poly_coords = []
for p in poly_points:
    nums = re.findall(r'[0-9.]+', p)
    for i in range(0, len(nums), 2):
        poly_coords.append((float(nums[i]), float(nums[i+1])))

all_x = [float(c[0]) for c in path_coords + text_coords] + [c[0] for c in poly_coords]
all_y = [float(c[1]) for c in path_coords + text_coords] + [c[1] for c in poly_coords]

if not all_x or not all_y:
    sys.exit(0)

pad = 10
min_x = max(0, min(all_x) - pad)
min_y = max(0, min(all_y) - pad)
max_x = max(all_x) + pad
max_y = max(all_y) + pad

new_vb = f'{min_x:.0f} {min_y:.0f} {max_x - min_x:.0f} {max_y - min_y:.0f}'
svg = re.sub(r'viewBox=\"[^\"]+\"', f'viewBox=\"{new_vb}\"', svg)

with open('$OUTPUT', 'w') as f:
    f.write(svg)
"

echo "Rendered: $OUTPUT"
