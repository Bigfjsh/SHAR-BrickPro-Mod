"""Assemble an independent StockOS port on the PC. Never edit the source port."""
import argparse
import hashlib
import json
import re
import shutil
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
GAME = "8c69df751684909f24184c0d285b3248e727ce453e1a01792bf25516300449c2"
RUNTIME = "f6d769bd1afcd83c0816b7e0dee5eae17d5423ad64fa88a861bbd5641149d5ca"
ARCHIVE = "3552e3118edeb1c7f442d32227cdf7be7983ab310d7756195898e9d28ff2362e"
ASSETS = "6f888b4631decb0e7442771f859a57eb8da36c22e2db11de2b54dad672f32f55"


def sha(p):
    with p.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def regular(base, rel):
    p = base
    for name in rel.split("/"):
        if not name or name in (".", "..") or ":" in name or "\\" in name:
            raise ValueError(f"Unsafe path {rel!r}")
        p = p / name
        if p.is_symlink() or not p.resolve().is_relative_to(base):
            raise ValueError(f"Link outside package or symbolic link {p}")
    if not p.is_file():
        raise FileNotFoundError(p)
    return p


def manifest(base, name, digest):
    p = regular(base, name)
    if digest and sha(p) != digest:
        raise ValueError(f"Incompatible {name}. Check the required Brick Pro port.")
    result = {}
    for line in p.read_text(encoding="utf-8").splitlines():
        h, rel = line.split("  ", 1)
        if not re.fullmatch("[0-9a-f]{64}", h) or rel in result:
            raise ValueError(name)
        result[rel] = h
    return result


def install(source, output):
    src = source.resolve(strict=True)
    if output.is_symlink() or output.exists():
        raise FileExistsError(output)
    dst = output.resolve()
    if dst.is_relative_to(src) or not re.fullmatch("[A-Za-z0-9_-]+", dst.name):
        raise ValueError("Use a new sibling folder such as TSCartoon")
    pinned = sha(regular(src, "runtime.sha256"))
    rt = manifest(src, "runtime.sha256", ARCHIVE if pinned == ARCHIVE else RUNTIME)
    assets = manifest(src, "game/assets.sha256", ASSETS)
    if regular(src, ".bpk-owner").read_text().strip() != "SimpsonsHitRun-BrickPro owner 2026-11-02":
        raise ValueError("Unsupported base")
    cfg = json.loads(regular(src, "config.json").read_bytes())
    icon = regular(src, cfg["icon"])
    names = ["launch.sh", "run.sh", "render.so", "post.frag"]
    payload = manifest(HERE, "payload.sha256", None)
    if sorted(payload) != sorted(names):
        raise ValueError("Unexpected payload")
    with tempfile.TemporaryDirectory(dir=dst.parent, prefix=".ts-") as tmp:
        root = Path(tmp) / "staged"
        (root / "mod").mkdir(parents=True)
        core = {}

        def copy(file, rel, expected=None):
            target = root / rel
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy(file, target)
            if expected and sha(target) != expected:
                raise ValueError(f"Checksum mismatch for {rel}")
            return target

        for name in names:
            rel = name if name == "launch.sh" else "mod/" + name
            target = copy(regular(HERE, name), rel, payload[name])
            if name.endswith(".sh"):
                target.chmod(0o755)
            if name != "launch.sh":
                core[rel] = payload[name]
        (root / "mod/launcher.sha256").write_text(payload["launch.sh"] + "\n", newline="\n")
        for rel, h in rt.items():
            if rel.startswith("runtime/") and rel != "runtime/resolve-game.sh":
                copy(regular(src, rel), rel, h)
                core[rel] = h
        for name in ("hotkey-watch", "scope-guard"):
            (root / "runtime" / name).chmod(0o755)
        copy(regular(src, "runtime/hitandrun"), "runtime/hitandrun", GAME).chmod(0o755)
        copy(icon, "icon.png")
        for rel in (".bpk-owner", "game/assets.sha256"):
            core[rel] = sha(copy(regular(src, rel), rel))
        for rel, h in assets.items():
            path = "game/" + rel
            copy(regular(src, path), path, h)
        core["mod/launcher.sha256"] = sha(root / "mod/launcher.sha256")
        (root / "mod/files.sha256").write_text(
            "".join(f"{h}  {k}\n" for k, h in sorted(core.items())), newline="\n")
        (root / "userdata").mkdir()
        cfg = dict(package="TSCartoon", label="TSCartoon", launch="launch.sh",
                   icon="icon.png", description="Cartoon mod | Start + Select")
        metadata = dict(schema="brickpro-port/1", name="TSCartoon", kind="native-arm64",
                        status="EXPERIMENTAL", required_files=sorted(core) + ["runtime/hitandrun"],
                        protected_paths=["game", "userdata"])
        for file, data in (("config.json", cfg), ("port.json", metadata)):
            (root / file).write_text(json.dumps(data, indent=2) + "\n", newline="\n")
        for name in ("LICENSE", "README.md"):
            copy(regular(HERE, name), "mod/" + name)
        if dst.exists() or dst.is_symlink():
            raise FileExistsError(dst)
        root.rename(dst)
    print(f"Prepared {dst} with {len(assets)} verified assets. Keep this folder private.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Clean, compatible Brick Pro port on this computer")
    parser.add_argument("output", type=Path, help="New output folder, e.g. TSCartoon")
    args = parser.parse_args()
    install(args.source, args.output)
