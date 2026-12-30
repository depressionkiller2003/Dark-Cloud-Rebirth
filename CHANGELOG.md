# Dark Cloud Rebirth changelog

These entries describe earlier Windows previews. See [the playtest guide](README.md) for current controls and save behaviour. See [credits](CREDITS.txt) for artwork and audio sources.

## 0.6.4 — Camera settings and journal covers

- Added separate distance presets and 60°–100° field-of-view sliders for centred exploration and over-the-shoulder lock-on. L1 or C previews the transition in Norune. Combat is still in development.
- Restored selectable book covers in a vertical stack. The centre book shows the journal details. Auto-Save stays above the ten manual journals.
- Enabled autosave for all profiles, including older profiles set to Off or Classic. Dark Shrine saves each minute and at completion.
- Fixed horizontal navigation between the graphics action buttons and the display confirmation choices.
- Skipped hidden 3D rendering behind opening screens and reduced repeated work for journal text, camera keys, lights and dialogue.

## 0.6.3 — Controller menu fixes

- Show “Cross = Select” on the main menu and separate button labels from actions elsewhere.
- Cross enters the first available setting. Up and Down stay within the panel, Left and Right adjust values, and Circle returns to categories. Borderless mode skips the locked resolution row.

## 0.6.2 — PlayStation controller support

- Added native Windows input and menu prompts for DualShock 4 and DualSense.
- Added controller shortcuts for the opening book, naming screen and Norune free camera.
- Options or P pauses and resumes Dark Shrine and Norune Preview. Share / Create displays a notice until Georama is available.

## 0.6.1 — Norune terrain preview

- Added a free camera for Norune with three approaches, a river crossing and animated water. New Game retains the existing story sequence.
- Moved the 15-second display rollback out of HUD drawing and guarded against an unavailable canvas during window changes.

## 0.6.0 — Dark Shrine source preview

- Capped menu rendering at 60 FPS while respecting lower limits. Render scale displays Auto for the engine default.

- Added the full Dark Shrine sequence with 13 dancers, automatic dialogue and 33 spoken lines across four characters.
- Added a shared autosave above ten manual journals. Confirmed save deletion now removes the selected save without creating a backup.

## 0.5.0 — 28 November 2026

- Updated the intro logo and added navigation, confirmation and cancellation sounds from the original menu sound bank.
- Added journal management with confirmation and a backup before removal. Later versions changed the deletion behaviour.

## 0.4.0 — 28 November 2026

- Redesigned the green stone naming screen with alphabet and symbol layouts, cursor editing, insert and overwrite modes, a character profile and name confirmation.

## 0.3.0 — 27 November 2026

- Added the original opening-book sequence and remastered naming presentation with a Toan portrait.

## 0.2.0

- Added the opening storybook.

## 0.1.0

- Introduced the title screen, menus and save journals.

### Early preview limitations

The 0.3.0 through 0.5.0 Windows x64 Shipping builds used Unreal Engine 5.8. These previews ended before the playable world. Early naming used English alphabet and symbol layouts without regional accented keyboards. Testing focused on controller compatibility, music looping and protecting occupied journals.
