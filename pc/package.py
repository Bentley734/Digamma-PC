"""Package a staged, tested PC build for release. Requires Python 3.11+."""

import argparse
import hashlib
import io
import os
from pathlib import Path, PurePosixPath
import subprocess
import sys
import tarfile
from tempfile import TemporaryDirectory
import tomllib
import zipfile


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from pc.vodka.build import BASE, REV
from pc.core_bundle import bundle


VERSION = "v0.5.4"
NAME = f"Digamma-PC-{VERSION}"
# Spotify-PC v0.1.1 is the source of the shared Windows phone renderer.
SHARED = ROOT.parent / "Plexify-PC"
SHARED_REV = "ddea4f1d3876ee62d4bbc70b6dab70a4f3bc9be2"
BUILD = ROOT / "build/pc"
RELEASE = ROOT / "build/release" / VERSION
APP = "mods/Digamma/"
RENDERER = f"larp-phone-mod-{REV}"
NOTICES = (
    "vendor/binjgb/LICENSE", "vendor/binjgb/SOURCE.txt",
    "cores/gba/UPSTREAM.md", "cores/gba/mgba-0.10.5/LICENSE",
    "cores/gba/mgba-0.10.5/res/licenses/blip_buf.txt",
    "cores/gba/mgba-0.10.5/res/licenses/inih.txt",
    "cores/nes/UPSTREAM.md", "cores/nes/upstream/Copying", "cores/nes/upstream/Authors",
    "cores/snes/UPSTREAM.md", "cores/snes/upstream/LICENSE.txt",
    "cores/genesis/UPSTREAM.md", "cores/genesis/vendor/LICENCE.txt",
    "cores/genesis/vendor/libraries/clown68000/LICENCE.txt",
    "cores/genesis/vendor/libraries/clownz80/LICENCE.txt",
    "cores/genesis/vendor/libraries/clowncommon/licence.txt",
)


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def git_archive(repo, revision):
    return subprocess.check_output(["git", "-C", repo, "-c", "core.autocrlf=false",
                                    "archive", "--format=zip", revision])


def git_source(tree):
    files = {}
    with zipfile.ZipFile(io.BytesIO(git_archive(ROOT, tree))) as archive:
        for entry in archive.infolist():
            if entry.is_dir():
                continue
            path = PurePosixPath(entry.filename)
            if (set(path.parts) & {"build", "target", "roms", "saves", "__pycache__"} or
                    path.suffix.lower() in {".dll", ".exe", ".pdb", ".sav", ".srm", ".gb", ".gbc",
                                            ".gba", ".sfc", ".smc", ".nes", ".bin", ".gen", ".rpf"}):
                raise ValueError(f"Unexpected file in source tree: {path}")
            files[entry.filename] = archive.read(entry)
    for name in ("build_pc.py", "icon.png", "theme_art.py", "pc/package.py", "pc/core_bundle.py",
                 "pc/fetch_cores.py", "pc/vodka/phone.patch", "pc/vodka/player.rs", "pc/vodka/tile.rs",
                 "pc/vodka/splash.jpeg"):
        if name not in files:
            raise ValueError(f"Stage {name} before packaging")
    return files


def runtime(source, shared_dll):
    # Never recurse through the output directory. It may contain a user's saves,
    # firmware, downloaded cores and library alongside the freshly built files.
    files = {}
    for name in ("Digamma.dll", "Digamma/Digamma.exe", "Digamma/Player.dll"):
        data = (shared_dll if name == "Digamma.dll" else BUILD / name).read_bytes()
        for path in (str(ROOT), ROOT.as_posix(), str(Path.home()), Path.home().as_posix()):
            if path.encode() in data or path.encode("utf-16le") in data:
                raise ValueError(f"Local build path in {name}. Rebuild with path remapping.")
        files["mods/" + name] = data
    for name in ("LICENSE", "NOTICE.txt", "README.md"):
        data = (BUILD / "Digamma" / name).read_bytes()
        original = source[name if name == "LICENSE" else "pc/" + name]
        if data.replace(b"\r\n", b"\n") != original.replace(b"\r\n", b"\n"):
            raise ValueError(f"Rebuild before packaging the updated {name}")
        files[APP + name] = data
    files[APP + "fetch_cores.py"] = source["pc/fetch_cores.py"]
    # User replacements can share a bundled skin's filename. Ship the indexed artwork.
    bundled = PurePosixPath("pc/skins")
    skins = [p for p in map(PurePosixPath, source) if p.parent == bundled and p.suffix.lower() == ".png"]
    if len(skins) != 9:
        raise ValueError("Stage all nine bundled PNGs in pc/skins before packaging")
    for skin in skins:
        files[APP + "skins/" + skin.name] = source[skin.as_posix()]
    for name in ("cores", "saves", "system", "roms/GB", "roms/GBC", "roms/GBA",
                 "roms/NES", "roms/SNES", "roms/Genesis"):
        files[APP + name + "/"] = b""
    for name in NOTICES:
        files[APP + "licenses/" + name] = source[name]
    for name in ("README.md", "LICENSE", "icon.png", "pc/README.md", "pc/NOTICE.txt"):
        files[name] = source[name]
    files.update({k: data for k, data in source.items() if k.startswith(f"docs/{VERSION}/")})
    files["Install.ps1"] = source["pc/install_release.ps1"]
    return files


def manifest(files):
    lines = (f"{sha256(data)}  {name}\n" for name, data in sorted(files.items())
             if name.startswith("mods/") and not name.endswith("/"))
    return files | {"Digamma-files.sha256": "".join(lines).encode("utf-8")}


def renderer(source, files):
    # Include the original renderer alongside the tracked adaptation patch.
    upstream = git_archive(BASE, REV)
    source[f"vendor/{RENDERER}.zip"] = upstream
    with zipfile.ZipFile(io.BytesIO(upstream)) as archive:
        if REV.encode() not in files[APP + "NOTICE.txt"]:
            raise ValueError("Update NOTICE.txt to identify the pinned renderer")
        files[APP + "licenses/larp-phone-mod/LICENSE"] = archive.read("LICENSE")
    # Only include version-controlled files from the pinned shared host.
    with zipfile.ZipFile(io.BytesIO(git_archive(SHARED, SHARED_REV))) as archive:
        for name in archive.namelist():
            if name.endswith("/"):
                continue
            if name.startswith("paired/") or name in ("LICENSE", "NOTICE.txt", "docs/pc-splashes.png"):
                source["Plexify-PC/" + name] = archive.read(name)
        lock = tomllib.loads(archive.read("paired/Cargo.lock").decode())

    # Only include the exact published source crates in the renderer lockfile.
    # Neither Cargo's working tree nor its private configuration is copied.
    homes = [ROOT / "build/cargo", Path(os.getenv("CARGO_HOME", Path.home() / ".cargo"))]
    for package in lock["package"]:
        if "source" not in package:
            continue
        key = f"{package['name']}-{package['version']}"
        cache = (path for home in homes for path in (home / "registry/cache").glob(f"*/{key}.crate"))
        path = next(cache, None)
        if not path or sha256(data := path.read_bytes()) != package["checksum"]:
            raise ValueError(f"Missing or mismatched Cargo archive for {key}")
        source[f"vendor/phone-crates/{key}.crate"] = data
        with tarfile.open(fileobj=io.BytesIO(data), mode="r:gz") as crate:
            found = False
            for member in crate:
                name = PurePosixPath(member.name)
                if (member.isfile() and name.parent == PurePosixPath(key) and
                        name.name.lower().startswith(("license", "licence", "notice", "copying"))):
                    files[APP + "licenses/rust/" + member.name] = crate.extractfile(member).read()
                    found = True
            if not found:
                raise ValueError(f"Review license files for {key}")


def write_zip(target, entries, prefix=""):
    # A fixed timestamp and entry order make repeat runs byte-identical.
    with zipfile.ZipFile(target, "w") as archive:
        for name, data in sorted(entries.items()):
            entry = zipfile.ZipInfo(prefix + name)
            entry.create_system = 3
            entry.external_attr = (0o40755 << 16) | 0x10 if name.endswith("/") else 0o100644 << 16
            archive.writestr(entry, data, compress_type=zipfile.ZIP_DEFLATED)
    return f"{sha256(target.read_bytes())}  {target.name}\n"


def package(source, shared_dll):
    files = runtime(source, shared_dll)
    renderer(source, files)
    # The independently usable cores and their licenses are the only difference
    # between the two player ZIPs. No directory scanning or nightly downloads.
    extras = bundle(source, BUILD / "Digamma/cores")
    complete = files | {APP + name: data for name, data in extras.items()}
    RELEASE.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=RELEASE) as scratch:
        output = Path(scratch)
        checksums = write_zip(output / f"{NAME}-win64.zip", manifest(complete))
        checksums += write_zip(output / f"{NAME}-win64-builtin.zip", manifest(files))
        checksums += write_zip(output / f"{NAME}-source.zip", source, NAME + "/")
        (output / "SHA256SUMS.txt").write_text(checksums, encoding="ascii", newline="\n")
        for item in output.iterdir():
            item.replace(RELEASE / item.name)
    print(checksums, end="")


if __name__ == "__main__":
    # Use the staged tree so unrelated untracked files cannot enter a release.
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--shared-dll", type=Path, default=SHARED / "paired/build/Digamma.dll",
                        help="Tested shared phone host built from Spotify-PC v0.1.1")
    args = parser.parse_args()
    subprocess.run(["git", "diff", "--quiet", "--", "pc", "README.md", f"docs/{VERSION}"],
                   cwd=ROOT, check=True)
    tree = subprocess.check_output(["git", "write-tree"], cwd=ROOT, text=True).strip()
    package(git_source(tree), args.shared_dll)
