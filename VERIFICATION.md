# Exhaustion Lip Sync 1.1.0 verification

Based on the complete 1.0.3 release supplied by the user. The initial working main.cpp, Handles.h and DeathHandoff.h matched the archived 1.0.3 source. Handles.h, DeathHandoff.h, their original regression tests, and the INI are unchanged.

The universal build enables both SE and AE in CommonLibSSE-NG 13.1.0, includes Address Library v5 support and retains the per-object Sound native dispatch hooks. NativeFunctionBase documents dispatch at slot 0x16 on the supported SE/AE library layouts. The adapter checks all 23 copied virtual targets for executable memory, the full table including RTTI for readability, the object vptr for writable aligned storage, and the original Sound signatures before installing any hook. These checks cannot prove the engine ABI on an untested runtime.

Validation includes HandleIsolation, DeathMouthHandoff, RuntimeAndHookValidation and RuntimeLayouts. The compiled-DLL verifier checks x64 exports, 1.1.0 metadata, exact accepted versions, legacy Query behavior and unsupported/editor rejection. Supported-runtime Load is never called outside Skyrim.

The author reported a successful in-game test of 1.1.0 on December 7, 2026. The report does not independently verify each of the five target runtimes: Steam 1.5.97, 1.6.1170, 1.7.99/1.7.104 and GOG 1.6.1179. The earlier user-tested build was 1.0.3 on 1.6.1170. AudioUtil must independently support the chosen runtime and expose the required C API >=10300; this update does not modify AudioUtil.

For in-game verification: confirm the 1.1.0 startup line and three-hook validation/installation in ExhaustionLipSync.log. Test fatigue breaths, combat, skipped breaths when the mouth is busy, volume changes, death-expression handoff, and save loading. Check AudioUtil.log as well. A rejected startup must leave original Exhaustion sounds intact.

December 6, 2026: clean universal build completed; all four CTest checks passed. Compiled-DLL export/metadata and real Query acceptance/rejection checks passed. DLL SHA256: `7b2865b4b8a6db664821a76bcc0ad5fbd668e2afa9d22f1da3ecab4c43d127cf`.
