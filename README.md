<img align="right" width="80" height="80" alt="Digamma palm icon" src="icon.png">

# Digamma PC

Play Game Boy, Game Boy Color, Game Boy Advance, NES, Super Nintendo and Genesis cartridges on the GTA VI phone or in a standalone Windows player. Both share your library, saves and settings. No FruitBasket or RetroArch installation is required.

**[Download v0.5.4 for Windows x64 with all five cores](https://github.com/Bentley734/Digamma-PC/releases/download/v0.5.4/Digamma-PC-v0.5.4-win64.zip)** · [Built-in only](https://github.com/Bentley734/Digamma-PC/releases/download/v0.5.4/Digamma-PC-v0.5.4-win64-builtin.zip) · [Installation](#play-in-vodka) · [Controls](pc/README.md#controls) · [Build from source](pc/README.md#install-or-update-from-source) · [PS5 guide](https://github.com/Bentley734/Digamma)

![Quick Resume, menu styles, a pinned Liquid Glass Dark icon and the Atomic Pink skin](docs/v0.5.4/phone.png)

*Windows player screenshots with sample cartridges and settings. The third screen shows a Liquid Glass Dark icon paired with a Golden Hour Dark menu.*

**New in v0.5.4** — Pick a favorite iFruit icon or let it follow the menu. All eight menu styles now have matching one-second splash screens. Game audio starts at **50%** on a fresh installation and keeps your saved volume on update.

## Pick up where you left off

When you have a game to continue, **Quick Resume** appears at the top of the library. After restarting, press **A** or **Enter** to pick up where you left off. Digamma takes a checkpoint about every 30 seconds and when you leave play. Each cartridge also has three manual save slots with previews.

Tap **LT** while the controller is locked or press **F2** to open [Game tools](pc/README.md#game-tools). Save with **X**, load with **A**, or change emulator volume in 5% steps. Hold **R3** or **Tab** to fast-forward at 2×, 4× or 8×. **RT / R2** stays with GTA VI.

Turn on **Settings → GTA sticks** to walk and look around in GTA VI while playing a cartridge. The D-pad and buttons stay with Digamma.

## Menu styles

Open **Settings → Menu style** and press left or right on the D-pad or keyboard. Your choice saves automatically. The default is **iPhone**. The splash screen always follows the menu style.

In **Settings → App icon**, choose the link symbol for **Match theme** or highlight one of the eight icons to keep it when the menu changes. The ring shows your selection. Close and reopen the phone if iFruit still shows the previous design.

![Eight Digamma home screen icons in the light and dark versions of iPhone, Liquid Glass, Golden Hour and Vice Pink](docs/v0.5.4/pc-digamma-icons.png)

<details>
<summary>See the icon picker and splash screen in all eight styles</summary>

![Match theme on iPhone and Liquid Glass Dark pinned across the other menu styles](docs/v0.5.4/icon-picker.png)

![Digamma’s eight launch screens](docs/v0.5.4/pc-splashes.png)

</details>

## Gameplay skins

Drop a PNG into **`mods\Digamma\skins`** and open **Settings → Game skin**. Digamma checks for new files while Settings is open. Use left or right to preview them, or press **R** or **Y** to refresh immediately. Your choice saves by filename across systems and menu styles.

The Windows download has 17 choices. **Atomic Pink** is the original translucent skin, still in its old slot. **Atomic Purple** is a separate PNG. The [nine removable skins](https://github.com/Bentley734/Digamma-PC/blob/v0.5.4/docs/drop-in-skins.png) also include GB Horror, GBC Berry, GBC Crystal, GBC Dandelion, GBC Grape, GBC Kiwi, Pocket White and Pokémon Yellow.

![An original driving scene in Atomic Purple, Rayquaza SP, Pocket White and Pokémon Yellow](docs/v0.5.4/gameplay.png)

**Rayquaza SP** has its own screen inside the green clamshell. With **Scale → Fit**, GBA games fill the 3:2 display. Game Boy and Game Boy Color games keep their original proportions with black bars on the sides.

The [skin picker](docs/v0.5.4/phone.png) also includes Pocket Black and Plain. Plain centers gameplay on the full screen. See the [PNG layout guide](pc/README.md#adding-png-skins) for supported designs. The previews use an original test scene. No games are included.

## Play in VODKA

The phone mod targets **VODKA 0.7.0–0.7.3** and **GTA VI 1.0.2.1**. Digamma, [Spotify v0.1.1](https://github.com/Bentley734/Spotify-PC/releases/tag/v0.1.1) and [Plex v0.1.2](https://github.com/Bentley734/Plex-PC/releases/tag/v0.1.2) use the same `mods\Digamma.dll`. Install only the apps you want. Each has its own player and appearance settings.

1. Close GTA VI, VODKA and the desktop players. Download either **Windows x64** ZIP above and extract it to a folder outside VODKA.
2. Open PowerShell in the extracted folder and run `.\Install.ps1` for `%LOCALAPPDATA%\VODKA`. For a portable copy, run `.\Install.ps1 -VodkaDir 'D:\VODKA'` with your folder containing `vodka.exe`. Add `-WhatIf` to preview the changes. See the [manual installation and update guide](pc/README.md#install-or-update-in-vodka) if you prefer to copy the files.
3. Add your own uncompressed ROMs to the [matching folders](pc/README.md#library) under `mods\Digamma\roms\`. Games and firmware are separate.
4. Enable **Digamma.dll** in VODKA's native mods. Open the in-game phone, highlight **Digamma** and confirm the selection. Only the phone icon launches the in-game app.
5. Pick a system and a cartridge, then release the buttons to play. Hold **F1** for controls, press **Backspace** to return to the library, or press **R** in the library to refresh it.

Spotify can keep playing while you use Digamma. Adjust **Settings → Volume** to balance the game with your music. Starting a Plex video pauses Spotify and leaving video playback resumes the track if Plex paused it.

On a controller, use the **D-pad** for movement. In a game list, press **B** to return to the system list. Release it and press again to close Digamma.

**Games start with the controller locked to the emulator.** Use **Start / Menu** for Start and **Select / View** for Select (Mode on Genesis). **LB / RB** are L and R on GBA and SNES. B stays in the game. The lock filters button presses and D-pad movement to keep the phone from beeping or vibrating.

**GTA sticks** defaults to **Off**. With it **On**, the left stick moves your character and the right stick controls the camera in GTA VI. The [lock message](https://github.com/Bentley734/Digamma-PC/blob/v0.5.4/docs/pad-sticks.png) shows when the setting is active. The emulator ignores both sticks in either mode.

**RT / R2** stays with GTA VI, even with GTA sticks off. Hold **R3** (click the right stick) or **Tab** to fast-forward. Release for normal speed. Tap **LT** while locked or press **F2** for Game tools.

Click **L3 + R3** together and release both to toggle controller shortcuts. With shortcuts on, **RB** also sends Start and **LT** takes over R (Y on Genesis). Tap **R3** to go back or hold **L3** for controls. Press **LT** while holding **L3** to toggle sound.

## Play on the desktop

Extract the ZIP to a writable folder and run `mods\Digamma\Digamma.exe`. You can use a keyboard or an XInput controller. If you already installed the VODKA mod, use the same copy and close the desktop player before opening Digamma in the game.

## Emulator cores

The main Windows ZIP includes **SameBoy** for GB and GBC, **mGBA** for GBA, **Mesen** for NES, **bsnes** for SNES and **Genesis Plus GX** for Genesis. New installations use **Settings → Cores → Preferred** by default. Extract once and play offline with your own games. No Python or separate core downloads are needed.

**Keeping older saves?** If you previously played with built-in cores, choose **Settings → Cores → Built-in** before loading your game. The two backends use separate [saves and states](pc/README.md#saves).

Both downloads include built-in emulators for all six systems. The five additional cores are independent DLLs with [individual terms](pc/NOTICE.txt). Genesis Plus GX is for noncommercial use only.

Digamma PC builds on [Digamma for PS5](https://github.com/Bentley734/Digamma) and [larp-phone-mod](https://github.com/aaddrruuss/larp-phone-mod). See the [license](LICENSE) and [third-party notices](pc/NOTICE.txt).
