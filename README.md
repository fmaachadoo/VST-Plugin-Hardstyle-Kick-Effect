# High Voltage Kick

![High Voltage Kick — CAPACITOR tab](docs/assets/images/screenshot_01.png)

A **VST3 effect** that turns a plain kick (like an 808) into a **hardstyle / uptempo kick**.

- One plugin = a full effect chain. Put it on a **mixer track**.
- Keeps the **punch**, leaves **room for the bass** — no hand automation.
- Status: **v1.0.0** — recipe *R1 Staged Distortion*. Tabs: **CAPACITOR** (main knobs) · **INNER WORKINGS** → KICK (sound) · MOD (envelopes, LFOs) · SANATORIUM SETTINGS (SSSMASH!, OVERCHARGE).
- Formerly called *Heavy Hardstyle Kick*.
- Made by **HeavyOneDev** · [X](https://x.com/HeavyOneDev) · [LinkedIn](https://www.linkedin.com/in/filipe-machado-dev/)

## 🧪 Not only kicks

Turn **any short sound** into an interesting, heavy sound.

- Try: a really **dry kick**, **bass**, **tom**, **closed hats**, **707 rim**.
- Each sound has its own **sweet spot** → find the right **octave** for that sound.
- It's not hard: just play with it, you'll find it fast.
- Turn **SSSMASH!** and **OVERCHARGE** on and off → pick what fits your whole setup.
- Keep the knobs **inside the green line** → you'll most likely get a good result.
- But feel free to go past it. Sometimes I turn **TOK** all the way up.

## ⬇️ Download (no build needed)

1. Get `HighVoltageKick-vX.Y.Z-win64.zip` from [**Releases**](https://github.com/fmaachadoo/VST-Plugin-Hardstyle-Kick-Effect/releases/latest).
2. Unzip → copy the `UptempoKick.vst3` folder to `C:\Program Files\Common Files\VST3`.
3. FL Studio: **Options → Manage plugins → Find installed plugins**.

```
Kick in → [ EQ → Distortion ] × 2–3 → EQ → Clip → OTT → Mono sub → Clip → Out
```

## 🚀 Quick start (Windows)

**You need:** Windows · FL Studio (or any VST3 host) · [VS 2022 Build Tools](https://visualstudio.microsoft.com/downloads/) (C++)

**1. Get the code + the VST3 SDK** (side by side)

```powershell
mkdir music-dev; cd music-dev
git clone https://github.com/fmaachadoo/VST-Plugin-Hardstyle-Kick-Effect.git
mkdir sdks
git clone --recursive --branch v3.8.1_build_84 https://github.com/steinbergmedia/vst3sdk.git sdks/vst3sdk
```

> The SDK path must be `../sdks/vst3sdk` from the project. Or set `-Dvst3sdk_SOURCE_DIR=...` in CMake.

**2. Build + install**

```powershell
cd VST-Plugin-Hardstyle-Kick-Effect
powershell -ExecutionPolicy Bypass -File scripts\build.ps1
powershell -ExecutionPolicy Bypass -File scripts\install.ps1   # asks for admin
```

→ Copies `UptempoKick.vst3` to `C:\Program Files\Common Files\VST3`.

**3. Add it in FL Studio**

| Step | Where |
|---|---|
| 1 | **Options → Manage plugins → Find installed plugins** |
| 2 | Open the **Mixer**, pick the kick's track |
| 3 | Click an empty slot → **High Voltage Kick** |
| 4 | Play the kick. Defaults already sound good — tweak the knobs. |

> Updating? Remove the plugin from FL (or close FL) first — FL locks the file.

## 📁 Layout

| Path | What |
|---|---|
| `source/` | C++ plugin (DSP in `dsp/`, UI in `ui/`) |
| `lab/` | Python prototypes + tests |
| `docs/` | Recipes, plugin design, UI style |
| `scripts/` | `build.ps1`, `install.ps1` |

## 🧰 Tech

- **Plugin:** C++ · [VST3 SDK](https://github.com/steinbergmedia/vst3sdk) · VSTGUI · CMake
- **Lab:** Python · numpy · [pedalboard](https://github.com/spotify/pedalboard)
- Workflow: **Python prototype → C++ port → test that compares both**

## 🙏 Credits

- Visual theme inspired by the **Capacitor** item from **Deadlock**, made with love for the game.
- The Capacitor art is the **original Capacitor image from Deadlock, edited** by me. Deadlock, its art and Valve are © / trademarks of Valve Corporation.
- This plugin is a fan tribute and is **not affiliated with or endorsed by Valve**.
- Fonts: Federo, Limelight (SIL OFL) · Icons: Tabler Icons (MIT), X logo from Simple Icons (CC0) · VST is a trademark of Steinberg Media Technologies GmbH.

## 📄 License

BSD 2-Clause — see [`LICENSE`](LICENSE).
