"""Package the complete 1.1.0 build sources and verified redistributable audio."""
from pathlib import Path
import hashlib
import json
import zipfile

root = Path(__file__).resolve().parent
out = root / "release/Exhaustion-LipSync-1.1.0-Source.zip"
files = [root / p for p in ["CMakeLists.txt", "build.ps1", "package-release.ps1", "package_source.py", "verify_compatibility.py", "README.md", "RELEASE-README.md", "CHANGELOG.md", "VERIFICATION.md", "COPYING.txt", "EXCEPTIONS.md"]]
for folder in ["src", "tests", "cmake", "config", "dependencies", "distribution", "package/Sound", "package/licenses"]:
    files.extend(p for p in (root / folder).rglob("*") if p.is_file())
manifest = {}
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    for p in sorted(files):
        rel = p.relative_to(root)
        if any(x in {".git", "__pycache__"} for x in rel.parts): continue
        if p.suffix.lower() in {".dll", ".exe", ".lib", ".obj", ".pdb", ".log", ".zip", ".pyc"}: continue
        data = p.read_bytes()
        z.writestr(rel.as_posix(), data)
        manifest[rel.as_posix()] = hashlib.sha256(data).hexdigest()
    z.writestr("SOURCE-SHA256.json", json.dumps(manifest, indent=2))
with zipfile.ZipFile(out) as z:
    assert z.testzip() is None
    for name, digest in manifest.items(): assert hashlib.sha256(z.read(name)).hexdigest() == digest
print("PASS:", out, "complete source manifest verified")
