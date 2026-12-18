# Saved pseudocode (REA / Ghidra 12.1.2) of the original Tekken8Overlay.dll

Each `<address>.c` is the REA `decompile` output for that function. Regenerate any of them with
`python3 -I tools/re/decompile.py <original Tekken8Overlay.dll> <address>`, or with the REA MCP
`procedure_pseudo_code` (see `../re-workflow.md`).

| file | function |
|---|---|
| 0x18003bd80 | Tekken8Overlay::FinishInitializingOverlay: component construction, page registration |
| 0x18003ea70 | MainWindow::Draw |
| 0x18006c8f0 | DisplaySettingsView::Draw ("Display Settings" page) |
| 0x180069270 / 0x180069d80 | DisplaySettingsView ctor / dropdown options and descriptions |
| 0x1800581a0 | MiscMenuView::Draw ("Misc" page) |
| 0x180058480 / 0x180058810 | BeginGroupPanel / EndGroupPanel |
| 0x180079770 | DropDownMenu::Draw |
| 0x18006ee10 | ModBaseView::Draw (Interpolation checkbox) |
| 0x18007a890 | FPSUnlockerView |
| 0x180021d60 | FOVChangerView |
| 0x18006d8c0 | DefaultFontChangerView |
| 0x18007bc20 | PerformanceStagesSettingsView |
| 0x18001f3d0 / 0x18001e560 | EngineFlagsView draw / EngineFlags ctor |
| 0x1800582a0 / 0x180057110 | NetworkLagView draw / ctor |
| 0x1800778c0 | AddConsoleModSettingsView |
| 0x180078b90 | CreditsView ctor |
| 0x180077bb0_0x180077940-credits | credits string builder + Credits ctor |
| 0x1800198b0 | DisplaySettings business ctor: signal wiring (fight-start re-apply) |
| 0x1800cee10 / 0x1800cee00 / 0x1800d0760 | ImGui::Text / TextUnformatted / Checkbox (used for identification) |

`rdata-strings.json`: every NUL-terminated string (at least 3 chars) in .rdata, keyed by VA
(`tools/re/index_strings.py`).
