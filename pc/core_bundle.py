"""Prepare the exact Windows core sources with python -m pc.core_bundle.

Only the preparation step accesses the network. Packaging and playing are offline.
"""

import hashlib
import io
from pathlib import Path, PurePosixPath
import urllib.request
import zipfile

from pc.fetch_cores import LIMIT, SHA256


CACHE = Path(__file__).resolve().parents[1] / "build/pc/core-sources"
VENDOR = "vendor/libretro-cores/"
SOURCES = {
    # Libretro mirror, source commit, GitHub ZIP SHA-256, license files.
    "sameboy": ("SameBoy", "90e2899574b7b63c59dce8a7276783426d52a068",
                "edc8782e3f6868f42aeea741e1ed78269ba884e1c86ac820bbc1930552b2b017",
                ("LICENSE",)),
    "mgba": ("mgba", "0756cfb071bf1031b60777cfa02efa360a015c32",
             "51f298b874756b08d9b1f342b197b87c581ec7d5641aecfaf23f4e7aae4a7063",
             ("LICENSE", "src/third-party/inih/LICENSE.txt", "src/third-party/libpng/LICENSE")),
    "mesen": ("Mesen", "db07fcfce64cb09e95b4c61bff39d94c457eeddb",
              "261f94a85df0ac0347b04951bc5fe558f52235f8b771552c738b9357eba0e44a",
              ("LICENSE",)),
    "bsnes": ("bsnes-libretro", "f9344df74b3a6de49996cd4841038443ef595502",
              "445b92458bfb6ffb7676dc6b6b28f7bf7c031cc98e54dbc98e1d848f2610311f",
              ("LICENSE.txt", "GPLv3.txt", "CREDITS.md", "bsnes/gb/LICENSE", "libco/LICENSE")),
    "genesis_plus_gx": ("Genesis-Plus-GX", "51348f65738b0c75f4b8b4488fbc67645e3769af",
                        "d9d66481fd807b5287f7181c329b92efd7f11f1e470e1cf9471731c85ba45e99",
                        ("LICENSE.txt", "core/ntsc/license.txt", "core/sound/tremor/COPYING",
                         "core/sound/minimp3/LICENSE.txt", "libretro/deps/libchdr/LICENSE.txt",
                         "libretro/deps/zstd/LICENSE", "libretro/deps/lzma-19.00/LICENSE")),
}
CI_REV = "f005ea1d11e3f6510ea2075ac74640598a960fe6"
TEMPLATES = {
    "windows-x64-mingw.yml": "f7a40d680a234a970f2508aa9ea45304d2f82ef9d3e3c700664b0786deaf9dd6",
    "windows-cmake-mingw.yml": "14184f0f29995b90c77087f0f7995f7843e47d0e97e5bee7ad609c93042e0389",
}


def checked(path, digest, url=None):
    download = url and not path.exists()
    if download:
        with urllib.request.urlopen(url, timeout=60) as response:
            data = response.read(LIMIT + 1)
    else:
        with path.open("rb") as stream:
            data = stream.read(LIMIT + 1)
    if len(data) > LIMIT or hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Unexpected contents of {path.name}")
    if download:
        path.write_bytes(data)
    return data


def prepare():
    CACHE.mkdir(parents=True, exist_ok=True)
    for repo, rev, digest, _ in SOURCES.values():
        checked(CACHE / f"{repo}-{rev}.zip", digest,
                f"https://codeload.github.com/libretro/{repo}/zip/{rev}")
    for name, digest in TEMPLATES.items():
        checked(CACHE / name, digest, "https://git.libretro.com/api/v4/projects/"
                f"libretro-infrastructure%2Fci-templates/repository/files/{name}/raw?ref={CI_REV}")


def source_zip(archive, root, notices):
    """Preserve upstream build inputs and scripts, omitting unrelated test and app binaries."""
    result = io.BytesIO()
    headers = []
    with zipfile.ZipFile(result, "w") as output:
        for entry in archive.infolist():
            path = PurePosixPath(entry.filename).relative_to(root)
            if (entry.is_dir() or ".github" in path.parts or
                    path.parts[:2] == ("BootROMs", "prebuilt") or
                    path.parts[0] in {"builds", "cinema", "iOS", "HexFiend"} or
                    path.as_posix() == "bsnes/target-bsnes/resource/system/ipl.rom"):
                continue
            if ".." in path.parts or path.suffix.lower() in {".gb", ".gbc", ".gba", ".dll", ".exe", ".dol"}:
                raise ValueError(f"Review core source entry {path}")
            data = archive.read(entry)
            if path.name in {"libretro.h", "retro_inline.h"} or path.as_posix() == "libretro/libretro.c":
                block = data.replace(b"\r", b"").partition(b"*/")[0]
                if b"copyright" in block.lower():
                    headers.append(path.as_posix().encode() + b"\n" + block + b"*/\n")
            item = zipfile.ZipInfo(path.as_posix())
            item.create_system = 3
            item.external_attr = entry.external_attr
            output.writestr(item, data, compress_type=zipfile.ZIP_DEFLATED)
    notices["port-notices.txt"] = b"\n".join(headers)
    return result.getvalue()


def bundle(source, directory):
    """Return only the pinned DLLs and their notices. Add matching sources to the source release."""
    if SOURCES.keys() != SHA256.keys():
        raise ValueError("Every Windows DLL needs a matching source and license")
    files = {}
    for name, digest in SHA256.items():
        filename = f"{name}_libretro.dll"
        files["cores/" + filename] = checked(directory / filename, digest)
    for name, digest in TEMPLATES.items():
        source[VENDOR + name] = checked(CACHE / name, digest)
    for name, (repo, rev, digest, licenses) in SOURCES.items():
        root = f"{repo}-{rev}"
        data = checked(CACHE / (root + ".zip"), digest)
        with zipfile.ZipFile(io.BytesIO(data)) as archive:
            if archive.comment != rev.encode():
                raise ValueError(f"Unexpected source revision for {name}")
            notices = {path: archive.read(f"{root}/{path}") for path in licenses}
            notices["SOURCE.txt"] = (f"https://github.com/libretro/{repo}/tree/{rev}\n"
                                     f"{SHA256[name]}  {name}_libretro.dll\n").encode()
            source[VENDOR + name + ".zip"] = source_zip(archive, root, notices)
            for path, content in notices.items():
                files[f"licenses/libretro/{name}/{path}"] = content
    return files


if __name__ == "__main__":
    prepare()
