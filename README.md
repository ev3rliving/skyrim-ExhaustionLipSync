# Exhaustion Lip Sync 1.1.0

Audio-synchronized player breathing for Exhaustion SE 4.1, including combat.
One DLL targets Steam Skyrim 1.5.97, 1.6.1170, 1.7.99/1.7.104 and GOG 1.6.1179. The author reported a successful in-game test of 1.1.0 on December 7, 2026; the full runtime matrix has not been tested.

## Install or update

1. Install Exhaustion SE 4.1, an AudioUtil build exposing C API >=10300 compatible with your runtime, matching SKSE64 and Address Library, with their requirements.
2. Close Skyrim. Install this ZIP through MO2 or your mod manager and enable it. Disable older Exhaustion Lip Sync versions AND the 1.0.3-test1 DLL-only override so only the release DLL is active. Reapply any custom INI settings after updating.
3. Keep Exhaustion.esp enabled and AudioUtil lip-sync enabled. Launch through SKSE.

All 11 breathing WAVs are INCLUDED under Sound/FX/ExhaustionLipSync. No setup script, manual extraction or copying from an old version is required. MO2 Replace or a fresh installation now includes the required audio. For manual installation, copy SKSE and Sound into Skyrim's Data folder.

This remains an add-on: the original Exhaustion mod and AudioUtil are required. There is no new ESP or Papyrus script. No Nemesis/OAR generation is needed. Vortex deployment has not been tested in this installation.

## Behavior and compatibility

Exhaustion controls health, stamina and magicka thresholds, sex selection, timing and volume. This add-on routes player breaths through AudioUtil. Breaths yield when AudioUtil reports the mouth busy. Combat is supported.

On player death, the adapter hands mouth ownership back before stopping its channel, avoiding its normal lip-animation fade/reset. A temporary five-second claim prevents AudioUtil lip-sync during that handoff; a rapid resurrection can briefly defer mouth movement. Living bleedout is unaffected. Separate expression-writing mods such as PC Head Tracking or CEE can still require their own compatibility patches. Those patches are not bundled.

Conditional Expressions/CEE may compete for facial morphs. Test breathing/fatigue and pain effects individually; muting their audio alone does not stop their facial animations. No universal facial-mod compatibility is promised.

This adapter targets the exact runtimes listed above; future unknown runtimes and VR are rejected. AudioUtil and all other dependencies must independently support your game runtime. The copied original breaths are in a private folder; original sound replacers and sound-descriptor edits are not automatically inherited. AudioUtil settings can affect the resulting phonemes, volume and facial movement.

## Settings and troubleshooting

SKSE/Plugins/ExhaustionLipSync.ini (restart after edits):
- Enabled=1 enables the adapter.
- ObserveOnly=0; set 1 to leave original audio calls unchanged for diagnostics.
- YieldWhenMouthBusy=1 allows other registered mouth performances priority.
- Verbose=0; set 1 for per-breath logging.

Exhaustion's MCM controls resource conditions and volume. SkyUI is needed for that MCM. For reports include runtime/dependency versions, facial mods, reproduction steps, ExhaustionLipSync.log and AudioUtil.log from Documents/My Games/Skyrim Special Edition/SKSE.

## Version 1.1.0

Adds legacy SKSEPlugin_Query loading, SE/AE runtime selection, Address Library format-5 support and checks for all three Sound native hooks. If prerequisites or validation fail, the adapter logs the reason and leaves Exhaustion unchanged; loading a save or starting a new game retries installation. Audio routing, skipped-handle isolation and death-mouth handoff from 1.0.3 are retained.

Offline checks cover original handle/death behavior, runtime routing, hook memory validation and compiled DLL metadata/Query acceptance. The author reported no problems in their in-game test of 1.1.0. This does not verify engine ABI or behavior on every targeted runtime. Test breathing, combat, death and save loading on your runtime. Check ExhaustionLipSync.log for successful hook installation.

## Previous version 1.0.3

Fixes invalid sound-handle handling when a breath is intentionally skipped. Skips now return an adapter-owned no-op token so subsequent volume and stop calls are safely consumed. Original-audio fallbacks and foreign sound IDs retain their existing behavior. Death-expression handoff is retained.

The user confirmed the 1.0.3-test1 fix in game on 2026-12-06. Release promotion changes only the startup version label in the C++ source; the fix is unchanged. Offline regression tests and final archive audio verification are run for the release. All 11 WAVs are included; no setup script is required.

## Credits and bundled audio

Exhaustion: Isoku / Step Modifications.
Exhaustion SE port: ToosTruus.
AudioUtil: crajjjj.
CommonLibSSE-NG and spdlog contributors: dependency notices included.
Developed with OpenAI Codex assistance.

The 11 original breathing WAVs are redistributed byte-for-byte from Exhaustion SE 4.1, relocated into Sound/FX/ExhaustionLipSync. They remain under CC BY-NC-SA 4.0. See distribution/licenses/Exhaustion-audio.txt in the source repository (licenses/Exhaustion-audio.txt in the install archive) for attribution, license and source links. Do not apply permissions to these assets that restrict their existing license. No endorsement by the original authors is implied.

Sources:
https://www.nexusmods.com/skyrim/mods/48172
https://www.nexusmods.com/skyrimspecialedition/mods/22752
https://www.nexusmods.com/skyrimspecialedition/mods/186249
https://creativecommons.org/licenses/by-nc-sa/4.0/

## Building

Use an x64 Visual Studio 2022 developer shell with Windows SDK, CMake 3.24+ and Ninja. Run `./build.ps1`; dependencies are included under `dependencies`. The optional `-ToolRoot` argument supports the existing portable development toolchain. The universal build uses `build-universal`, separate from the old 1.0.3 build.

Run `python verify_compatibility.py` with Windows Python and `pefile` installed to check exports, metadata and actual Query acceptance. It never calls supported-runtime Load outside Skyrim. `./package-release.ps1` creates the full install archive and checks every included WAV against the audio manifest.

CommonLibSSE-NG 13.1.0 source snapshot: `12d61f3c39f7d4ba1b1ab543df2bca0e613dc747`. Full GPLv3 text and CommonLib exceptions are included with corresponding dependency sources. Audio retains its separate license.
