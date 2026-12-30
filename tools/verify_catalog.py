# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import hashlib, json, zipfile, struct, sys, zlib

catalog = Path(sys.argv[1])
packages = json.loads((catalog / "repo.json").read_text())["packages"]
assert len(packages) == 1
p = packages[0]
assert p["name"] == "rhythm_pad"
assert p["binary"] == "apps/rhythm_pad/rhythm_pad.wup"
archive = catalog / "zips" / "rhythm_pad.zip"
assert hashlib.md5(archive.read_bytes()).hexdigest() == p["md5"]
assert (catalog / "packages" / "rhythm_pad" / "icon.png").is_file()
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    assert z.namelist() == [p["binary"]]
    data = z.read(p["binary"])
    # The outer WUP0 container wraps a raw-deflated HBRW ARM image.
    assert data[:4] == b"WUP0"
    header, offset, size, crc, icon_off, icon_w, icon_h = struct.unpack_from("<7I", data, 4)
    assert header >= 216 and offset >= header and offset + size <= len(data)
    compressed = data[offset:offset+size]
    assert zlib.crc32(compressed) & 0xFFFFFFFF == crc
    raw_size, flags = struct.unpack_from("<2I", data, 208)
    assert flags & 1, "WUP homebrew kernel flag missing"
    image = zlib.decompress(compressed, -15) if raw_size else compressed
    assert len(image) == raw_size if raw_size else True
    assert image[:4] == b"HBRW"
    entry, image_size = struct.unpack_from("<2I", image, 4)
    assert image_size == len(image)
    assert 0x80000 <= (entry & ~1) < 0x80000 + len(image)
    if icon_off:
        assert icon_w == icon_h == 64 and icon_off + 2*icon_w*icon_h <= len(data)
    output = Path("build/apps/rhythm_pad.wup")
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(data)
(catalog / ".nojekyll").touch()
print("Verified Homebrew catalogue, ZIP MD5, WUP0/CRC, HBRW ARM image and app path")
