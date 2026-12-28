# FREEzzz LAST SIGNAL // CASE 07 — Realism Edition

An original, offline monochrome deduction game for M5Stack Cardputer ADV.
An isolated polar station is silent. Examine ten frozen events, gather 30
clues, assign names and outcomes to eight people, then identify the
person responsible for the sabotage. The final audit checks combined deductions;
it doesn't reveal individual wrong assignments. Save progress is automatic.

Portrait logical canvas 135×240, hardware rotation 0. Static one-bit framebuffer, with automatic native portrait/landscape software mapping. O flips the rendered image 180 degrees if needed. No M5Canvas allocation. Strict 1-bit black and white.
Ten full-screen original photographic memory scenes, 30 independently
resampled native close-ups and eight photographic dossier crops. There is no
grayscale on the device. Russian and German story, clues, dossiers, ending
and UI; L changes language immediately and remembers the choice.
No network, microphone or music required.

## Controls
- A/D: previous/next echo or dossier; E/Z: select clues, fields or timeline entries.
- Enter / Space: inspect or select; in the ledger, cycle the current choice.
- Q: previous choice in the ledger.
- J: case ledger; R: crew dossiers; M: chronological index; K: found clues.
- V: submit deduction audit (ledger); C: invert bitonal palette.
- L: RU/DE language; Del / G0: back; H: help.
- N on title: reset confirmation. Progress and language saved in NVS.

Use the generated M5Launcher application BIN, not a full-flash image.
Automated host simulator validates both languages, all clues and game endings.
No real device was used for the test. The original source frames are fixed
original generated photography; packed Art.h/DetailArt.h/ProfileArt.h are
sufficient to build offline. Photo converter expects the original assets in
the assets directory.
