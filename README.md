# Pesado's Hardstyle Kick

A **VST3 effect** that turns a plain kick (like an 808) into a **hardstyle / uptempo kick**.

- One plugin = a full effect chain. Put it on a **mixer track**.
- Keeps the **punch**, leaves **room for the bass** — no hand automation.
- Status: **v0.3** — recipe *R1 Staged Distortion*. Tabs: **KICK** (sound) + **MOD** (envelopes, LFOs).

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
| 3 | Click an empty slot → **Pesado's Hardstyle Kick** |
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

## 📄 License

BSD 2-Clause — see [`LICENSE`](LICENSE).
