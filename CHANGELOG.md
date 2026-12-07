## 1.1.0 — December 6, 2026

- One DLL targets Steam 1.5.97, 1.6.1170, 1.7.99/1.7.104 and GOG 1.6.1179.
- Added legacy SKSE loading, dynamic SE/AE support and Address Library format 5.
- Validate Sound native signatures, dispatch tables and writable hook objects before installing any hook. Log runtime and startup checks; retry unavailable prerequisites after loading.
- Preserve 1.0.3 skipped-breath handling, sound ID isolation, death-expression handoff, configuration and all 11 WAVs.
- Requires runtime-compatible AudioUtil with C API >=10300. The author reported a successful in-game test on December 7, 2026; other runtimes remain unverified.


## 1.0.3 — skipped breath sound-handle fix

- Intentional skips (busy mouth, dead player, adapter not ready, or exhausted token range) return a reserved adapter-owned no-op token instead of vanilla's -1 failure value.
- Subsequent SetInstanceVolume and StopInstance calls for that token are consumed by the adapter without touching Skyrim sound instances or AudioUtil handles.
- Vanilla -1, foreign sound IDs and original-audio fallback behavior remain unchanged. The existing death-mouth handoff is retained.
- Promotes the 1.0.3-test1 fix, confirmed working in game by the user on 2026-12-06.
- Full release includes the DLL, default INI and all 11 breathing WAVs; disable the test1 override and older versions when installing.

# 1.0.2 — corrected complete archive

- Includes all 11 required breathing WAVs. Fresh installs and MO2 Replace no longer require a setup script or files retained from an older installation.
- Includes original audio attribution and CC BY-NC-SA 4.0 notice.
- DLL version remains 1.0.2; gameplay code is unchanged from the previous 1.0.2 build.
- Retains the death-expression handoff introduced in 1.0.1.

# 1.0.1

- Hand off the player's AudioUtil mouth animation before stopping breathing audio on death.
- Prevent new adapter breaths on dead players.

# 1.0.0

- First public release: audio-synchronized Exhaustion breathing during combat and normal play.

