# History of changes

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
