# Double-Tap Caps Lock

**Caps Lock, only when you mean it.**

Ever hit Caps Lock while reaching for Shift or Tab? This [Windhawk](https://windhawk.net/) mod for Windows ignores a single press. Double-tap Caps Lock to turn it on and double-tap again to turn it off.

[View on Windhawk](https://windhawk.net/mods/double-tap-caps-lock) · [Original v1.0.0 source](double-tap-caps-lock.wh.cpp) · [Windhawk PR #8970](https://github.com/ramensoftware/windhawk-mods/pull/8970)

![Typing in Notepad with one accidental press, then double-tapping to type ASAP in capitals and return to lowercase](double-tap-caps-lock-demo.gif)

## Install

1. Open [Windhawk](https://windhawk.net/) and select **Explore**.
2. Search for **Double-Tap Caps Lock** by **Ved Patel**.
3. Select the mod and click **Install**.

> **Already using a fork?** Disable the fork or any manually compiled copy before installing the catalog version. Two active copies can block each other’s double taps.

## How it works

| What you press | What happens |
| --- | --- |
| Caps Lock once | Caps Lock stays as it was. |
| Caps Lock twice within the interval | Caps Lock switches on or off. |
| Hold Caps Lock | Auto-repeat never counts as a second tap. |
| Caps Lock, then A, then Caps Lock | A types normally and cancels the first tap. Caps Lock stays as it was. |
| Two taps too far apart | The second tap starts a new pair. |
| Shift + a letter | Shift works as usual. |

Enabling or disabling the mod preserves the current Caps Lock state.

## Adjust the timing

Open **Windhawk → Home → Double-Tap Caps Lock → Settings**. Set **Double-tap interval (ms)** and click **Save settings**.

The default is **400 ms**. Choose a value from **150 to 1000 ms**. Increase it if your double taps are missed, or decrease it if you still get accidental toggles.

## Troubleshooting

- **Double taps do nothing?** Check that only one copy is enabled. AutoHotkey scripts and PowerToys Keyboard Manager can also remap Caps Lock.
- **Use Shift to turn off Caps Lock?** This compatibility issue was fixed in [v1.1.0](https://github.com/ramensoftware/windhawk-mods/pull/9141). Update through Windhawk to use the corrected version. [Updated source code](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/double-tap-caps-lock.wh.cpp).
- **Administrator apps and secure screens** can use the standard Windows Caps Lock behavior.
- **On-screen keyboards and scripts** need a double tap in v1.0.0. In v1.1.0, the mod lets a single Caps Lock press through if Windows marks it as injected.

<details>
<summary>Manual checks in Notepad</summary>

Use a regular Notepad window, the default Windows Caps Lock setting and a single enabled copy of the mod. Start with Caps Lock off. Pause between checks so the previous tap expires.

1. Tap Caps Lock once and type `a`. Expect lowercase `a`.
2. Double-tap and type `a`. Expect `A`. Double-tap again and type `a`. Expect `a`.
3. Hold Caps Lock for two seconds, release it and type `a`. Expect `a`.
4. Quickly press Caps Lock, A, Caps Lock, A. Expect `aa`.
5. Press Shift + A. Expect `A`.
6. Try two taps about half a second apart. At 150 ms they should leave Caps Lock unchanged. At 1000 ms they should toggle it. Restore your preferred interval afterward.
7. With Caps Lock on, disable and re-enable the mod. Check that Caps Lock stays on, then double-tap to turn it off.

</details>

## Privacy

The mod checks key events locally to detect a double tap. It never logs or sends what you type. It uses no simulated keystrokes or continuous polling.

## Feedback

[Report a bug or suggest a feature](https://github.com/knightrider-GH/double-tap-caps-lock/issues). For bugs, include your Windows and Windhawk versions, the interval you chose and the steps to reproduce the problem.

## License

[MIT](LICENSE) © Ved Patel
