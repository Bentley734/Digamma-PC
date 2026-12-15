<img align="right" width="80" height="80" alt="Digamma palm icon" src="icon.png">

# Digamma PC

Play Game Boy, Game Boy Color, Game Boy Advance, NES, Super Nintendo and Genesis cartridges on the GTA VI phone or in a standalone Windows player. Both share your library, saves and settings. No FruitBasket or RetroArch installation is required.

**[Download v0.5.3 for Windows x64 with all five cores](https://github.com/Bentley734/Digamma-PC/releases/download/v0.5.3/Digamma-PC-v0.5.3-win64.zip)** · [Built-in only](https://github.com/Bentley734/Digamma-PC/releases/download/v0.5.3/Digamma-PC-v0.5.3-win64-builtin.zip) · [Controls](pc/README.md#controls) · [Build from source](pc/README.md#install-or-update-from-source) · [PS5 guide](PS5.md)

| Quick Resume | Game tools | Skin picker | Rayquaza SP |
| :---: | :---: | :---: | :---: |
| ![Vice Pink Dark library with Quick Resume](docs/v0.5.2/quick-resume.png) | ![Game tools with save previews, volume and speed](docs/v0.5.0/game-tools.png) | ![Atomic Purple in the skin picker](docs/v0.5.0/atomic-purple.png) | ![Driving demo inside the SP display](docs/v0.5.0/rayquaza-fit.png) |

*Captured in the Windows player with sample library and save data.*

## Pick up where you left off

When you have a game to continue, **Quick Resume** appears at the top of the library. After restarting, press **A** or **Enter** to pick up where you left off. Digamma takes a checkpoint about every 30 seconds and when you leave play. Each cartridge also has three manual save slots with previews.

Tap **LT** while the controller is locked or press **F2** to open [Game tools](pc/README.md#game-tools). Save with **X**, load with **A**, or change emulator volume in 5% steps. Hold **R3** or **Tab** to fast-forward at 2×, 4× or 8×. **RT / R2** stays with GTA VI.

Turn on **[Settings → GTA sticks](docs/v0.5.0/gta-sticks.png)** to walk and look around in GTA VI while playing a cartridge. The D-pad and buttons stay with Digamma.

## Menu styles

Open **[Settings → Menu style](docs/v0.5.0/menu-styles.png)** to switch between the eight styles. Use the D-pad or arrow keys to preview each one. Your choice saves automatically. The default is iPhone.

<details>
<summary>See all eight menu styles</summary>

| Golden Hour | Golden Hour Dark | Vice Pink | Vice Pink Dark |
| :---: | :---: | :---: | :---: |
| ![Lavender and gold sky](docs/golden-hour.png) | ![Moonlit palms and amber selection](docs/golden-hour-dark.png) | ![Pink sky and palm silhouettes](docs/vice-pink.png) | ![Plum sky and bright pink selection](docs/vice-pink-dark.png) |

| iPhone | iPhone Dark | Liquid Glass | Liquid Glass Dark |
| :---: | :---: | :---: | :---: |
| ![Light grouped library](docs/library.png) | ![Dark grouped library](docs/iphone-dark.png) | ![Blue and teal glass library](docs/liquid-glass.png) | ![Midnight glass library](docs/liquid-glass-dark.png) |

</details>

## Gameplay skins

Drop a PNG into **`mods\Digamma\skins`** and open **Settings → Game skin**. Digamma checks for new files while Settings is open. Use left or right to preview them, or press **R** or **Y** to refresh immediately. Your choice saves by filename across systems and menu styles.

![Atomic Pink, Atomic Purple and Pokémon Yellow in the skin picker](docs/skin-settings.png)

The Windows download has 17 choices. **Atomic Pink** is the original translucent skin, still in its old slot. **Atomic Purple** is a new PNG. The [nine removable skins](docs/drop-in-skins.png) also include GB Horror, GBC Berry, GBC Crystal, GBC Dandelion, GBC Grape, GBC Kiwi, Pocket White and Pokémon Yellow.

![Pikachu, Bulbasaur, Charmander and Squirtle gameplay skins](docs/game-skins.png)

**Rayquaza SP** has its own screen inside the green clamshell. With **Scale → Fit**, GBA games fill the 3:2 display. Game Boy and Game Boy Color games keep their original proportions with black bars on the sides.

![Rayquaza SP showing GBA, Game Boy and the skin picker, from left to right](docs/rayquaza-sp.png)

The [skin picker](docs/skin-picker.png) also includes Pocket Black and Plain. Plain centers gameplay on the full screen. See the [PNG layout guide](pc/README.md#adding-png-skins) for supported designs. The previews use an original test scene. No games are included.

## Play in VODKA

The phone mod targets **VODKA 0.7.0–0.7.3** and **GTA VI 1.0.2.1**.

1. Close the game. Extract the ZIP into the folder containing `vodka.exe`. You should see `mods\Digamma.dll` and `mods\Digamma\`.
2. Add your own uncompressed ROMs to the matching folders under `mods\Digamma\roms\`. The ZIP includes emulators for all six systems. Games and firmware are separate.
3. Start VODKA with native mods enabled. Open the in-game phone, highlight **Digamma** and confirm the selection. Only the phone icon launches the in-game app.
4. Pick a system and a cartridge, then release the buttons to play. Hold **F1** for controls, press **Backspace** to return to the library, or press **R** in the library to refresh it.

On a controller, use the **D-pad** for movement. In a game list, press **B** to return to the system list. Release it and press again to close Digamma.

**Games start with the controller locked to the emulator.** Use **Start / Menu** for Start and **Select / View** for Select (Mode on Genesis). **LB / RB** are L and R on GBA and SNES. B stays in the game. The lock filters button presses and D-pad movement to keep the phone from beeping or vibrating.

**GTA sticks** defaults to **Off**. With it **On**, the left stick moves your character and the right stick controls the camera in GTA VI. The [lock message](docs/pad-sticks.png) shows when the setting is active. The emulator ignores both sticks in either mode.

**RT / R2** stays with GTA VI, even with GTA sticks off. Hold **R3** (click the right stick) or **Tab** to fast-forward. Release for normal speed. Tap **LT** while locked or press **F2** for Game tools.

Click **L3 + R3** together and release both to toggle controller shortcuts. With shortcuts on, **RB** also sends Start and **LT** takes over R (Y on Genesis). Tap **R3** to go back or hold **L3** for controls. Press **LT** while holding **L3** to toggle sound.

## Play on the desktop

Extract the ZIP to a writable folder and run `mods\Digamma\Digamma.exe`. You can use a keyboard or an XInput controller. If you already installed the VODKA mod, use the same copy and close the desktop player before opening Digamma in the game.

## Emulator cores

The main Windows ZIP includes **SameBoy** for GB and GBC, **mGBA** for GBA, **Mesen** for NES, **bsnes** for SNES and **Genesis Plus GX** for Genesis. New installations use **Settings → Cores → Preferred** by default. Extract once and play offline with your own games. No Python or separate core downloads are needed.

**Keeping older saves?** If you previously played with built-in cores, choose **Settings → Cores → Built-in** before loading your game. The two backends use separate [saves and states](pc/README.md#saves).

Both downloads include built-in emulators for all six systems. The five additional cores are independent DLLs with [individual terms](pc/NOTICE.txt). Genesis Plus GX is for noncommercial use only.

Digamma PC builds on [Digamma for PS5](https://github.com/Bentley734/Digamma) and [larp-phone-mod](https://github.com/aaddrruuss/larp-phone-mod). See the [license](LICENSE) and [third-party notices](pc/NOTICE.txt).
