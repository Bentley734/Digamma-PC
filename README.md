# Digamma PC

Play Game Boy, Game Boy Color, Game Boy Advance, NES, Super Nintendo and Genesis cartridges on the GTA VI phone or in a standalone Windows player. Both share your library, saves and settings. No FruitBasket or RetroArch installation is required.

**[Download v0.1.1 for Windows x64](https://github.com/Bentley734/Digamma-PC/releases/download/v0.1.1/Digamma-PC-v0.1.1-win64.zip)** · [Controls](pc/README.md#controls) · [Build from source](pc/README.md#install-or-update-from-source) · [PS5 guide](PS5.md)

<p align="center">
  <img src="docs/library.png" width="31%" alt="Digamma cartridge library">
  <img src="docs/settings.png" width="31%" alt="Theme, video and sound settings">
  <img src="docs/gameplay.png" width="31%" alt="Atomic Purple with an original video test scene">
</p>

The Atomic Purple preview uses an original 160×144 test scene. No games are included.

## Play in VODKA

The phone mod targets **VODKA 0.7.0** and **GTA VI 1.0.2.1**.

1. Close the game. Extract the ZIP into the folder containing `vodka.exe`. You should see `mods\Digamma.dll` and `mods\Digamma\`.
2. Add your own uncompressed ROMs to the matching folders under `mods\Digamma\roms\`. The ZIP includes emulators for all six systems. Games and firmware are separate.
3. Start VODKA with native mods enabled. Open the in-game phone and select **Digamma** or press **F11** while the phone is open.
4. Pick a system and a cartridge, then release the buttons to play. Hold **F1** for controls, press **Backspace** to return to the library, or press **R** in the library to refresh it.

On a controller, use the **D-pad** for movement and **R1 / RB** for Start. Hold the left stick button to see the controls. Analog stick movement is ignored in menus and games.

## Play on the desktop

Extract the ZIP to a writable folder and run `mods\Digamma\Digamma.exe`. You can use a keyboard or an XInput controller. If you already installed the VODKA mod, use the same copy and close the desktop player before opening Digamma in the game.

## Optional emulator cores

To install SameBoy, mGBA, Mesen, bsnes and Genesis Plus GX, run this command in PowerShell from the folder where you extracted the ZIP. The downloader requires Python 3.10+ and verifies each DLL against the tested build.

```powershell
python .\mods\Digamma\fetch_cores.py --dest .\mods\Digamma\cores
```

**Settings → Cores → Preferred** uses the downloaded core when available. Built-in and preferred cores keep separate saves. See the [Windows guide](pc/README.md#saves) before switching.

Digamma PC builds on [Digamma for PS5](https://github.com/Bentley734/Digamma) and [larp-phone-mod](https://github.com/aaddrruuss/larp-phone-mod). See the [license](LICENSE) and [third-party notices](pc/NOTICE.txt).
