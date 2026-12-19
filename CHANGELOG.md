# pico-contra

**v0.2** adds support for the Adafruit Fruit Jam Touch Deck and a *Button Layout* setting, extends the volume setting to more boards, and lets USB controllers recover by themselves when they briefly stop responding.

An emulator of the arcade game Contra (Konami, 1987), known in Europe as Gryzor, for RP2350 boards with HDMI output. Besides HDMI, LCD screens are supported, starting with the Fruit Jam Touch Deck.

# General Info

[Binaries for each configuration are at the end of this page](#downloads___).

[See the readme for the supported boards, the game data and the controls](https://github.com/PicoPlus-devel/pico-contra#readme)

> [!IMPORTANT]
> An **RP2350** board with HSTX video output is required: the Adafruit Fruit Jam, a Pimoroni Pico Plus 2 or Raspberry Pi Pico 2, the Murmulator M2, the Adafruit Feather RP2350 with HSTX port, the Olimex RP2040-PICO-PC with a Pico Plus 2 or Pico 2, the Pico Computer 3 or the PCB for the Waveshare RP2350-PiZero. PSRAM is optional: without it, the game runs from the board's flash. The original RP2040 (Pico 1) is not supported.

# Changelog

## v0.2

- **Adafruit Fruit Jam Touch Deck.** The game now runs on an Adafruit Fruit Jam with the [Fruit Jam Touch Deck 2.8"](https://www.adafruit.com/product/6562) display instead of a monitor, with sound from the speaker or the headphone jack of the Fruit Jam. *Tate mode* works with the Fruit Jam turned on its side. See [Fruit Jam Touch Deck](https://github.com/PicoPlus-devel/pico-contra#fruit-jam-touch-deck) in the readme.
- **USB controllers.** A USB controller that briefly stopped responding stayed unresponsive until it was plugged in again. It now recovers by itself.
- **Button layout.** A NES controller now fires with B and jumps with A. Controllers with four face buttons follow the new *Button Layout* setting, as in pico-infonesPlus. NES, the default, fires with the bottom button and jumps with the right one. SNES fires with Y and jumps with B. Rapid fire follows the fire button and is now called *Rapid Fire on B*.
- **Volume.** *Fruit Jam Volume Control* in the settings menu is now called *Volume* and also sets the level of the Feather RP2350 with the TLV320DAC3100 and the audio jack of the Olimex RP2040-PICO-PC. A short tune plays while it is selected, so you can hear the level.

## v0.1

- First release: *Contra* and *Gryzor*, from MAME's ROM set, with stereo sound.
- The US / Asia, Japanese and European versions play.
- With *Tate mode* off the game is shown upright, using the full height of the screen. The two tate settings are for a monitor turned on its side.
- The DIP switches can be changed in the settings menu. Saving a change restarts the game.
- Boards without PSRAM, such as the Raspberry Pi Pico 2, run the game from flash. The first time the game starts, its data is copied into the board's flash, with a progress screen, and the board restarts into the game. Later starts take a fraction of a second.
- The game also runs from [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader), including its attract mode.
- The game runs at the 60 Hz of the display, about 1.4% faster than the arcade's 59.2 Hz. The music keeps its pitch and tempo.

<a name="downloads___"></a>
## Downloads by configuration

The ROM set installer for Windows: [updateAll.exe](https://github.com/PicoPlus-devel/pico-contra/releases/latest/download/updateAll.exe)

Binaries for each configuration are listed below. Only RP2350-based boards with HSTX video output are supported.

Wiring and assembly are the same as for the NES emulator; see the [pico-infonesPlus documentation](https://github.com/PicoPlus-devel/pico-infonesPlus#setup) for the RP2350 boards listed below.

### Standalone boards

| Board | Binary |
|:--|:--|
| Adafruit Fruit Jam | [picoContra_AdafruitFruitJam_arm_piousb.uf2](https://github.com/PicoPlus-devel/pico-contra/releases/latest/download/picoContra_AdafruitFruitJam_arm_piousb.uf2) |
| Adafruit Fruit Jam with the Fruit Jam Touch Deck | [picoContra_AdafruitFruitJamTouchDeck_arm_piousb.uf2](https://github.com/PicoPlus-devel/pico-contra/releases/latest/download/picoContra_AdafruitFruitJamTouchDeck_arm_piousb.uf2) |
| Adafruit Feather RP2350 with TLV320DAC3100 | [picoContra_AdafruitFeatherRP2350_TLV320DAC3100_arm_piousb.uf2](https://github.com/PicoPlus-devel/pico-contra/releases/latest/download/picoContra_AdafruitFeatherRP2350_TLV320DAC3100_arm_piousb.uf2) |

### Breadboard

| Board | Binary |
|:--|:--|
| Pimoroni Pico Plus 2 or Raspberry Pi Pico 2 | [picoContra_AdafruitDVISD_pico2_arm.uf2](https://github.com/PicoPlus-devel/pico-contra/releases/latest/download/picoContra_AdafruitDVISD_pico2_arm.uf2) |

### PicoNES PCB (PCB required)

| Board | Binary |
|:--|:--|
| Pimoroni Pico Plus 2 or Raspberry Pi Pico 2 | [picoContra_AdafruitDVISD_pico2_arm.uf2](https://github.com/PicoPlus-devel/pico-contra/releases/latest/download/picoContra_AdafruitDVISD_pico2_arm.uf2) |

PCB: [pico_nesPCB_v2.6.zip](https://github.com/PicoPlus-devel/pico-infonesPlus/releases/latest/download/pico_nesPCB_v2.6.zip). [Readme](https://github.com/PicoPlus-devel/pico-infonesPlus#pcb-with-raspberry-pi-pico-or-pico-2-and-pimoroni-pico-plus-2)

3D-printed case: [thingiverse.com/thing:6689537](https://www.thingiverse.com/thing:6689537). When the board is fitted on male headers, use the latest top cover; the older covers assume a Pico soldered flat and leave no room for the USB cable.

### Murmulator M2

| Board | Binary |
|:--|:--|
| Murmulator M2 | [picoContra_MurmulatorM2_arm.uf2](https://github.com/PicoPlus-devel/pico-contra/releases/latest/download/picoContra_MurmulatorM2_arm.uf2) |

### Olimex RP2040-PICO-PC

| Board | Binary |
|:--|:--|
| Olimex RP2040-PICO-PC with a Pimoroni Pico Plus 2 or Raspberry Pi Pico 2 | [picoContra_OlimexPicoPC_arm.uf2](https://github.com/PicoPlus-devel/pico-contra/releases/latest/download/picoContra_OlimexPicoPC_arm.uf2) |

### Pico Computer 3

For more info about the Pico Computer 3 see https://github.com/UKTailwind/Pico-Computer-3

| Board | Binary |
|:--|:--|
| Pico Computer 3 (PC3) | [picoContra_PicoComputer3_arm.uf2](https://github.com/PicoPlus-devel/pico-contra/releases/latest/download/picoContra_PicoComputer3_arm.uf2) |

### PCB Waveshare RP2350-PiZero

For more info about this PCB, designed by Liu Szuping, see [PCB with Waveshare RP2350-PiZero](https://github.com/PicoPlus-devel/pico-infonesPlus#pcb-with-waveshare-rp2350-pizero). The PCB design is not yet available.

| Board | Binary |
|:--|:--|
| Waveshare RP2350-PiZero (*) | [picoContra_WaveShareRP2350PiZeroLiuPCB_arm_piousb.uf2](https://github.com/PicoPlus-devel/pico-contra/releases/latest/download/picoContra_WaveShareRP2350PiZeroLiuPCB_arm_piousb.uf2) |

This binary is only for the RP2350-PiZero on this PCB.

(*) If you fitted this board with PSRAM and it has a non-Winbond flash chip, apply the [flash_config fix](https://github.com/PicoPlus-devel/pico-infonesPlus#psram-with-a-non-winbond-flash-chip) before flashing the emulator.
