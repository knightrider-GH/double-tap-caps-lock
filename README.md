# Double-Tap Caps Lock

**Caps Lock, only when you mean it.**

A [Windhawk](https://windhawk.net/) mod that stops accidental Caps Lock. A single press does nothing. Double-tap Caps Lock to turn it on, and double-tap again to turn it off.

![Double-Tap Caps Lock demo](assets/double-tap-caps-lock-demo.gif)

## How it works

| Action | Without the mod | With Double-Tap Caps Lock |
| --- | --- | --- |
| Press Caps Lock once | Caps Lock toggles | Nothing happens |
| Double-tap Caps Lock | Toggles twice | Caps Lock toggles |
| Hold Caps Lock | Caps Lock toggles | Nothing happens |
| Caps Lock, another key, Caps Lock | Toggles twice | Nothing happens |
| Shift and all other keys | Normal | Normal |

The double-tap window is 400 ms by default and can be set from 150 to 1000 ms in the mod's settings.

## Install

1. Install [Windhawk](https://windhawk.net/).
2. Open Windhawk, click **Create a New Mod**, and replace the editor's contents with [`double-tap-caps-lock.wh.cpp`](double-tap-caps-lock.wh.cpp).
3. Click **Compile Mod**, then exit editing mode.

## Privacy

No keystrokes are recorded, stored or sent anywhere. The mod only checks whether a key press is Caps Lock, the time between two Caps Lock presses, and whether another key was pressed in between. No simulated keystrokes and no polling.

## Feedback

Found a bug or have an idea? [Open an issue](https://github.com/knightrider-GH/double-tap-caps-lock/issues).

## License

[MIT](LICENSE) © Ved Patel
