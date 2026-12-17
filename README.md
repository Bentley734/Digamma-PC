# <img src="icon.png" alt="" width="46"> Digamma for iFruit

Play your own Game Boy, Game Boy Color, Game Boy Advance, NES, Super Nintendo and Genesis games on the VODKA phone or in the standalone Windows player. Open **Quick Resume** to pick up where you left off.

**[Download v0.5.5 for Windows x64](https://github.com/Bentley734/Digamma-PC/releases/download/v0.5.5/Digamma-PC-v0.5.5-win64.zip)** · [Built-in cores only](https://github.com/Bentley734/Digamma-PC/releases/download/v0.5.5/Digamma-PC-v0.5.5-win64-builtin.zip) · [User guide](pc/README.md) · [Build from source](pc/README.md#build-from-source)

<p>
  <img src="docs/v0.5.5/vice-pink-dark-resume.png" alt="Library and Quick Resume in Vice Pink Dark" width="31%">
  <img src="docs/v0.5.5/golden-hour-dark-settings.png" alt="Menu theme selection in Golden Hour Dark" width="31%">
  <img src="docs/v0.5.5/picker-purple.png" alt="Atomic Purple in the game skin picker" width="31%">
</p>

*Player screenshots with a sample library. Supply your own game files.*

## What's new

Digamma opens directly without a splash screen. One shared `Digamma.dll` can now display tiles for Digamma, Sixify, Netsix and GameShark. Each app installs separately. You can use Digamma on its own.

## Install

1. Close VODKA, GTA VI and the desktop players. Back up your library, saves and custom skins if you're upgrading.
2. Extract the **Windows x64** ZIP to a writable folder outside VODKA. It includes five optional libretro cores in addition to the built-in cores. The smaller download supports the same six systems using the built-in cores.
3. Open PowerShell beside `Install.ps1`. Preview the changes, then install.

   ```powershell
   .\Install.ps1 -WhatIf
   .\Install.ps1
   ```

   The default location is `%LOCALAPPDATA%\VODKA`. For a portable installation add `-VodkaDir 'D:\VODKA'` to each command, using the folder that contains `vodka.exe`. The installer verifies files and backs up anything it replaces. Follow `Restore.txt` in the backup folder to undo an update.
4. Enable **Digamma.dll** in VODKA's native mods. Keep one copy of that shared file directly inside `mods`. Use the current releases of any other iFruit apps you install.
5. Put uncompressed games into `mods\Digamma\roms`, optionally in the `GB`, `GBC`, `GBA`, `NES`, `SNES` or `Genesis` folders. Open **Digamma** on iFruit and press **Y** or **R** to refresh.

**Desktop only** — Extract a Windows ZIP and run `mods\Digamma\Digamma.exe`. To share a library with VODKA, open the installed copy and run only one player at a time.

**Upgrading** — Keep the same core for existing saves and states. If you previously used the built-in cores, choose **Settings → Cores → Built-in** before starting a cartridge. The optional cores use a separate save format.

## Controls

| Action | Controller | Keyboard |
| --- | --- | --- |
| Choose a game | D-pad and A | Arrows and Enter |
| Save or load a state, adjust volume or set fast-forward speed | LT while locked | F2 |
| Fast-forward | Hold R3 | Hold Tab |
| Toggle controller lock | Click both sticks together and release | |
| Return to the library during play | Tap R3 with shortcuts enabled | Backspace |

Open **Settings** to choose among eight themes and 17 game skins. **App icon** can follow the current theme or keep an [independent icon](docs/v0.5.5/icon-picker.png). Add PNGs to `mods\Digamma\skins` to try your own designs.

See the [complete controls, save formats and troubleshooting advice](pc/README.md) for details.

## Credits and source

Based on [Digamma](https://github.com/Bentley734/Digamma) and the [larp-phone-mod](https://github.com/aaddrruuss/larp-phone-mod) renderer derived from ReVIctory. The Windows player and shared phone host are in this repository. The [full source ZIP](https://github.com/Bentley734/Digamma-PC/releases/download/v0.5.5/Digamma-PC-v0.5.5-source.zip) also includes matching optional core sources and locked Rust dependencies.

See [LICENSE](LICENSE) and [third-party notices](pc/NOTICE.txt) for the emulator cores, supplied controller artwork and renderer credits. Optional cores retain their individual licenses. Genesis Plus GX is for noncommercial use.
