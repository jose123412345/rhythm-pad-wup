# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import hashlib, json, zipfile, struct, sys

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
    assert data[:4] == b"HBRW"
    assert len(data) > 48
    output = Path("build/apps/rhythm_pad.wup")
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(data)
(catalog / ".nojekyll").touch()
print("Verified Homebrew catalogue, ZIP checksum, app path and WUP magic")
