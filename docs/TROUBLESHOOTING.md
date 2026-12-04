# Troubleshooting

| Symptom | What to check |
| --- | --- |
| The application will not start | Extract the complete Windows x64 ZIP and run `soh.exe` from the extracted writable folder. Verify the archive checksum and the included `logs` folder. |
| Missing game data | Put a supported player-supplied `oot.o2r` or `oot-mq.o2r` beside the executable or follow the extractor prompts. Keep the included `soh.o2r` in place. |
| Game archive rejected or layout unavailable | Recheck the supported game data and Original/Master Quest archive names. Regenerate the necessary archive from your supported ROM through setup. |
| Controller does not respond | Connect it before launch, select and map it in the controller settings, then test ordinary gameplay inputs. A menu chord must be assigned separately. |
| SoH menu shortcut was lost | Try Escape or the assigned chord. Use Ctrl+Shift+F12 for shortcut recovery at the title screen or File Select. Seed Spoiler Protection blocks ordinary menu recovery during active gameplay. |
| A mod changes or breaks the display | Test with a clean extracted copy first. Reintroduce compatible mods one at a time. Optional texture and animation mods ship separately. |
| Initial startup or pause hitches | A first-use hitch is a known limitation. Compare later openings and report repeatable freezes with the renderer, layout, mode and scene. |
| Settings appear unexpected | Check the last applied preset and active protections. Compare against a fresh profile and preserve your current configuration before replacing any settings. |
