"""Package an explicit allowlist. No original game files or local build overlays."""
from pathlib import Path
import hashlib
import zipfile
import os
import sys

os.chdir(Path(__file__).resolve().parent)
files = {p.name: p.read_bytes() for p in map(Path, (
    "package/launch.sh", "package/run.sh", "build/render.so", "src/post.frag",
    "package/install.py", "LICENSE", "README.md"))}
lib = files["render.so"]
if not (lib[:5] == b"\x7fELF\x02" and lib[18:20] == b"\xb7\x00" and
        1048576 < len(lib) < 2000000 and all(word not in lib for word in
        [b"frames.csv", b"gpu.log", b"sharcp03", b"PRIVATE_BUILD"])):
    sys.exit("Expected clean AArch64 renderer")
sha = lambda b: hashlib.sha256(b).hexdigest()
files["payload.sha256"] = "".join(
    f"{sha(files[n])}  {n}\n" for n in ["launch.sh","run.sh","post.frag","render.so"]
).encode()
out = Path("dist/TSCartoon-v0.1.0-alpha.2.zip")
out.parent.mkdir(exist_ok=True)
with zipfile.ZipFile(out, "w") as z:
    for name, data in sorted(files.items()):
        zi = zipfile.ZipInfo("TSCartoon-Mod/" + name)
        zi.create_system = 3
        zi.external_attr = (0o100755 if name.endswith(".sh") else 0o100644) << 16
        z.writestr(zi, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
with zipfile.ZipFile(out) as z:
    if z.testzip() is not None:
        raise RuntimeError("Archive verification failed")
line = f"{sha(out.read_bytes())}  {out.name}\n"
out.with_suffix(".zip.sha256").write_text(line, newline="\n")
print(line.strip())
