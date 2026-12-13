"""Build the shared native phone player, desktop preview and VODKA adapter."""

from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from PIL import Image

from build_pc import ROOT, OUTPUT, run

DATA = OUTPUT / "Digamma"
PHONE = (864, 1536)


def resources(builder):
    assets = OUTPUT / "assets"
    assets.mkdir(exist_ok=True)
    # Keep the RetroArch artwork from Digamma 0.3.3 for both Windows icons.
    with Image.open(ROOT / "pc/retroarch.webp") as icon:
        icon = icon.convert("RGBA")
        icon.save(assets / "app.ico", sizes=[(16, 16), (32, 32), (48, 48), (256, 256)])
        (assets / "icon.rgba").write_bytes(icon.resize((256, 256), Image.Resampling.LANCZOS).tobytes())

    def resource(name, entries):
        rc = assets / (name + ".rc")
        obj = assets / (name + ".o")
        rc.write_text("".join(f'{key} "{(assets / file).as_posix()}"\n' for key, file in entries))
        run(builder.bin / "llvm-windres.exe", "-i", rc, "-o", obj, "-O", "coff")
        return obj

    skins = []
    for i, name in enumerate(("pocket-black", "atomic-purple")):
        # Same bottom-aligned glass crop as theme_art.py. Use the original
        # PNG directly, one Lanczos pass to the actual phone render target.
        with Image.open(ROOT / "assets" / (name + ".png")) as image:
            h = round(image.width * PHONE[1] / PHONE[0])
            if h > image.height or image.width < PHONE[0]:
                raise ValueError(f"Skin too small: {name}")
            image = image.crop((0, image.height - h, image.width, image.height))
            skin = image.convert("RGBA").resize(PHONE, Image.Resampling.LANCZOS)
            (assets / (name + ".bgra")).write_bytes(skin.tobytes("raw", "BGRA"))
            skins.append((f"{10 + i} RCDATA", name + ".bgra"))
    return resource("art", skins), resource("icon", [("1 ICON", "app.ico")])


def player(builder, test=False):
    DATA.mkdir(exist_ok=True)
    for folder in ("cores", "system", "saves", "roms/GB", "roms/GBC", "roms/GBA",
                   "roms/NES", "roms/SNES", "roms/Genesis"):
        (DATA / folder).mkdir(parents=True, exist_ok=True)
    art, icon = resources(builder)
    flags = ("-Wall", "-Wextra", "-Werror")
    parts = [builder.compile(f"pc/{source}.c", flags) for source in ("view", "retro", "sound")]
    parts.extend([art, builder.cores()])
    libs = ["-lgdi32", "-lwinmm", "-lxinput1_4"]
    if test:
        out = OUTPUT / "tests"
        with TemporaryDirectory(dir=out) as scratch:
            tmp = Path(scratch)
            shutil.copytree(out / "roms", tmp / "roms")
            shutil.copytree(DATA / "cores", tmp / "cores")
            exe = builder.link(tmp / "player_test.exe", [builder.compile("pc/player_test.c"), *parts], libs)
            subprocess.run([exe, out], cwd=ROOT, check=True, timeout=60)
        menus = [f"{style}-{screen}" for style in ("iphone", "android", "glass", "vaporwave")
                 for screen in ("home", "settings", "shelf", "resume", "pause")]
        for name in (*menus, "home", "library", "settings", "help", "pocket-black", "atomic-purple",
                     "resume", "shelf", "empty", "cores", "purple", "pad-help", "notice", "theme-preview"):
            frame = (out / (name + ".bgra")).read_bytes()
            if name in ("pocket-black", "atomic-purple"):
                artwork = (OUTPUT / "assets" / (name + ".bgra")).read_bytes()
                start = 778 * PHONE[0] * 4
                if frame[start:] != artwork[start:]:
                    raise ValueError(f"Bezel differs from native-resolution artwork: {name}")
            Image.frombytes("RGB", PHONE, frame, "raw", "BGRX").save(out / (name + ".png"))
        mod = OUTPUT / "Digamma.dll"
        if mod.is_file():
            smoke = builder.link(out / "vodka-smoke.exe", [builder.compile("pc/vodka/smoke.c", flags)],
                                 ["-ld3d12", "-ldxguid", "-lxinput1_4"])
            subprocess.run([smoke, mod], cwd=ROOT, check=True, timeout=30)
        return
    imports = OUTPUT / "libplayer.a"
    builder.link(DATA / "Player.dll", [builder.compile("pc/player.c", flags), *parts],
                 ["-shared", f"-Wl,--out-implib,{imports}", *libs])
    builder.link(DATA / "Digamma.exe", [builder.compile("pc/desktop.c", flags), icon, imports],
                 ["-mwindows", "-lgdi32", "-lwinmm"])
    shutil.copyfile(ROOT / "LICENSE", DATA / "LICENSE")
    for name in ("README.md", "NOTICE.txt"):
        if (ROOT / "pc" / name).exists():
            shutil.copyfile(ROOT / "pc" / name, DATA / name)
    print(f"Built desktop player in {DATA}")


def build(builder):
    from pc.vodka.build import vodka
    player(builder)
    vodka()
