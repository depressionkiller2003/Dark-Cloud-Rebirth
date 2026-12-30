# Dark Cloud Rebirth

An unofficial fan project built with Unreal Engine 5.8 for Windows. The current playtest covers the main menu, opening storybook, character naming and the fully voiced Dark Shrine. The 4-minute 52-second cinematic returns to the title screen. Norune Village is in development.

**v0.6.4 · Public source preview · Unreal Engine 5.8 · Windows x64**

[Release history](CHANGELOG.md) · [Build report](Docs/BUILD_STATUS.md) · [Development](Docs/DEVELOPMENT.md) · [Credits](CREDITS.txt)

This repository tracks the C++ project, menu tests, Windows tooling and mainland development scripts. The playable package, Unreal content, voice recordings, saves and raw build logs stay local. A checkout alone cannot run the game.

|Milestone|Delivered|
|---|---|
|0.1–0.2|Title screen, journals and opening book|
|0.3–0.4|Book sequence, portrait and editable naming screen|
|0.5|Menu audio and journal management|
|0.6|Dark Shrine, timed dialogue, 33 voice cues, autosave and display controls|
|0.6.1|Norune terrain preview and display-mode rollback fix|
|0.6.2|DualShock 4 and DualSense controls on Windows|
|0.6.3|Clearer prompts and controller navigation in Options|
|0.6.4|Camera profiles, vertical journal covers, always-on autosave and opening optimisations|

## PlayStation controllers on Windows

DualShock 4 and DualSense use Windows DirectInput. Physical controller testing is pending.

|Action|Control|
|---|---|
|Navigate, confirm, go back|D-pad or left stick, Cross, Circle|
|Turn pages or move the name cursor|L1 / R1|
|Erase a letter or finish naming|Square / Triangle|
|Pause or resume Dark Shrine and Norune Preview|Options|
|Move and look around Norune|Left and right sticks|
|Descend, rise, accelerate|L2, R2, hold R1 or L3|

In **Options**, press **Cross** to enter a category. Up and Down select a row. Left and Right adjust the value. Choose **Apply graphics** to keep graphics changes or **Save & back** for audio and camera preferences. Use Left and Right to switch between Apply and Back or Keep and Revert. Circle returns to the categories. Borderless mode uses the desktop resolution.

In **Options → Camera**, choose Close, Standard or Far and adjust the 60°–100° field of view independently for each view. Exploration starts centred at Standard and 80°. Enemy lock-on starts over the right shoulder at Close and 70°. Choose **Save & back** to keep your settings. Press **L1** or **C** in Norune Preview to switch between the two views without a target. The preview still uses a flying camera rig. Cinematics keep their own framing.

Share on PS4 and Create on PS5 are reserved for Georama. They currently display a notice in Norune Preview.

## Play the local build

Run **DarkCloudRebirth.exe** from the project root. Keep the two game folders inside **Distribution → Latest Game → Windows** together. The launcher needs both DarkCloudRebirth and Engine.

Select **New Game**, choose an empty journal, read the book and confirm a name. To watch just the cinematic, use **Mini Builds → Test Dark Shrine Standalone.cmd**.

Select **Norune Preview** to explore the unfinished terrain independently of the story. Look with the mouse, fly with WASD, ascend with E, descend with Q and accelerate with Shift. Esc returns to the title. The preview leaves journals unchanged.

Each book is a save slot. Scroll vertically through the shared autosave and ten manual journals. The centre cover displays the save details. Press Cross or Enter to select it. Autosave is always on. The cinematic saves every minute and at completion. Deleting a save requires confirmation and creates no backup.

## Playtest checklist

1. Check the intro chime, menu transition, music loop and volume controls.
2. Try mouse, keyboard and controller. Resize the window and check labels and click targets.
3. Cancel name confirmation and check that no journal was created. Confirm a name, restart and verify that it persists and other journals are unchanged.
4. In Norune Preview, use L1 or C to check both camera views. Change one FOV, restart and verify the other view kept its value.
5. Check the dialogue bubbles, voices and return to the title screen. Test resuming an unfinished autosave.

If files are missing, extract the full Windows package and keep its directory structure intact. For missing journals, check the Windows account and the test profile used. Report the build, Windows version, GPU, resolution, input device, exact error and steps to reproduce it.

See [distribution notes](Docs/DISTRIBUTION_RIGHTS.md) before sharing project materials.
