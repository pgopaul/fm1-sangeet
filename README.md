# FM1 Sangeet 0.1

Firmware for the **M-VAVE FM1** aimed at Indian music: ragas with shruti intonation, tabla taals, a tanpura drone and 96 new Indian, folk and film voices. It is built on M-VAVE's official open-source **FM1 Open V14** SDK (GPL-3.0 APP and a binary engine), so it keeps everything V14 does: 8 tracks, the 64-step sequencer, the DX7 FM engine, the sampler, MIDI and Bluetooth.

> **Status:** v0.1. The device firmware builds with JieLi's current toolchain (2.5.3) and passes M-VAVE's image and packaging checks. Every factory project and page has been tested in the official browser simulator. It has **not been played on a real FM1 yet**. Keep a backup of your projects and samples, and keep `FM-1_Stock_V15.fwsc` ready for rollback.

## What's new compared with Open V14

| Area | FM1 Sangeet |
| --- | --- |
| DX7 library (128) | Bank A: classical (Sitar ×4, Surbahar, Sarod ×2, Santoor ×2, Swarmandal, Veena, Rudra Veena, Vichitra Veena, Tanpura M/F, Sarangi, Esraj, Dilruba, Carnatic violin, Shehnai, Nadaswaram, Bansuri ×2, Venu, Harmonium ×3, Shruti box, Jal tarang, Mandolin, Gotuvadyam, Santoor HI). Bank B: folk, devotional and percussion (Ektara, Tumbi, Dotara, Rabab, Pungi/Been, Algoza, Morchang, Shankh, Temple bell, Ghungroo, Manjira ×2, Kartal, Ghatam, Mridangam ×2, Tabla ×2, Bayan, Dholak ×2, Dhol ×2, Nagada, Gong, Singing bowl, Khol, Pakhawaj, Edakka, Tavil, Daf, Bhajan harmonium). Bank C: film and fusion (Film strings ×2, violin, cello, Accordion, Musette, Mandolin, Hawaiian guitar, Clavioline, Flute, Clarinet, Cabaret sax, Trumpet, Brass, Ghazal EP ×2, Santoor pad, Synth and electric sitar, Bulbul tarang, Aah voice, Choir, Qawwali harmonium, Bhangra lead, Filmi lead, Techno shehnai, Disco bass, Fusion pad, Raga pad, Film bells, Vibraphone, Synth tanpura). Bank D: M-VAVE's original Piano 1, then 31 low (LO) and high (HI) octave versions of Indian voices. |
| Sample kit | Synthesized tabla: **GE, NA, TIN, TUN, TE, KE, GHE** (bayan meend) and **MANJIRA**. Dha = NA+GE, Dhin = TIN+GE. The dayan is pitched at Sa = C; change it with each pad's TUNE. |
| Raga mode | 32 ragas: Yaman, Bhupali, Bilawal, Khamaj, Desh, Kafi, Bhairavi, Bhairav, Miyan ki Todi, Asavari, Marwa, Purvi, Puriya Dhanashree, Malkauns, Durga, Bageshree, Bhimpalasi, Darbari Kanada, Bihag, Hamsadhwani, Shivranjani, Pahadi, Kirwani, Charukeshi, Jog, Megh, Miyan ki Malhar, Lalit, Madhuvanti, Pilu, Kalavati and Sohini. Carnatic equivalents are shown with them: Kalyani, Mohanam, Shankarabharanam, Kharaharapriya, Hanumatodi, Mayamalavagowla, Natabhairavi, Hindolam and Madhyamavati. |
| Factory projects | 16 taals and styles: Teentaal, Teentaal drut, Ektaal, Chautaal, Tilwada, Keherwa, Dadra, Bhajani, Addha, Qawwali, Garba, Bhangra, Dandiya, Lavani, Filmi 70s and Riyaaz. Each has tabla or dhol, a tanpura and a lehra/melody in its raga. |
| Startup | An empty FM1 starts on TEENTAAL in raga Yaman. |

## Using it

**RAGA page:** press **SCL**. Press **SCL** again to reach the original FM scaling / advanced editor.

| Control | Function |
| --- | --- |
| KNOB 1 or PRESETS | Raga (00 = off, all 12 notes) |
| KNOB 2 or ALGORITHM | Sa: C…B (shown with harmonium names, e.g. SAFED 1 = C, KALI 1 = C#) |
| KNOB 3 | Tuning: EQUAL (12-TET) or SHRUTI (just intonation per raga, e.g. Ga −14 cents, Bhairav's ati-komal Re −10 cents) |
| KNOB 4 | Keys: ALL, LOCK (keys outside the raga are silent) or SNAP (they move to the nearest raga note) |
| SELECT | Choose the track (the drum tracks ignore the raga) |

- The page shows the thaat, time of day, aroha and avaroha in Bhatkhande-style sargam: komal swaras are underlined, tivra Ma has a tick above it, and a dot marks taar (above) or mandra (below).
- **NOTE** shows the last played swara and its cent offset.
- Tuning applies to all eight tracks and to MIDI input, and it is saved with the project (V14 tuning block).
- The raga name and the LOCK/SNAP setting are session settings: they are not stored in the project.

**Taals:** HOME → HOME (PRESETS), then KNOB 1 → FACTORY. Load with the white keys 1–16, or press PLAY to load and start. Track 1 is the tabla, so the panel keys play the tabla pads. In the folk styles the dhol, dholak and kartal are DX7 voices on their own tracks.

**Tabla samples on the device:** samples are stored separately from the firmware. After flashing, open **Projects & sounds** in the Sangeet workbench. Choose **Load built-in sample bank**, then **Write device sample bank**. This replaces the 8 sample slots, so back up your own samples first with **Read device sample bank**. If the device has no sample bank, the workbench writes the tabla bank by itself after an update.

## Try it in the browser first

Open `FM1-Sangeet-Preview.html` in Chrome or Edge. **Play & edit** runs the real firmware code: the screen, knobs, keys, sound and factory presets. It is a local preview and cannot flash the device.

## Build the device firmware (Windows)

M-VAVE's SDK pins an older build of JieLi's PI32v2 clang 4.0.1. JieLi's current toolchain (2.5.3, the official download from their [developer tools page](https://doc.zh-jieli.com/Tools/zh-cn/dev_tools/dev_env/jl_toolchain.html)) contains the same compiler version and r3 CPU target, but newer builds of the programs. `tools\sangeet\Build-Sangeet.ps1` is a copy of `sdk\Build.ps1` that turns that toolchain difference into a warning; every other check is unchanged. The toolchain does not need installing: only `bin\clang.exe`, `llvm-ar.exe`, `llvm-nm.exe`, `llvm-objcopy.exe`, `LLVMgold.dll`, `pi32v2-ld.exe` and `lib\clang` are used.

```powershell
$env:FM1_PI32_TOOLCHAIN = 'C:\JL\pi32'          # folder containing bin\clang.exe
# Firmware for local testing: build\dx7\generated\FM1_OFFICIAL_OPEN.fwsc
powershell -ExecutionPolicy Bypass -File tools\sangeet\Build-Sangeet.ps1 -FirmwareOnly
# All-in-one workbench (flasher + simulator + tabla sample writer):
$env:FM1_SOURCE_URL = 'https://github.com/<you>/fm1-sangeet'
powershell -ExecutionPolicy Bypass -File tools\sangeet\Build-Sangeet.ps1 -Package
```

The workbench is `build\official-web\FM1-Official-Open-Source.html`. Open it in Chrome or Edge, connect the FM1 over USB, and use **Device update**. The V14 updater also supports returning to the original V15.
- If you are coming from another community firmware, first follow `00_Official_Stock_and_Bridges\README.md`: flash the Transit bridge or stock V15 before switching.
- Keep the FM1 powered during writes.

**Flash budget:** the FM1's 1 MB flash is shared by the firmware, M-VAVE's settings area and the 524 KB user area. M-VAVE's own V14 image leaves under 200 bytes free. Every Sangeet feature therefore has to fit in space saved elsewhere: compact raga and taal text, a smaller stored voice bank, and 39 voices built at startup as octave copies. The packager rejects any image that does not fit, so a too-large build cannot be flashed by mistake.

Do not edit anything under `sdk\`: the build refuses to run if the SDK files differ from `sdk\manifest.json`. All Sangeet changes are in `app\`, `web\synth\demo_bank.h`, `gen\` and `tools\sangeet\`.

### Linux/macOS preview and workbench build

`Build-Sangeet.ps1 -Package` downloads a 518 MB Windows WebAssembly compiler to build the simulator. `build_web_linux.py` builds the same page on Linux or macOS, either as a local preview or, with `--package`, as the all-in-one workbench around a firmware built on Windows:

```bash
# WASI SDK 27 from github.com/WebAssembly/wasi-sdk/releases
python3 tools/sangeet/build_web_linux.py . /path/to/wasi-sdk-27.0 build/sangeet-preview.html
python3 tools/sangeet/build_web_linux.py . /path/to/wasi-sdk-27.0 FM1-Sangeet-Workbench.html \
    --package build/dx7/generated/FM1_OFFICIAL_OPEN.fwsc <build_id from build/dx7/build-identity.json> \
    --source-url https://github.com/pgopaul/fm1-sangeet
```

`tools/sangeet/*.js` are headless tests:
- `projects_test.js` loads and plays every factory project;
- `analyze_voices.js` measures the loudness and decay of every voice;
- `harness.js` drives buttons and keys, and saves screenshots and WAV files.

## Changing the sounds

- **Voices:** edit `gen/voices.py`, a small DX7 design language with recipes for jawari plucks, bowed strings, reeds, flutes, harmoniums, bells and drums. Then rebuild the bank:

  ```bash
  python3 gen/make_bank.py gen/stock_fm_factory.inc app/fm_factory.inc gen/gains.json
  ```

  This rewrites `app/fm_factory.inc` and `app/sangeet_voices.h`. `gains.json` holds the loudness trims measured with `analyze_voices.js`.
- **Taals:** each project in `app/presets.c` is a short text recipe:
  - thekas use one letter per bol to save flash: `D` dha, `d` dhin/dhi/din, `N` na/ta, `t` tin/di, `U` tun, `T` te/ti/ra, `K` ke/ka/kat, `G` ge/ga, `h` ghe slide, `J` manjira, `+` together. Teentaal is `"DddD|DddD|DttN|NddD"`;
  - melodies are written in sargam without spaces, e.g. `"G-RSN,RG-MPDNDPM(GR)"`;
  - `(a b)` divides a matra, `-` holds the swara and `.` is a rest;
  - `'` and `,` mark the taar and mandra saptak.
- **Ragas:** edit the table in `app/raga.c`. It holds the scale mask, aroha/avaroha, thaat, time of day, Carnatic name and shruti table.
- **Tabla:** edit the stroke table in `web/synth/demo_bank.h`. It holds the modes, decays, pitch and glide of each stroke.

## Known limits and next steps

- **Flash is full:** new features have to replace something. The 32 removed stock voices, the six Carnatic-only ragas (Harikambhoji, Chakravakam, Shanmukhapriya, Abhogi, Revati, Amritavarshini), vadi/samvadi and the raga key lights were dropped to make room.
- **Rupak (7), Jhaptaal (10), Deepchandi (14) and Dhamar (14)** are not included. The FM1 sequencer only loops at 16/32/48/64 steps, so these need a separate taal player in the APP (planned). Thekas of 6, 8, 12 and 16 matras fit.
- **Meend and gamak:** the FM1 has no pitch wheel. The Hawaiian guitar, Sarangi, Vichitra veena and Carnatic violin use pitch envelopes and vibrato instead. A knob for pitch bend is planned.
- **Voices are first versions:** they are tuned for consistent loudness and decay, but nobody has listened to them on the hardware yet. Please tune by ear and send feedback.
- **A saved V14 DX7 library replaces the factory banks:** if you saved your own DX7 library under V14, it takes priority over these banks. Clear or overwrite it from the workbench to hear the Sangeet banks.
- **Older projects keep their own voices:** projects saved with older firmware keep their own voices and tuning.

## Licences

- **APP and Sangeet additions:** GPL-3.0 with the FM1 SDK linking exception (`LICENSE.md`).
- **Piano 1 voice and boot resources:** M-VAVE V15 material under Apache-2.0.
- **Engine:** `sdk/lib/libfm1_engine.a` is M-VAVE's binary engine under its own terms.
- **Details:** see `THIRD_PARTY.md`.
- **Tabla and manjira samples:** synthesized, not recorded.
- **Original SDK readme:** `README.SDK.md`.
