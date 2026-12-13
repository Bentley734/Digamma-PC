# Digamma PC

Play Game Boy, Game Boy Color, Game Boy Advance, NES, Super Nintendo and Genesis cartridges on the GTA VI phone or in a standalone Windows player. Both share your library, saves and settings. No FruitBasket or RetroArch installation is required.

**[Download v0.4.2 for Windows x64](https://github.com/Bentley734/Digamma-PC/releases/download/v0.4.2/Digamma-PC-v0.4.2-win64.zip)** · [Controls](pc/README.md#controls) · [Build from source](pc/README.md#install-or-update-from-source) · [PS5 guide](PS5.md)

| Golden Hour | Vice Pink |
| :---: | :---: |
| ![Golden Hour library with a lavender and gold sky](docs/golden-hour.png) | ![Vice Pink library with a pink sky and palm silhouettes](docs/vice-pink.png) |

| iPhone | iPhone Dark | Liquid Glass | Liquid Glass Dark |
| :---: | :---: | :---: | :---: |
| ![Light grouped library](docs/library.png) | ![Dark grouped library](docs/iphone-dark.png) | ![Blue and teal glass library](docs/liquid-glass.png) | ![Midnight glass library](docs/liquid-glass-dark.png) |

Open **Settings → Menu style** to switch between the six looks. Use the D-pad or arrow keys to preview each one. Your choice saves automatically. The default is iPhone.

## Gameplay skins

Drop a PNG into **`mods\Digamma\skins`** and open **Settings → Game skin**. Digamma checks for new files while Settings is open. Use left or right to preview them, or press **R** or **Y** to refresh immediately. Your choice saves by filename across systems and menu styles.

![Atomic Pink, Atomic Purple and Pokémon Yellow in the skin picker](docs/skin-settings.png)

The Windows download has 17 choices. **Atomic Pink** is the original translucent skin, still in its old slot. **Atomic Purple** is a new PNG. The [nine removable skins](docs/drop-in-skins.png) also include GB Horror, GBC Berry, GBC Crystal, GBC Dandelion, GBC Grape, GBC Kiwi, Pocket White and Pokémon Yellow.

![Pikachu, Bulbasaur, Charmander and Squirtle gameplay skins](docs/game-skins.png)

**Rayquaza SP** has its own screen inside the green clamshell. With **Scale → Fit**, GBA games fill the 3:2 display. Game Boy and Game Boy Color games keep their original proportions with black bars on the sides.

![Rayquaza SP showing GBA, Game Boy and the skin picker, from left to right](docs/rayquaza-sp.png)

The [skin picker](docs/skin-picker.png) also includes Pocket Black and Plain. Plain centers gameplay on the full screen. See the [PNG layout guide](pc/README.md#adding-png-skins) for supported designs. The previews use an original test scene. No games are included.

## Play in VODKA

The phone mod targets **VODKA 0.7.0** and **GTA VI 1.0.2.1**.

1. Close the game. Extract the ZIP into the folder containing `vodka.exe`. You should see `mods\Digamma.dll` and `mods\Digamma\`.
2. Add your own uncompressed ROMs to the matching folders under `mods\Digamma\roms\`. The ZIP includes emulators for all six systems. Games and firmware are separate.
3. Start VODKA with native mods enabled. Open the in-game phone and select **Digamma** or press **F11** while the phone is open.
4. Pick a system and a cartridge, then release the buttons to play. Hold **F1** for controls, press **Backspace** to return to the library, or press **R** in the library to refresh it.

On a controller, use the **D-pad** for movement. In a game list, press **B** to return to the system list. Release it and press again to close Digamma.

**Games start with the controller locked to the emulator.** Use **Start / Menu** for Start and **Select / View** for Select (Mode on Genesis). **LB / RB** are L and R on GBA and SNES. B stays in the game. Analog stick movement is ignored.

Click **L3 + R3** together and release both to restore the [shortcut profile](docs/pad-mode.png). **RB** also sends Start and **RT** takes over R. Tap **R3** to go back, hold **L3** for controls or press **LT** to toggle sound. Click both sticks together again to lock.

## Play on the desktop

Extract the ZIP to a writable folder and run `mods\Digamma\Digamma.exe`. You can use a keyboard or an XInput controller. If you already installed the VODKA mod, use the same copy and close the desktop player before opening Digamma in the game.

## Optional emulator cores

To install SameBoy, mGBA, Mesen, bsnes and Genesis Plus GX, run this command in PowerShell from the folder where you extracted the ZIP. The downloader requires Python 3.10+ and verifies each DLL against the tested build.

```powershell
python .\mods\Digamma\fetch_cores.py --dest .\mods\Digamma\cores
```

**Settings → Cores → Preferred** uses the downloaded core when available. Built-in and preferred cores keep separate saves. See the [Windows guide](pc/README.md#saves) before switching.

Digamma PC builds on [Digamma for PS5](https://github.com/Bentley734/Digamma) and [larp-phone-mod](https://github.com/aaddrruuss/larp-phone-mod). See the [license](LICENSE) and [third-party notices](pc/NOTICE.txt).
