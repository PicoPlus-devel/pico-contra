# History of changes

## v0.1

- First release: *Contra* and *Gryzor*, from MAME's ROM set, with stereo sound.
- The US / Asia, Japanese and European versions play.
- With *Tate mode* off the game is shown upright, using the full height of the screen. The two tate settings are for a monitor turned on its side.
- The DIP switches can be changed in the settings menu. Saving a change restarts the game.
- Boards without PSRAM, such as the Raspberry Pi Pico 2, run the game from flash. The first time the game starts, its data is copied into the board's flash, with a progress screen, and the board restarts into the game. Later starts take a fraction of a second.
- The game also runs from [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader), including its attract mode.
- The game runs at the 60 Hz of the display, about 1.4% faster than the arcade's 59.2 Hz. The music keeps its pitch and tempo.
