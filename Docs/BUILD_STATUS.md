# 0.6.4 build report

The Windows Shipping build compiled in Unreal Engine 5.8. The installed executable matched the build output. The public tag contains source and documentation only.

- Verified the vertical journal layout in an isolated Windows session. The original save files were unchanged.
- Local logic checks covered all eleven slots, minute checkpoints, the four Options tabs, graphics button navigation and independent camera settings across all 41 FOV values.
- Compared camera key selection across 17,520 samples of the 292-second cinematic and 506 seek or loop cases. The optimised lookup matched the previous selection throughout.
- During the optimisation pass, brief 4K tests on one PC measured average total GPU usage falling from 99% to about 26% on the title and save-management screens. This measurement predates the vertical book layout and covers menus only.

Still to test on hardware: both camera views with a playable character, enemy target acquisition, and a full end-to-end playthrough with an older save. The current Norune preview uses a flying camera.

## 0.6.3 build report

The installed Windows shipping executable matched the build output. Local menu and simulated controller checks passed. A separate test of the menu logic covered category entry, VSync, borderless resolution, confirmation choices, audio values, Controls and Saving.

A live controller test is pending. Verify that Cross selects a setting, Circle returns to categories and applied settings persist after restart.

## 0.6.2 build report

The Windows shipping executable compiled and matched the installed copy. Menu and simulated controller tests passed locally, including button mappings, stick dead zones, held-button behaviour and reconnect handling.

Physical testing remains pending on DualShock 4 and DualSense. Verify hot plugging, single menu selections, pause and resume with synchronised dialogue, and camera movement in Norune Preview.

## 0.6.1 build report

The Windows package includes the title screen, Dark Shrine and mainland. Unreal cooked 1,231 packages with zero errors and nine existing Seda sword joint warnings. The subsequent HUD fix compiled successfully. The installed shipping executable matched the compiler output.

Live checks pending. Change display mode, allow the 15-second countdown to expire and check that the previous mode returns without a crash. Repeat with Keep changes and Revert. Enter Norune Preview and return to the title with Esc.

## 0.6.0 build report

The first source snapshot corresponds to the local full-cast Windows preview. Earlier versions are documented milestones. These results come from local build records, not a fresh Unreal run.

| Evidence | Result |
| --- | --- |
| ShrineFinalVoices / Package.log | Windows packaging succeeded with AutomationTool exit code 0 |
| JournalSlots / Tests.log | Six tests passed for cursor editing, name validation, profile round-trip, autosave, deletion and minute checkpoints |
| Opening content | 292 seconds, one lead and twelve supporting dancers. Flagg 11 lines, priest 15, Seda 1 and Dark Genie 6 |
| Local Norune checks | 35 FBX round trips and 59 texture maps checked. Both Blender projects reopened |

The menu limit and resolution controls still need a live GPU retest. Norune terrain integration and traversal remain in development. The Windows package ends after Dark Shrine.

## Local package fingerprint

The historical 0.6.0 full-cast ZIP had SHA-256

    18259a3acf7b09f9b41b2f0a71c5d14bc6a5eaa447c03bba3042eb22a02f2447
