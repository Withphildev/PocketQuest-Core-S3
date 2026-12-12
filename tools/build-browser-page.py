"""Pack the companion page using the browser assets already embedded from Mini."""
from pathlib import Path
import base64
import gzip
import json
import re

root = Path(__file__).resolve().parent.parent
header = root / "include/RoutePage.h"
packed = header.read_text()
original = gzip.decompress(bytes.fromhex("".join(re.findall(r"0x([0-9a-fA-F]{2})", packed)))).decode()
csp = json.loads(re.search(r"kRouteCsp\[\] = (.+);", packed)[1])

def embedded(script_id):
    return re.search(fr'<script [^>]*id="{script_id}"[^>]*>.*?</script>', original, re.S)[0]

imports = json.loads(re.search(r'<script type="importmap">(.*?)</script>', original, re.S)[1])
source = (root / "web/route/app.js").read_text()
source = re.sub(r"from ['\"]\.\./src/([^'\"]+)['\"]", r"from 'pq/src/\1'", source)
source = re.sub(r"from ['\"]\./([^'\"]+)['\"]", r"from 'pq/route/\1'", source)
imports["imports"]["pq/route/app.js"] = "data:text/javascript;base64," + base64.b64encode(source.encode()).decode()

page = (root / "web/route/index.html").read_text()
page = page.replace('<main>', '<main><p><a href="/" style="color:var(--gold)">← Saved hero dashboard</a></p>', 1)
page = re.sub(r'<div id="progress-notice".*?</div>',
              '<div id="progress-notice" class="notice">Connecting to the CoreS3 save.</div>', page, count=1)
entry = '<script type="module" src="app.js"></script>'
assert page.count(entry) == 1
page = page.replace(entry, embedded("embedded-assets") + embedded("device-route") +
                    '<script type="importmap">' + json.dumps(imports, separators=(",", ":")) + '</script>' +
                    '<script type="module">import "pq/route/app.js";</script>')
data = gzip.compress(page.encode(), compresslevel=9, mtime=0)
lines = ['#pragma once', '#include <Arduino.h>', f'static const char kRouteCsp[] = {json.dumps(csp)};',
         'static const unsigned char kRouteGzip[] PROGMEM = {']
lines += [",".join(f"0x{byte:02x}" for byte in data[i:i+24]) + "," for i in range(0, len(data), 24)]
lines += ['};', 'static constexpr size_t kRouteGzipSize = sizeof(kRouteGzip);']
header.write_text("\n".join(lines) + "\n")
print(f"Embedded companion browser page: {len(data):,} compressed bytes")
