# pico-contra

**pico-contra** is an emulator of the arcade game **Contra** (Konami, 1987), known in Europe as **Gryzor**, for RP2350-based microcontroller boards, with video and audio over HDMI. Besides HDMI, LCD screens are supported, starting with the [Fruit Jam Touch Deck](#fruit-jam-touch-deck) and the [PicoPocket handhelds](#picopocket-and-picopocket-royale). It emulates the original board: the HD6309 main CPU with its banked program ROM, the two Konami 007121 video controllers with their tile layers and sprites, the 007452 multiplier and divider, and the sound board, a 6809 with a Yamaha YM2151 in stereo. The emulation is based on the contra driver of [MAME](https://www.mamedev.org/), MAME's 007121 and 007452 devices, MAME's 6809 and HD6309 CPU cores, and MAME's YM2151 emulation.

It runs on the [Adafruit Fruit Jam](https://www.adafruit.com/product/6200), the [Pimoroni Pico Plus 2](https://shop.pimoroni.com/products/pimoroni-pico-plus-2?variant=42092668289107) or a Raspberry Pi Pico 2 with the Adafruit DVI breakout, the [Murmulator M2](https://murmulator.ru), the [Adafruit Feather RP2350 with HSTX Port](https://www.adafruit.com/product/6130), the [Olimex RP2040-PICO-PC](https://www.olimex.com/Products/MicroPython/PICO/RP2040-PICO-PC/) with a Pimoroni Pico Plus 2 or a Raspberry Pi Pico 2, the [Pico Computer 3](https://github.com/UKTailwind/Pico-Computer-3), and the [PCB for the Waveshare RP2350-PiZero](https://github.com/PicoPlus-devel/pico-infonesPlus#pcb-with-waveshare-rp2350-pizero); see [Supported hardware](#supported-hardware). PSRAM is optional: on a board without it, the game runs from the board's flash memory; see [Boards without PSRAM](#boards-without-psram).

The Adafruit Fruit Jam can also be used with the [Fruit Jam Touch Deck 2.8"](https://www.adafruit.com/product/6562) display instead of a monitor; see [Fruit Jam Touch Deck](#fruit-jam-touch-deck). The [PicoPocket and PicoPocket Royale](#picopocket-and-picopocket-royale) handhelds, with a Raspberry Pi Pico 2, run it with their own display, buttons and speaker.

It uses the same menu, display, audio and controller framework as this family of emulators:

- NES: [pico-infonesPlus](https://github.com/PicoPlus-devel/pico-infonesPlus)
- Super Nintendo: [pico-snesPlus](https://github.com/PicoPlus-devel/pico-snesPlus)
- Sega Master System / Game Gear: [pico-smsplus](https://github.com/PicoPlus-devel/pico-smsplus)
- Game Boy / Game Boy Color: [pico-peanutGB](https://github.com/PicoPlus-devel/pico-peanutGB)
- Sega Mega Drive / Genesis: [pico-genesisPlus](https://github.com/PicoPlus-devel/pico-genesisPlus)
- OutRun: [pico-outrun](https://github.com/PicoPlus-devel/pico-outrun)
- 1943 and 1943 Kai: [pico-1943](https://github.com/PicoPlus-devel/pico-1943)
- Salamander and Lifeforce: [pico-salamander](https://github.com/PicoPlus-devel/pico-salamander)
- Double Dragon and Double Dragon II: [pico-ddragon](https://github.com/PicoPlus-devel/pico-ddragon)
- Phoenix: [pico-phoenix](https://github.com/PicoPlus-devel/pico-phoenix)
- Moon Cresta: [pico-mooncresta](https://github.com/PicoPlus-devel/pico-mooncresta)
- Pac-Man, Galaga, 1942 and other games: [pico-galagino](https://github.com/PicoPlus-devel/pico-galagino)

**The ROM set is not included and must be supplied by the user.** It is copyright Konami and is not distributed with this project.

**updateAll can download the ROM set.** updateAll, the ROM set installer included in every release as `updateAll.exe` (Windows; a Python version for Linux and macOS is available in pico-bootLoader), downloads the set from a third-party database when it is not at hand and installs it on the SD card. The user remains responsible for holding the rights to the set. See [Game data](#game-data).

The emulator can also be started from [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader), where it appears in the Arcade category.

***

## Getting started

1. **Flash the emulator.** Download the `.uf2` for your board from the [Releases](https://github.com/PicoPlus-devel/pico-contra/releases) page; the possible configurations are listed under [Supported hardware](#supported-hardware), with the file name for each board and a link to the wiring instructions. Hold BOOTSEL, connect the board over USB, and copy the `.uf2` onto the `RP2350` drive that appears.
2. **Prepare the SD card.** Format a microSD card as FAT32 (recommended) or exFAT. The board creates the folder `/roms/arcade/CONTRA` the first time it starts with the card inserted, and shows which files it is missing.
3. **Copy the ROM set.** Copy MAME's `contra.zip` into `/roms/arcade/CONTRA`, with a card reader or through [USB drive mode](#usb-drive-mode) from the screen that reports the missing files. The ROM set is not part of this project, and holding the rights to it is the user's responsibility; [Game data](#game-data) describes which versions are accepted and how the files are recognised, and how `updateAll`, included in every release, installs the set from a Windows computer.
4. **Play.** Insert the card and power on the board; the game starts after the splash screen. Press **SELECT** to insert a coin and **START** to play.

***

## Screenshots

The [graphical menu](#graphical-menu) of the program:

<table>
  <tr>
    <td><img width="250" alt="The splash screen, with an arcade cabinet and the credits" src="docs/screenshots/menu-splash.png" /></td>
    <td><img width="250" alt="The settings menu over a running game" src="docs/screenshots/menu-settings.png" /></td>
    <td><img width="250" alt="The DIP switches of the game in the settings menu" src="docs/screenshots/menu-dips.png" /></td>
  </tr>
  <tr>
    <td align="center">Splash screen</td>
    <td align="center">Settings over the running game</td>
    <td align="center">DIP switches</td>
  </tr>
</table>

The game as the emulator draws it, with *Tate mode* off. For the two tate orientations, see [Display and tate mode](#display-and-tate-mode). The pictures were captured with the [host test harness](#host-test-harness), which runs the same emulation as the firmware. `tools/screenshots.sh` makes them again from your own ROM set.

<table>
  <tr>
    <td><img width="224" alt="Title screen of Contra, with the logo and the two heroes, Bill and Lance" src="docs/screenshots/contra-title.png" /></td>
    <td><img width="224" alt="The first stage: a bridge over the river blown up under the player" src="docs/screenshots/contra-bridge.png" /></td>
  </tr>
  <tr>
    <td align="center">Title screen</td>
    <td align="center">The first stage: the bridge</td>
  </tr>
  <tr>
    <td><img width="224" alt="The first stage: soldiers and a gun emplacement in the jungle" src="docs/screenshots/contra-jungle.png" /></td>
    <td><img width="224" alt="The end of the first stage: the wall of the enemy base" src="docs/screenshots/contra-base.png" /></td>
  </tr>
  <tr>
    <td align="center">The jungle</td>
    <td align="center">The enemy base</td>
  </tr>
</table>

***

## Status and limitations

> [!NOTE]
> This is work in progress. The game runs with sound at full speed on the Adafruit Fruit Jam; testing is under way.

Worth knowing before you start:

- **PSRAM is optional.** On a board with PSRAM, the game's data (2.2 MB) is built there each time the game starts. On a board without PSRAM, it is copied into the board's flash the first time the game starts. See [Boards without PSRAM](#boards-without-psram).
- **The game runs at 60 Hz**, the refresh rate of the HDMI output, one frame of the arcade board per frame of the display. The arcade board runs at 59.2 Hz, so the game runs about 1.4% faster than in the arcade. The music keeps its pitch and tempo: the sound chip is rendered in real time.
- **No save states, and high scores are not kept.** A high score survives until the board is reset or powered off.
- **The DIP switches start at MAME's defaults.** They can be changed in the settings menu; see [DIP switches](#dip-switches). The flip screen, cabinet and control panel switches are not offered, because the flipped picture of a cocktail cabinet is not emulated.
- Development and testing take place on the host test harness and on the Adafruit Fruit Jam. The other supported boards are built by the release workflow but need more testing. Running without PSRAM has been tested on the Fruit Jam with the *Disable PSRAM* setting.

***

## Game data

One MAME set is supported:

| Game | MAME set | SD card folder |
| --- | --- | --- |
| Contra / Gryzor | `contra`, or one of its clones `contra1`, `contrae`, `contraj`, `contraj1`, `gryzor`, `gryzor1` | `/roms/arcade/CONTRA` |

The versions differ in the program ROMs of the main CPU; `contrae` also has its graphics on sixteen smaller ROMs and an earlier colour PROM. The first complete one is used, in the order of the table: the US / Asia versions before the Japanese ones, and those before Gryzor, the European version. The bootleg versions in MAME's set are not used. MAME's merged `contra.zip`, with all versions, takes 1.8 MB on the card.

Copy the set to its folder in either form:

- **The zip as it is**: `contra.zip`. Merged, split and non-merged sets all work. In MAME's merged zip the clones are in subfolders of the archive; they are found there.
- **The files, unzipped.** Subfolders named after the set or its clones (`contra`, `contraj`, ...), which unzipping commonly produces, are searched as well.

Files are recognised by their size and CRC32, so a corrupt or different file is never loaded, and their names do not matter. Unzipped files under their MAME names, as updateAll installs them, are found faster: their CRC32 is checked when the game is started rather than when the board starts. The board creates the folder on first start.

**updateAll installs the set.** `updateAll.exe`, a program for Windows 10 and 11, is included in every release of pico-contra, among the files at the end of the release page. It runs on a computer with the SD card inserted: it takes `contra.zip` from a folder of your choice, or downloads it when it is not there, and writes the set, unzipped, into `/roms/arcade/CONTRA`. It installs the US / Asia version, set 1, `contra`. It is a single file and needs no installation. The program is not signed, so Windows may show "Windows protected your PC" the first time it is started; select **More info**, then **Run anyway**.

1. Start `updateAll.exe`. It selects a removable drive by itself; under **SD card**, check that it is the card, or choose another.
2. Under **Zip folder**, choose the folder with the MAME zips you already have, if any.
3. Under **Sets to install**, untick the sets that are not wanted. updateAll also installs the sets of other applications of this family, such as pico-galagino and pico-outrun; pico-contra needs only the set **Contra**. The **Status** column shows which sets are already complete on the card.
4. Select **Install**.

By default, zips that are not in the zip folder are downloaded from [ArcadeROMsDB_MiSTer](https://github.com/zakk4223/ArcadeROMsDB_MiSTer), a third-party database that is not part of this project. The user is responsible for holding the rights to the ROM sets, whether they are supplied as zips or downloaded. To use only your own zips, untick **Download missing files**.

updateAll is maintained in [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader), whose SD-card archive carries it as well. The same installer is also available there as a Python script, `updateAll.py`, for Linux and macOS, and as a PowerShell script, `updateAll.ps1`. The [updateAll README](https://github.com/PicoPlus-devel/pico-bootLoader/blob/main/updateAll/README.md) describes all three and their options.

When the set is not complete, the board shows a screen that names the missing files. **SELECT** opens the settings menu from that screen; its *USB drive mode* shows the SD card on a computer, so the ROM set can be copied to it without removing the card. After leaving the menu, the board restarts and looks for the set again.

***

## Display and tate mode

Contra was made for a monitor mounted on its side: the original picture is 224 pixels wide and 280 pixels tall. The *Tate mode* setting chooses how it is shown, in the same way as in the other arcade games of this family:

| Tate mode | Picture | For |
| --- | --- | --- |
| Off (default) | Turned upright and shown in the centre of the screen. All 280 lines are scaled to the height of the screen; a screen line that falls between two lines of the picture shows a mix of both. | A normal monitor or TV |
| Bottom left | The picture turned so that it is upright on a monitor turned 90 degrees clockwise, pixel exact. | A monitor turned 90 degrees clockwise, so that its bottom edge is on the left |
| Bottom right | The same picture, rotated by 180 degrees. | A monitor turned 90 degrees counter-clockwise, so that its bottom edge is on the right |

The setting takes effect immediately and is saved with the other settings. The settings menu itself is not rotated.

<table>
  <tr>
    <td><img width="320" alt="Tate mode Bottom left: the game turned on its side, the score along the left edge" src="docs/screenshots/contra-tate-bottom-left.png" /></td>
    <td><img width="320" alt="Tate mode Bottom right: the same picture rotated by 180 degrees, the score along the right edge" src="docs/screenshots/contra-tate-bottom-right.png" /></td>
  </tr>
  <tr>
    <td align="center">Bottom left</td>
    <td align="center">Bottom right</td>
  </tr>
</table>

***

## Supported hardware

An RP2350 board is required, and video must run over HSTX or go to the display of the [Fruit Jam Touch Deck](#fruit-jam-touch-deck) or of the [PicoPocket handhelds](#picopocket-and-picopocket-royale). PSRAM is optional; see [Boards without PSRAM](#boards-without-psram). Only the nine hardware configurations below are built; the build stops with an error for RP2040 boards and for the configurations that use the bit-banged PicoDVI driver.

| HW_CONFIG | Hardware | Binary |
| --- | --- | --- |
| 2 | [Pimoroni Pico Plus 2](https://shop.pimoroni.com/products/pimoroni-pico-plus-2?variant=42092668289107) with the [Adafruit DVI Breakout](https://www.adafruit.com/product/4984) and a microSD breakout, on a breadboard or on the [PicoNES PCB](https://github.com/PicoPlus-devel/pico_shared/blob/main/PCB/README.md). A Raspberry Pi Pico 2, which has no PSRAM, runs the game from flash. | `picoContra_AdafruitDVISD_pico2_arm.uf2` |
| 8 | [Adafruit Fruit Jam](https://www.adafruit.com/product/6200) | `picoContra_AdafruitFruitJam_arm_piousb.uf2` |
| 13 | [Murmulator M2](https://murmulator.ru) | `picoContra_MurmulatorM2_arm.uf2` |
| 14 | [Adafruit Feather RP2350 with HSTX Port](https://www.adafruit.com/product/6130), with or without PSRAM, TLV320DAC3100 I2S DAC and microSD breakout | `picoContra_AdafruitFeatherRP2350_TLV320DAC3100_arm_piousb.uf2` |
| 15 | [Olimex RP2040-PICO-PC](https://www.olimex.com/Products/MicroPython/PICO/RP2040-PICO-PC/) with a Pimoroni Pico Plus 2 or a Raspberry Pi Pico 2 | `picoContra_OlimexPicoPC_arm.uf2` |
| 17 | [Pico Computer 3](https://github.com/UKTailwind/Pico-Computer-3) | `picoContra_PicoComputer3_arm.uf2` |
| 18 | [PCB for the Waveshare RP2350-PiZero](https://github.com/PicoPlus-devel/pico-infonesPlus#pcb-with-waveshare-rp2350-pizero) | `picoContra_WaveShareRP2350PiZeroLiuPCB_arm_piousb.uf2` |
| 19 | [Adafruit Fruit Jam](https://www.adafruit.com/product/6200) with the [Fruit Jam Touch Deck 2.8"](https://www.adafruit.com/product/6562) | `picoContra_AdafruitFruitJamTouchDeck_arm_piousb.uf2` |
| 20 | [PicoPocket](https://github.com/Megazoids-Hut/PicoPocket) and [PicoPocket Royale](https://github.com/Megazoids-Hut/PicoPocket-Royale) handhelds with a Raspberry Pi Pico 2 | `picoContra_PicoPocket_arm.uf2` |

Notes per configuration:

- **HW_CONFIG 8**: no additional hardware is required apart from one or two USB game controllers. Button 2 switches the NeoPixel VU meter on and off.
- **HW_CONFIG 14**: the Feather RP2350 is sold [with 8 MB PSRAM onboard](https://www.adafruit.com/product/6130) and [without PSRAM](https://www.adafruit.com/product/6000). The variant without PSRAM runs the game from its 8 MB of flash, which has room for it, or uses a PSRAM chip when one is soldered onto the board.
- **HW_CONFIG 15**: a standard Raspberry Pi Pico 2 runs the game from flash; its 4 MB, less the 260 KB that pico-launcher keeps at the end, have room for the game. A board with 8 MB of PSRAM uses it, with its chip select on GPIO 8 or GPIO 47. A NES or SNES controller can be connected to the UEXT connector: clock on GPIO 5, latch on GPIO 9 and data on GPIO 20.
- **HW_CONFIG 17**: the Pico Computer 3 has 8 MB of PSRAM on the board. Up to two NES or SNES controllers and a Wii Classic controller connect to its I/O header H4; see [Pico Computer 3](https://github.com/PicoPlus-devel/pico-infonesPlus#pico-computer-3) in the pico-infonesPlus readme.
- **HW_CONFIG 18**: a PCB for the [Waveshare RP2350-PiZero](https://www.waveshare.com/rp2350-pizero.htm), designed by Liu Szuping ([szuping](https://github.com/szuping)). Without PSRAM the game runs from flash. PSRAM is optional and has to be soldered onto the RP2350-PiZero; a board that combines it with a non-Winbond flash chip needs the [flash_config fix](https://github.com/PicoPlus-devel/pico-infonesPlus#psram-with-a-non-winbond-flash-chip) first. During play, some TVs and monitors lose the picture for a few seconds at a time, while others show it without interruption. This is a limitation of the RP2350-PiZero at 384 MHz. See [PCB with Waveshare RP2350-PiZero](https://github.com/PicoPlus-devel/pico-infonesPlus#pcb-with-waveshare-rp2350-pizero) in the pico-infonesPlus readme.
- **HW_CONFIG 19**: the Adafruit Fruit Jam with the [Fruit Jam Touch Deck 2.8"](https://www.adafruit.com/product/6562) display in place of a monitor; see [Fruit Jam Touch Deck](#fruit-jam-touch-deck).
- **HW_CONFIG 20**: the PicoPocket and PicoPocket Royale handhelds; see [PicoPocket and PicoPocket Royale](#picopocket-and-picopocket-royale).
- **Audio** is sent over HDMI by default, in stereo. Configurations 8, 13, 14, 17 and 18 also have an I2S audio output, selected with *External Audio* in the settings menu; on the Fruit Jam, plugging in headphones selects it automatically. Configuration 2 has HDMI audio only. Configuration 15 plays the sound through HDMI and the board's audio jack at the same time. Configuration 19 has no HDMI output and always plays the sound through the speaker or the headphone jack of the Fruit Jam, configuration 20 through the speaker of the handheld (on the PicoPocket Royale also its headphone jack).

### Boards without PSRAM

The game's data does not fit in the internal SRAM of the RP2350. On a board with PSRAM it is built there each time the game starts. On a board without PSRAM, such as a Raspberry Pi Pico 2, it is copied into the board's flash memory, after the program, the first time the game is started: a screen shows the progress of the copy, the board restarts, and the game starts. Later starts use the copy and take a fraction of a second. On the Adafruit Fruit Jam, with its PSRAM switched off by the *Disable PSRAM* setting, the copy took 8 seconds, and the game ran at full speed from flash.

The game needs 1216 KB of flash. A board with 4 MB of flash, such as the Raspberry Pi Pico 2, also when it is in a PicoPocket handheld, has room for about 3 MB after the program, enough for the game.

Started from pico-bootLoader, the program sits 512 KB further into flash, so the room is 512 KB less, and the game still fits. Another application that the loader writes into flash can overwrite the copy, which is then made again the next time the game starts. The loader's attract mode starts the emulator on boards without PSRAM as well, and copies the game first when it is not in flash.

For wiring and assembly instructions, see the setup sections of the [pico-infonesPlus README](https://github.com/PicoPlus-devel/pico-infonesPlus#setup). Flashing works the same for every board: hold BOOTSEL while connecting the board over USB, then copy the `.uf2` file onto the USB drive that appears.

***

## Overclocking

All nine configurations run at **384 MHz at 1.35 V**, as pico-salamander and pico-outrun do. The clock is fixed, and the *Overclock* entry of the settings menu is not shown. The main CPU and the drawing run on the first core; the second core feeds the display and runs the sound board in between. When a frame takes longer than the display allows, the next picture is not drawn, so the game and its sound keep their speed.

Use this software at your own risk. I am not responsible in any way for damage to your board and/or connected peripherals caused by using this software or by incorrect wiring or voltages.

***

## Fruit Jam Touch Deck

<img src="docs/images/TouchDeck.jpg" width="400" alt="The Fruit Jam Touch Deck 2.8-inch display (Rev A) on a Fruit Jam">

The [Adafruit Fruit Jam Touch Deck 2.8"](https://www.adafruit.com/product/6562) is a 320 x 240 display that plugs onto the Fruit Jam and is used instead of a monitor. There is no HDMI output. Flash `picoContra_AdafruitFruitJamTouchDeck_arm_piousb.uf2` instead of the Fruit Jam binary.

- With *Tate mode* off, the picture is shown upright, and its 280 lines are scaled to the 240 lines of the display; a line of the display that falls between two lines of the picture shows a mix of both. *Bottom left* and *Bottom right* show it one pixel of the game to one pixel of the display, for the Fruit Jam turned on its side as described for a monitor; see [Display and tate mode](#display-and-tate-mode).
- The settings menu does not offer the screen mode, the scanline type, *External Audio* or the overscan fix for the menus: the display has no scanlines and no overscan, and the sound always comes from the speaker or the headphone jack of the Fruit Jam.
- The touch screen and the buttons of the Touch Deck are not used.
- The USB-C port of the Fruit Jam appears on a computer as a serial port that carries the emulator's log messages, and in [USB drive mode](#usb-drive-mode) also as a drive.

***

## PicoPocket and PicoPocket Royale

| PicoPocket | PicoPocket Royale |
|:--|:--|
| <img src="docs/images/PicoPocket.jpg" height="320" alt="A PicoPocket handheld"> | <img src="docs/images/PicoPocketRoyale.jpg" height="320" alt="A PicoPocket Royale with the pico-infonesPlus menu on its display"> |
| Photo: [Megazoid](https://github.com/Megazoids-Hut) | Photo: [Gavin Knight](https://github.com/DynaMight1124) |

The [PicoPocket](https://github.com/Megazoids-Hut/PicoPocket) and the [PicoPocket Royale](https://github.com/Megazoids-Hut/PicoPocket-Royale) are handhelds by Megazoid's Hut, built around a Raspberry Pi Pico or Pico 2. They have a 320x240 display, a D-pad, four buttons, a speaker and a microSD card slot. The PicoPocket is also described on [Hackster.io](https://www.hackster.io/megazoid/picopocket-cb00f7). Both use the same file, `picoContra_PicoPocket_arm.uf2`. This emulator needs an RP2350, so it runs only on the Pico 2 versions of the handhelds.

- **Controls:** the D-pad, A and B are the controller of player 1, with the buttons of a NES controller: **B** fires and **A** jumps. X (top left) is SELECT, which inserts a coin, and Y (top right) is START, so X + Y opens the settings menu.
- **Picture:** as on the [Fruit Jam Touch Deck](#fruit-jam-touch-deck), and the settings menu leaves out the same entries. The display takes about 19 ms to receive a picture, so it shows about 52 pictures per second; the game itself keeps its full speed.
- **Colors:** the display of the PicoPocket (2 inch) needs its colors inverted, the display of the PicoPocket Royale (2.8 inch) does not. Colors are not inverted by default. If the picture looks like a photographic negative, set **Invert Colors** in the settings menu to ON. The choice is stored in `/lcd.txt` on the SD card and applies to every emulator and to [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader). The file can also be written on a computer: the line `INVERT=1` inverts the colors, `INVERT=0` does not.
- **Sound:** through the speaker, and on the PicoPocket Royale also through the headphone jack. *Volume* in the settings menu sets the level.
- **No PSRAM:** the game is copied into the handheld's flash the first time it starts; see [Boards without PSRAM](#boards-without-psram). The game fits in 4 MB of flash, also when the emulator is started from pico-bootLoader.

***

## SD card setup

The SD card holds the ROM set and the settings, and is required.

1. **The ROM set.** Format the card as FAT32 (recommended) or exFAT and copy the set into `/roms/arcade/CONTRA`; see [Game data](#game-data). The folder is created automatically on first start.
2. **Settings.** Screen mode, tate mode, audio output and the other options of the settings menu are stored in `/settings_ARC.dat` in the root of the card. The file is shared by all arcade games of this family. The DIP switches are kept in `/SAVES/CONTRA/CONTRA.DIP`.

There are no save files: the game has no save states, and high scores are not written to the card.

***

## Graphical menu

<img src="docs/screenshots/graphical-menu.png" alt="The splash screen, the settings over a running game, the game's DIP switches and a message about the game files">

- The settings and the messages have the same look, with the colors selected with **Theme** in the settings menu: *Dark*, *Light* or *NES grey*. The settings open in a panel; during a game, the game remains visible around and through it.
- Changed settings are saved when the settings are closed, also when that is done with an entry such as *Reset Game*. **UNDO** takes back the changes made since the settings were opened, and **DEFAULT** restores the default values; SELECT goes to these two buttons. A change that restarts the board or the game asks for confirmation first.
- The monitor of the cabinet on the splash screen shows a title screen and a few seconds of the game, repeated for as long as the splash screen is shown.
- A short tune is played with the splash screen, and the line under the title ends in a firework on its last chord. The game then starts. The tune starts 4 seconds after the video signal, because a monitor needs a few seconds before it shows a picture. Any button closes the splash screen and ends the tune. The tune can be turned off with **Startup tune** in the settings menu. The splash screen is not shown when the emulator is started from pico-bootLoader.
- While the game is read from the SD card into PSRAM, its title and a progress bar are shown.
- With **Button clicks** in the settings menu, a short click is heard when a button is pressed in the settings. It is off by default.
- **System info** in the settings menu shows the version, the board the program was built for, a QR code that links to this repository, and the available space and size of the SD card, the flash memory, the internal SRAM and PSRAM.

***

## USB drive mode

The SD card can be handed to a computer as an ordinary USB mass storage device, so the ROM set can be copied onto it without moving the card to a card reader.

Open the settings menu (**SELECT + START** during the game, **SELECT** when the game is not on the card), select **USB drive mode**, and connect the board's USB port to a computer. The card is unmounted and appears on the computer as a removable drive. Copy or delete files, then eject the drive on the computer: the card is remounted and the game resumes.

**B** also leaves the screen. If no computer has claimed the drive within twenty seconds, it closes by itself. The entry is also available on the screen that reports missing game data; after leaving the menu from that screen, the board restarts and looks for the set again.

On the Fruit Jam with the [Touch Deck](#fruit-jam-touch-deck) (HW_CONFIG 19), the USB-C port is also the serial port for log messages. Entering and leaving USB drive mode disconnects and reconnects the port for about a second, as the drive is added to it and removed again.

***

## Controllers

| Controller | What works |
| --- | --- |
| USB gamepad (XInput, DualShock 4 / DualSense, generic HID, 8BitDo) | Everything. The *Button Layout* setting chooses the buttons; see [In-game controls](#in-game-controls). |
| USB keyboard | Everything: the arrow keys move, **Z**, **C** or **V** fires, **X** jumps, **S** is Start and **A** is Coin. In the menus, Enter selects and Esc goes back. |
| SNES controller on the GPIO port | Everything. |
| NES controller (USB or GPIO port) | Everything: **B** fires and **A** jumps. |
| Buttons of the PicoPocket handhelds | As the NES controller, for player 1. **X** (top left) is Select and **Y** (top right) is Start; see [PicoPocket and PicoPocket Royale](#picopocket-and-picopocket-royale). |
| Wii Classic / SNES-Classic-mini pad (I2C port) | Everything, with the same button labels as the SNES controller. Player 1 only. |

Two players play at the same time, each with a controller. The first USB controller or keyboard, the controller on the first GPIO port, the Wii Classic controller and the buttons of the PicoPocket handhelds are combined into player 1; the second USB controller and the controller on the second GPIO port into player 2.

***

## In-game controls

The game has an eight-way joystick and two buttons for each player: fire and jump. The joystick directions are those of the upright picture, whichever tate mode is chosen.

On a NES controller, **B** fires and **A** jumps. On a controller with four face buttons (SNES, Xbox, PlayStation, Wii Classic), the *Button Layout* setting in the settings menu chooses the buttons, as in pico-infonesPlus. **NES**, the default, uses them as a NES controller: the bottom button fires and the right one jumps. **SNES** uses them as SNES games do: the left button fires and the bottom one jumps. In both layouts the other two buttons fire as well. All arcade games share the setting.

| Action | NES controller | Button Layout SNES | Button Layout NES | Keyboard |
| --- | --- | --- | --- | --- |
| Fire | B | Y, A or X | B, Y or X | Z, C or V |
| Jump | A | B | A | X |

The two layout columns name the buttons as on a SNES controller. On an Xbox pad, SNES Y, B, A and X are X, A, B and Y; on a PlayStation pad they are Square, Cross, Circle and Triangle.

| Action | SNES / Wii Classic | Xbox pad | PlayStation pad | Keyboard |
| --- | --- | --- | --- | --- |
| Move, aim | D-pad | D-pad | D-pad | Arrow keys |
| 1 player start | Start | Menu | Options | S |
| 2 player start | Start on the second controller | Menu on the second controller | Options on the second controller | - |
| Insert a coin | Select (on release) | View | Share | A |
| Frame rate display on/off | Start + A | Menu + B | Options + Circle | S + X |
| Settings menu | Select + Start | View + Menu | Share + Options | A + S |

A coin is inserted when SELECT is released, and only when no other button was pressed while it was held, so opening the settings menu does not insert a coin. Each controller's SELECT feeds its own coin slot. While START is held, A switches the frame rate display (top left, in the border) on or off. Fire has a rapid fire setting, *Rapid Fire on B*, named after the NES controller's button; it applies to the first button listed for fire in each column above.

**SELECT + START** opens the settings menu while the game keeps its state. It offers *Tate mode* (see [Display and tate mode](#display-and-tate-mode)), the screen mode (with or without scanlines) and the scanline type, the frame rate display, audio on/off, the button layout, rapid fire on B, the external audio output on boards that have one, the volume of the speaker or audio jack on the Fruit Jam, the Feather RP2350 with the TLV320DAC3100, the Olimex RP2040-PICO-PC and the PicoPocket handhelds (a short tune plays while it is selected), *Invert Colors* on the PicoPocket handhelds, the NeoPixel VU meter on the Fruit Jam, *Reset Game*, the controller test screen, [USB drive mode](#usb-drive-mode), BOOTSEL mode, the [theme, startup tune and button clicks](#graphical-menu) of the menu, *System info*, the overscan fix for the menus and the [DIP switches](#dip-switches) of the game. When started from pico-bootLoader, it also offers *Return to boot loader*. Changes are saved when the menu is closed, see [Graphical menu](#graphical-menu).

### DIP switches

While the game is running, the settings menu also lists its DIP switches, under a heading of their own. A changed switch restarts the game; the menu asks for confirmation first. **DEFAULT** selects MAME's defaults. The choices are kept per version of the game, in `/SAVES/CONTRA` on the SD card.

| Setting | Choices |
| --- | --- |
| Coin A | 4 coins 1 credit to 1 coin 7 credits, Free play |
| Coin B | 4 coins 1 credit to 1 coin 7 credits, No credits |
| Lives | 2, 3, 5, 7 |
| Bonus life | 30k and 70k, 40k and 80k, 40k, 50k |
| Difficulty | Easy, Normal, Hard, Hardest |
| Demo sounds | Off, On |
| Sound | Stereo, Mono |
| Service mode | Off, On (the board's test mode) |

***

## Building from source

Requirements: the Raspberry Pi Pico SDK (`PICO_SDK_PATH`), Pico-PIO-USB (`PICO_PIO_USB_PATH`) for the configurations that use it, the `arm-none-eabi` toolchain and `picotool`.

```sh
git clone --recursive https://github.com/PicoPlus-devel/pico-contra.git
cd pico-contra
./bld.sh -c 8 -2        # one configuration: HW_CONFIG 8 (Fruit Jam)
./bld.sh -b -c 8 -2     # the same, built for pico-bootLoader (releases_bl/)
./buildAll.sh           # every supported configuration (releases/)
./bld.sh -h             # all options
```

Every configuration must be built with `-2` (RP2350). `EXTRA_CMAKE_ARGS=-DCT_FRAME_STATS=1` prints over the serial console, every five seconds, the frame rate, the time a frame takes per part (main CPU, sound board, drawing) and the time left before the display needs the next frame.

Three more options are for testing the flash copy of [Boards without PSRAM](#boards-without-psram). `-DFLASH_STORE_TEST=1` runs the game from the flash copy on a board with PSRAM as well. `-DFLASH_STORE_LIMIT_KB=3072` gives the copy no more flash than a Raspberry Pi Pico 2 has. In a build for pico-bootLoader (`-b`), `-DFLASH_STORE_ATTRACT_TEST=1` makes every start from the loader's menu behave as a start by its attract mode.

Generated files are checked in, so the build does not need Python. `contra/cpu/m6809.hxx` and `contra/cpu/hd6309.hxx`, the instruction loops of the 6809 and HD6309 cores, come from MAME's opcode lists in `contra/cpu` through MAME's own generator, `tools/m6809make.py`:

```sh
python3 tools/m6809make.py contra/cpu/m6809.lst > contra/cpu/m6809.hxx
python3 tools/m6809make.py contra/cpu/hd6309.lst > contra/cpu/hd6309.hxx
```

The built-in screensaver image (`DefaultSS444.c`, `DefaultSS555.c`) is made from a frame of the game by `tools/mkdefaultss.py`, the screenshots of this README by `tools/screenshots.sh`, and the menu artwork of pico-bootLoader by `tools/mkartwork.py` from the frames of `tools/capture_footage.sh`; all take the pictures from your own ROM set through the host harness. `tools/mkupdateall.py` writes the set into pico-bootLoader's `updateAll/updateAll.json` from the ROM table, `contra/ct_sets.c`.

The picture of the splash screen (`splash_picture.h`) is made from `assets/SplashPicture.png` with pico_shared's `tools/mkpicture8.py`. The moving picture on the cabinet's monitor is made by the same tool from frames of Contra, captured with the host harness.

### Host test harness

The emulated board in `contra/` has no Pico dependencies, and also builds for Linux. `hosttest/build.sh` builds `hosttest/ct_host`, which runs the game on a PC with AddressSanitizer, writes frames as PPM and the sound as WAV, or plays it live in a window with SDL2 (`--live`). Run it without arguments for its usage; the options are described at the top of `hosttest/ct_host.c`. With `--store`, `ct_host` copies the game into a simulated flash, as a board without PSRAM does, checks the copy against the data built for PSRAM, and runs the game from it.

```sh
hosttest/build.sh
./hosttest/ct_host ~/roms/arcade contra 1200 200 out --wav out/contra.wav
./hosttest/ct_host ~/roms/arcade contra --live --orient 1
```

***

## Credits and licence

- pico-contra, and the [pico_shared](https://github.com/PicoPlus-devel/pico_shared) framework it is built on: [Frank Hoedemakers](https://github.com/fhoedemakers), who also maintains the sister projects listed at the top of this README.
- Contra driver: the MAME project, by Carlos A. Lozano and Phil Stroffolino. 007121 video controller: Fabio Priuli, Acho A. Tang and R. Belmont. 007452 math chip: Sean Gonsalves. 6809 and HD6309 CPU cores: Nathan Woods, with the generator by Olivier Galibert. These parts are under the BSD-3-Clause licence.
- YM2151 emulation: MAME's `ym2151.cpp` (MAME 0.229), by Jarek Burczynski and Ernesto Corvi, by way of pico-salamander; GPL-2.0-or-later.
- See [contra/LICENSE](contra/LICENSE) for which file comes from where.
- The menu, HDMI driver, PSRAM allocator, SD card and controller code in pico_shared are shared with the sister projects. HSTX video driver and I2S audio: [@fliperama86](https://github.com/fliperama86) and [@frenskefrens](https://github.com/fhoedemakers). (S)NES and Wii controller support: [@PaintYourDragon](https://github.com/PaintYourDragon) and [Adafruit](https://www.adafruit.com). Olimex RP2040-PICO-PC support: [DnCraptor](https://github.com/DnCraptor). Pico Computer 3 support: [javavi](https://github.com/javavi).
- The ROM loader, the sound board a frame behind on the second core and the host harness follow pico-ddragon, pico-salamander, pico-1943 and pico-galagino; the tall canvas of Tate mode off follows pico-1943.
- miniz (inflate and CRC32): Rich Geldreich and others; see the licence text in [third_party/miniz/miniz.c](third_party/miniz/miniz.c).
- updateAll, the ROM set installer included in the releases as `updateAll.exe`: [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader/tree/main/updateAll), under the GNU General Public License v3.0, built with miniz and cJSON (MIT licence). Its source is in that repository.

### Use of AI

The emulation core (the CPU cores outside MAME's framework, the board's memory map, the video and the sound board), the board glue and the host harness were developed by Frank Hoedemakers with the help of [Anthropic Claude](https://www.anthropic.com/claude) (Opus 5.5).

### Licence

The project is distributed under the GNU General Public License v3.0; see [LICENSE](LICENSE).

Contra and Gryzor are copyright 1987 Konami. This project is not affiliated with its rights holders or with the MAME project.
