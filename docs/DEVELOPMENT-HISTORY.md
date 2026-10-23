# Big Text

An experimental PC Skyrim SE/AE accessibility mod that magnifies UI text for players with low vision. Default magnification is **125%**, adjustable from **100% to 250%**. It enlarges fonts and gives text boxes additional height, preserving existing fonts, translations and rich text. Horizontal constraints may still fit text below the requested size. It does not replace Bethesda interface assets.

**Status:** native SKSE plugin implementation; in-game testing is required before release. A successful build or unit test does not establish game compatibility or accessibility. See [the test checklist](docs/TESTING.md).

## Requirements and supported target

- Windows x64, Skyrim Special Edition **1.5.97**, Anniversary Edition **1.6.x**, **1.7.99**, or **1.7.104**. These are development targets, not a verified compatibility matrix.
- [SKSE64](https://skse.silverlock.org/) matching the exact game executable version.
- [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444), with the database matching that executable (SE for 1.5.97, AE for 1.6.x/1.7.x). Version 0.2.5 supports the format-5 database used by 1.7.99/1.7.104.
- Microsoft Visual C++ v14 x64 redistributable, at least as recent as the compiler used to build the DLL (the local build uses Visual Studio 2026).

**The 0.1.x builds rejected Skyrim 1.7.x during load.** Version 0.2.5 updates CommonLibSSE-NG, plugin compatibility metadata and the runtime guard for 1.7.99/1.7.104. Use SKSE 2.3.1 for 1.7.104. Unknown later versions are rejected with an explicit message. Original/Legendary Edition, VR, consoles, Game Pass and Epic releases are not targets. SkyUI is optional; see its compatibility notes below.

Version **0.2.0** had an incorrect structure-compatibility declaration and was rejected by SKSE as “only compatible with versions earlier than 1.6.629.” **0.2.1 fixed that metadata**; the project includes a regression test that inspects the finished DLL against SKSE's post-629 and Address Library format-5 requirements. This checks loader declarations, not in-game behavior.

## Install

1. Install the matching SKSE64 and Address Library prerequisites.
2. Build the project below, or use the locally generated `dist/BigText-0.2.26-experimental.zip` when supplied.
3. Install that ZIP through Mod Organizer 2 or Vortex. Its root contains `SKSE/Plugins`, which belongs under the game's `Data` directory. For manual installation, copy the archive's `SKSE` folder into `Data`.
4. Launch Skyrim through SKSE. Start with a test save and a modest text size.

No ESP, Papyrus scripts, MCM, or save-game records are used. Close Skyrim and disable this mod in your manager to uninstall. For manual uninstall, remove only `Data/SKSE/Plugins/BigText.dll` and `BigText.ini`.

## Controls

| Key | Action |
| --- | --- |
| F6 | Reduce magnification by 10 percentage points |
| F7 | Increase magnification by 10 percentage points |
| F8 | Toggle original size / configured magnification |
| F10 | Reload settings from the INI |

In 0.2.6, after F8 shows original size, F7 starts from 100% (110% with the default step), and F6 stays at 100%. An adjustment discards the previously remembered size. Pressing F8 twice without an adjustment still toggles back to that remembered size.

Changes take effect on the next UI refresh, normally on the 16ms timer while the movie is advancing. F6/F7 size changes and the F8 toggle are saved automatically to `Data/SKSE/Plugins/BigText.ini`, so the next launch restores the last selected size and toggle state. Other settings and key bindings are preserved. A notification reports write failures. Mod managers may redirect this file or replace it during redeployment. `Scale=1.50` means 150%. F10 reloads the INI values.

Shortcuts are configurable DirectInput scan codes; set a key to `0` to disable it. They are not consumed, so remove conflicting game or mod bindings. Controller users can configure the INI or map a controller button to a shortcut; there is no native controller settings screen.

The `[Menus]` section contains multipliers for subtitles, HUD, dialogue, inventory, magic, barter, containers, journal, books, and other movies. For example, `Scale=1.25` with `Dialogue=1.20` yields 150% dialogue-menu text. The combined result is capped at 250%. Set a category to `0` to restore its original size. Movie category detection uses the movie URL; renamed custom movies fall under `Other`.

### Separate sizes for each area (0.2.19)

Use `[TextSizes]` for independent percentages. `0` inherits the global size and existing `[Menus]` multiplier; `100` means original size, `150` means 150%, up to `250`. For example:

```ini
[TextSizes]
Books=175
SkyUI=125
Inventory=150
MessageBoxes=150
MainMenu=125
```

Other available keys are `HUD`, `Dialogue`, `Magic`, `Barter`, `Container`, `Journal`, `Map`, `Skills`, `Subtitles`, and `Other`. `Books` covers books/notes using the book movie. `SkyUI` overrides recognized SkyUI item menus and tabular lists; it takes precedence over `Inventory`, `Magic`, `Barter`, or `Container` for those menus. It does not target every third-party MCM panel. `MessageBoxes` includes fast travel, while `MainMenu` covers the title screen and its load preview.

F6/F7 save changes to the global size; explicit percentages stay fixed. F8 toggles all areas back to original size, and F10 reloads INI edits. Existing `[Menus] Book` and other multipliers continue to work when the corresponding percentage is zero. Edit the game's `Data/SKSE/Plugins/BigText.ini` (or the active mod-manager copy); updates to the supplied example INI do not override an already installed copy automatically.

## Subtitles

**Conversation subtitles and ambient speech subtitles are explicitly targeted.** In Skyrim's Settings > Display, enable both Dialogue Subtitles and General Subtitles. This mod resizes existing subtitles; it does not enable them or change their timing.

`[Menus] Subtitles=1.00` follows the global size (125% by default). Set it to `1.20` for 150% subtitles with the default `Scale=1.25`. This setting overrides the HUD/Dialogue multipliers for recognized subtitle fields, so you can leave other HUD text at original size with `HUD=0` and still enlarge subtitles. Set `Subtitles=0` to keep subtitles at original size. F6/F7 adjust the global size, F8 restores original sizes including subtitles, and F10 reloads the INI.

The implementation probes `SubtitleText` in both menus and `SubtitleTextHolder.textField` in the HUD, before general text traversal. These names are documented in the [HUD source](https://github.com/Mardoxx/skyrimui/blob/master/src/hudmenu/HUDMenu.as) and [dialogue source](https://github.com/Mardoxx/skyrimui/blob/master/src/dialoguemenu/DialogueMenu.as). Shared references are visited once. Custom UI mods that rename these fields may fall back to the movie's general scale. Multi-line subtitle fitting and dialogue/HUD transitions still require in-game verification; long lines may be fitted below the requested size.

## 0.2.5: repeated-growth fix

0.2.4 mishandled Skyrim's integer font-size readback: a request such as 22.5 returned 22, was marked unsuccessful, and could be captured as a new original size on the next timer tick. This caused some text to grow repeatedly to 127 points without input while other fields remained stable.

0.2.5 sends whole-point sizes, records actual readbacks, saves original sizes before writing, and retains those originals for unchanged text even after a partial failure. Clamped rich-text runs retain separate original sizes for F8 restoration. Text-box heights and SkyUI properties also track actual readbacks to avoid rounding drift. Tests include 1,000 redraws, size changes, clamping, failed readbacks and restoration.

Fully exit and restart Skyrim when updating from 0.2.4: the old session has already lost some original sizes. One initial change from authored size to the configured size can occur on the first 250-ms refresh; continued growth without input is a bug. In-game visual/layout verification of this version remains pending.

## 0.2.7: compact widgets and book caches

The HUD activation prompt (name, key image, divider and statistics), item cards, inventory footer statistics and recognized button rows resize as complete groups. This preserves their internal spacing and includes keyboard/controller symbols, backgrounds and relevant meters. Their descendants are excluded from the font pass to prevent double enlargement. Standalone CrossPlatformButtons also resize as complete controls. Unknown custom UI structures may still need adapters. At very high scales, separate enlarged groups can still collide or exceed the available screen area; visual verification is required.

The blanket vanilla-list recalculation introduced in 0.2.7 is removed in 0.2.8 because it could hide choices in small fixed-height lists. SkyUI tabular lists retain their existing adapter.

Book.swf now uses the Book category and explicitly visits every cached clip in BookPages, including pages outside the open spread. The hidden ReferenceTextField and its source clip are excluded so the pagination source and newly duplicated pages do not inherit previously resized fonts. Each cached or newly created page receives the current size on the next timer pass. This fixes traversal and consistency; it does not repaginate books for larger fonts, and page bounds still need testing.

These adapters were inspected against the upstream Skyrim UI and SkyUI ActionScript sources. No game SWFs are included or replaced. Tests cover common-anchor spacing, restoration, cached and newly generated page traversal, and exclusion of the pagination reference. In-game acceptance is pending.

## 0.2.8: quest detail viewport and missing Quit choices

At an enlarged Journal size, the right quest pane uses one shared viewport for its title, description, objective heading and objective rows. Scroll using the mouse wheel over that pane, drag/click its full-height scrollbar, or press Page Up/Page Down. Selecting an objective with keyboard/controller navigation brings that row into view. The left quest list stays in place. Changing quest or size resets the detail offset; F8 restores the native layout and scrolling.

The title and description are displayed in dedicated wrapped text fields, with native objective renderers retained for interaction. The adapter clips all components to the same viewport and preserves their relative offsets. Additional native objective rows are cloned when needed (up to 256 objectives). New display clips are excluded from the generic resizer so they cannot enlarge twice.

The global vanilla-list invalidation pass has been removed. In the PC Quit menu, the entire choice panel is scaled as a unit so its two native rows retain their original layout capacity. This targets the regression where Desktop disappeared after enlarging rows inside the original-height list. Existing confirmation actions are unchanged.

Build and regression checks pass, but the new masking, input handling, scrollbar, objective clicks and Quit choices still require in-game verification on vanilla and SkyUI. Other custom UI layouts may need separate adapters.

## What to expect

Version 0.2.4 removed the unsupported `fontScaleFactor` dependency. Logs from the user's Skyrim 1.7.104 showed that property was unavailable, causing 0.2.2 and 0.2.3 to return without modifying any text. Earlier speculation that fitting alone caused the no-op was incorrect.

The resizer now reads character-range `getTextFormat().size`, changes only size through `setTextFormat(begin, end, format)`, and reads it back before reporting success. Mixed-size rich text keeps separate size ranges; other formatting is preserved. Text-format changes are cached, with bounded traversal when discovering mixed-size runs. F8 restores stored sizes and box heights. Dynamic text replacements and new menus are revisited.

Outside the grouped widgets described below, horizontal positions, widths and transforms stay unchanged. Fields get additional vertical space; fitting remains available for constrained fields. The journal adapter uses the shared detail viewport described below while enlargement is active. SkyUI tabular lists retain their separate font/row-height adapter.

**This remains experimental.** Long text can still fit below the requested size when it reaches available width or journal height limits. Other fixed menus can overlap at large sizes because not every layout has a spacing adapter. Books retained their original pagination in this build (superseded: the plugin now repaginates enlarged books through `BookRepagination.cpp`); arbitrary menu reflow is not solved. Static text and images are resized only when inside a recognized grouped widget; other unexposed content remains unchanged. Highly complex formatting can exceed the traversal budget and is skipped.

The log now records `TextFormat resize: applied=..., requested=..., firstGlyphSize=...` after a requested scale changes. `applied=true` means font-size writes passed readback checks, not that the entire screen was visually validated. Build/unit tests do not establish actual in-game appearance.

## SkyUI compatibility

Version 0.2.5 retains the source-informed adapter for SkyUI's `TabularList`/`ListLayout` item lists (inventory, magic, barter and container menus, and matching crafting lists). It adjusts text font size, text-field height, row spacing and the visible-row count, then asks SkyUI to refresh its own scroll bounds and selection hit areas. Shared default TextFormat objects are cloned before changing them, and the general font-resizing pass skips these lists to prevent double magnification. Changing columns/categories causes the adapter to apply the current size to the rebuilt layout.

Column widths and sorting-header text are preserved, so long names can still truncate. SkyUI's status icons may grow with the row height through SkyUI's own renderer. MCM and non-tabular screens use the bounded font resizer; actual enlargement depends on available space. No SkyUI SWF, scripts, config files or version checks are replaced. Other UI overhauls and custom forks need separate validation.

The adapter was reviewed against upstream [SkyUI source](https://github.com/schlangster/skyui/tree/835428728e2305865e220fdfc99d791434955eb1/src/Common/skyui/components/list). **In-game SkyUI compatibility is not yet verified.** Check scrolling, mouse/controller selection, search, column sorting and F8 restoration before relying on this build. Existing SkyUI font settings remain the starting size; Big Text multiplies them.

If a menu becomes hard to use, press F8, reduce `Scale`, or exclude its category with `0` and press F10. Start around 125–150%; validate each menu with your resolution, language, and UI mods.

## Build from source

Install Visual Studio 2022 or 2026 with **Desktop development with C++**, a Windows SDK, Git, and CMake 3.24+ (a CMake version supporting your Visual Studio generator). From a developer PowerShell:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --component Mod --prefix dist/package
Compress-Archive -Path dist/package/* -DestinationPath dist/BigText-0.2.15-diagnostic.zip -Force
```

The first configure downloads pinned CommonLibSSE-NG, DirectXTK, spdlog and rapidcsv sources. No game installation is needed to compile. To build only the engine-independent tests, configure a separate directory with `-DBIGTEXT_BUILD_PLUGIN=OFF`.

## Troubleshooting and implementation

Check `Documents/My Games/Skyrim Special Edition/SKSE/BigText.log` (the SKSE-provided location may differ by edition/profile), plus `skse64.log`. A timer installation warning means that movie was not registered successfully. An unsupported game version is rejected before plugin logging starts; inspect the SKSE log in that case.

The plugin installs a native callback using each movie's ActionScript `setInterval`. All GFx operations run through that movie callback. Settings are protected with a mutex; the input event handler only changes settings. Each pass traverses display members with cycle detection, a depth limit of 32 and a 4,096-object budget. Metadata lives on each field and is destroyed with the movie; no persistent movie references or game hooks are retained. Bounds protect traversal but can leave very large UI trees partially unmodified. Polling performance needs measurement in-game.

Built on [CommonLibSSE-NG](https://github.com/alandtse/CommonLibSSE-NG/tree/39f9d07a6ffabea8fb559eee87ab7d27cd463e8a). This updated library is GPL-3.0-or-later with its supplied exceptions; the linked DLL is distributed under those terms. Original project code remains MIT licensed. The corresponding-source archive includes the project and pinned dependency sources. Dependency licenses and exceptions are included in the packaged docs. Skyrim and its assets belong to their respective owners; this project includes no game assets.














## 0.2.9: native quest scrolling and confirmation choices

The quest detail viewport now uses the same native `gfx.controls.ScrollBar` as the Stats page, including its arrow buttons, track and draggable thumb. It scrolls the title, description and objectives together. Mouse wheel, Page Up/Page Down and right-stick scrolling are supported; F8 restores the original objective scrollbar and listener. Other native menu lists retain their existing scrolling behavior.

System confirmations (including load and quit) resize the entire prompt and its Yes/No controls together. Enlargement is capped by available panel space, so a confirmation may be smaller than the requested text percentage. Native choice visibility and input handlers are preserved.

Build and automated regression checks pass. Native scrollbar interaction and confirmation rendering still require in-game verification; these tests do not launch Skyrim.

## 0.2.10: start-menu prompts, quest scrolling and footer date

Start-menu load/delete/new-game/quit prompts use a separate adapter for their message clips and shared Yes/No row. They enlarge around the button row's bottom edge so choices do not grow below the screen. Journal confirmations retain their fitted panel adapter.

The quest scrollbar is on the left edge of the detail pane. While enlarged, its range is detached from the native objective list's range updates and visibility timer. Replacing an objective data array alone no longer resets the scroll offset. The original scrollbar connection is restored by F8. Both the public objective accessor and native backing array are supported.

Footer dates scale as complete fields anchored to their bottom-right corner, keeping the right edge fixed instead of enlarging fonts inside a fixed-width field. Automated checks cover array discovery and anchor calculations; actual game rendering and scrolling remain unverified.

## 0.2.11: wheel input and resize timing

Quest-detail wheel input now comes from SKSE mouse-wheel events, dispatched on the UI thread only to an active, visible quest pane under the pointer. The scrollbar's separate wheel listener is suspended while this adapter is active to avoid double scrolling; native dragging remains in place. F8 restores native listeners.

Resizing now runs from a dedicated movie clip's onEnterFrame callback instead of a 250ms timer. The menu's own frame handler is preserved. A 16ms timer is used only if the frame callback cannot be installed. This removes the deliberate quarter-second wait; text assigned later in a frame may still need the next frame to update. Performance and visual timing need in-game verification, especially in large inventories and books.

## 0.2.12: map labels and bottom-bar layout

Map marker names and the marker-description flyout now scale as complete widgets. Their native expanding text fields and Item/Value spacing are excluded from the generic fixed-width text pass, preventing enlarged names from being truncated inside their original boxes.

At enlarged sizes the map footer places the date above the controls, packs visible buttons with spacing, and wraps controls upward when the row is full. Button symbols and labels scale together. A single unusually wide button is capped to the row width. F8 restores the original positions and scale.

Build and automated tests pass; map rendering, local/world map switches, controller buttons, long labels near screen edges and mouse hit targets still require in-game verification.

## 0.2.13: fast-travel frame and map-name fallback

The general message box (including fast travel) scales its complete parent: background, message, divider and choice buttons retain their native relative layout. Individual text resizing is bypassed for this subtree. When Stage dimensions are available, enlargement is capped to fit the screen.

Unwrapped dynamic map fields now explicitly expand horizontally instead of retaining a fixed-width box. Reset restores their original sizing policy. Map-description identification also uses its title and description-list members rather than a method lookup. This targets place names still cropped in 0.2.12.

Regression tests cover expandable field policy and restoration; rendered dialog buttons and long names still need in-game verification.

## 0.2.14: crash mitigation and animated map labels

After a reported crash on accepting or cancelling fast travel in 0.2.13, generic MessageBox movies are excluded from resizing. This intentionally restores native-size fast-travel dialogs. The crash cause has not been confirmed: no crash dump or matching Windows error report was available locally. This is a mitigation requiring in-game verification, not a confirmed crash fix.

The injected onEnterFrame clip is removed. Other movies use a 16ms timer so resizing does not add a clip to the display list during menu destruction. Map marker containers keep their native animation transforms; only text fields resize. This avoids retaining a zero scale captured during a marker reveal animation. Expandable map-field sizing remains enabled.

## 0.2.15 diagnostic: capture the original access violation

This build retains 0.2.14 behavior and does not claim to fix the fast-travel crash. It registers a vectored exception observer and writes up to four access-violation minidumps per Skyrim process into the SKSE log directory, named BigText-access-PID-N.dmp. A separate worker writes each dump while the faulting thread waits, preserving the original context. Exception handling then continues unchanged. Dumps stay local.

A standalone regression test raises a handled access violation, verifies the dump contains the correct exception code and thread, and verifies the application's own handler still runs. Native-size generic message boxes remain excluded from resizing. This diagnostic feature should be removed once the crash has been diagnosed.

## 0.2.16: avoid broad map-member enumeration

Two 0.2.15 captures show the same null dereference in Skyrim's Scaleform value conversion, called by `GFxValue::VisitMembers` in the standalone-button scan inside `ResizeWidgets`. The failure occurs before our visitor receives the member. Filtering inside that visitor cannot prevent it.

The map now bypasses the generic recursive traversal entirely. A dedicated adapter reads authored label paths and current marker clips through `getInstanceAtDepth`, including markers moved to the top depth by hover. It never enumerates arbitrary map members or traverses inside footer buttons. Removed clips are not retained between refreshes. Marker text still expands and the footer retains its grouped scaling and layout. Custom map replacements with different field names may need a separate adapter.

Regression coverage checks sparse depths, removed aliases, live replacement, world/local text and the footer. This is an evidence-based crash fix candidate; it still needs in-game testing of Yes, No and Place Marker, repeated map openings, and local/world switches. Generic message boxes remain at native size. The local exception capture remains enabled for this experimental validation build, and the build now produces a matching PDB for diagnosing any further failure.

## 0.2.17: remember size and adjust inventory/skills layout

The user confirmed the 0.2.16 fast-travel fix works. Its targeted map traversal is retained.

Keyboard adjustments now save Scale and Enabled immediately, including original-size mode. This starts with the next adjustment made using 0.2.17; older session-only selections cannot be recovered. Persistence tests check readback and preservation of unrelated settings.

Inventory item cards and player-information groups now anchor to their actual visible bounds rather than assuming artwork begins at the clip origin. The skills carousel scales its spacing and labels together. Its description card grows upward, with clearance above the bottom bar. Header/footer groups preserve internal spacing and have a width cap; the carousel shows fewer neighbouring skills at larger sizes. These visual changes still require in-game checks at several sizes, with different items and when rotating skills or entering a perk tree. Diagnostics remain enabled for this experimental build.

## 0.2.18: centre item cards beneath the preview

0.2.17 still held the item card's right edge fixed, which shifted its centre left as magnification increased. Item cards now scale around their original horizontal centre while retaining their bottom anchor. Footer information retains its right anchor. A regression checks centre preservation at 100%, 125%, 150% and 250%, including artwork with a nonzero local origin. The 3D model itself is not moved. In-game alignment still needs visual confirmation.

## 0.2.19: stable cards, area settings and dialog layouts

Item-card bounds are captured from the original transform and reused instead of measuring the transformed card every refresh. Changing the card's timeline frame (for example weapon to apparel) captures that layout separately. Empty initialization frames are retried. A regression exercises 10,000 refreshes, size changes, reset, and item-frame changes.

Fast-travel/message-box resizing is restored through a dedicated path that scales the complete `MessageMenu` parent, including background, labels and clickable buttons, capped to fit the screen. This path never enumerates arbitrary dialog members, and the separate map traversal that fixed the crash is retained. Custom replacement dialogs without this named parent remain untouched.

The title-screen news heading/body reflow within the space above the promotion button; its frame, label and key remain a group. Save preview name, play time and date stack within their column, with the preview image reduced where needed to make room. News and save metadata may use a smaller scale than requested when space is insufficient. These adapters use the named objects verified in the installed 1.7.104 assets and need in-game visual confirmation, especially on other UI replacements.

The new `[TextSizes]` section above provides independent percentages. Existing INI values are preserved when adding these options to the installed copy. The local diagnostic capture is still enabled while these dialog changes are tested; dumps are not included in the distribution.

## 0.2.20: notification glyphs and menu spacing

Quest notifications now enlarge their native parent rather than resizing the individual animated letter fields. This preserves the glyph boxes and the spacing calculated by Skyrim. The announcement is fitted to the visible screen width for long names. Character-creation categories and slider labels receive a dedicated layout so enlarged text has space above the controls.

Save previews resize the loaded screenshot together with its frame, preserving space for the player name, play time and date. The title-screen promotion is kept clear of the load panel. Inventory cards keep their original centre and fit within the space between the inventory list and the screen edge; their magnification can therefore be smaller than requested when that space is full. The 3D preview is not moved.

These changes require in-game visual and interaction checks. The safe map/message-box paths and saved INI settings are retained.

## 0.2.21: vertical selection alignment and journal button prompts

Vanilla centred vertical lists now enlarge as a complete group around the native centre row. This keeps the title-screen, journal category and inventory lists aligned with their fixed selection indicators, while preserving native row spacing, item icons and mouse hit regions. A vertical mask keeps bordered lists inside their authored top and bottom edges while native scrolling brings each entry through the centre. The adapter claims these lists before individual fonts can be enlarged during initialization, and leaves SkyUI tabular lists to their existing layout. Large sizes show fewer neighbouring entries; long names still need in-game checks against horizontal panel edges. Custom centred lists with their own dynamic masks need a separate compatibility check.

The journal footer claims its complete button row before the quest-page aliases can resize it. Keyboard/controller symbols align with the label's line metrics, and a newly created symbol gets its own reset baseline when the input device changes. The update preserves existing INI settings and the separate map/message-box paths. Automated geometry and reset checks do not establish in-game rendering or navigation correctness.

## 0.2.22: restore enlargement of centred lists

0.2.21 incorrectly called the MovieClip-only `getBounds` method on a TextField, then claimed the list without scaling it when that call failed. The list anchor now comes from the text field's rectangle, converted through its containing MovieClip. The complete list receives the requested magnification while its centre stays aligned with the indicator. Optional viewport clipping failures no longer suppress enlargement and are logged; successful scale readbacks are logged on each size change.

A regression now executes the production adapter with an AS2 test double whose TextField deliberately lacks MovieClip methods. It checks actual transform writes at 145%, 200% and 250%, selection alignment, reset, initialization, idle updates, unavailable masks and SkyUI exclusion. In-game rendering and navigation still need confirmation.

## 0.2.23: journal tab indicators and confirmations

The journal's Quests, General Stats and System radio buttons scale as complete groups around the title centre. The selected arrow decorations widen along with the title, retaining native selection, animations and click targets.

Journal confirmations wrap their text within the available pane width, with Yes/No below it, and enlarge upward from the pane's bottom. This removes the previous bottom-space limit that kept quit confirmations at original size. Choice rows can fit below the requested scale if their native hit regions are too wide; exceptionally long prompts can be limited by pane height. F8 restores the original layout and text fitting properties. Map and general message-box adapters retain their existing paths. Rendering and interactions still need in-game checks.

## 0.2.24: dialogue and journal transition regressions

Dialogue lists retain their native animated holder's clipping while still enlarging around the selected option. Journal tab text is detached from CLIK's compensating constraints while enlarged, so hovering cannot cancel the parent magnification; F8 restores the constraint. Native radio-button states and click handlers remain in use.

Confirmation layout now waits for the native confirmation state instead of modifying its invisible animation frame. Container restoration uses position and scale rather than width/height setters whose results depend on changing child bounds. Regression checks cover hidden and closing states, replacement tab fields, constraint restoration and dialogue magnification without an extra mask. In-game appearance and interaction checks remain necessary.

## 0.2.25: preserve the dialogue reveal animation

Removing the extra mask in 0.2.24 did not restore dialogue options. The native dialogue holder animates the list's position and transparency; writing a script transform to that list interferes with the reveal. The adapter now scales the containing holder, including its selection divider and clicked-topic copies, and leaves the animated list's transform untouched. It claims aliases before generic text traversal and captures its selection anchor after the native reveal completes. Dialogue resizing and F8 reset remain enabled. Journal behaviour is unchanged from 0.2.24, which was confirmed in game.

## 0.2.26: item cards clear when leaving the item list

Inventory cards now resize through their stable fade holder. The card instance remains under its native fade timeline, so returning to categories can hide the description. The adapter retains its centre/bottom alignment and available-panel fit, captures the holder after native positioning, and restores its authored transform on F8. The shared fallback follows the same container rule for other native item menus. Automated checks verify container selection and avoid transform writes to the animated card; fade rendering still needs an in-game check.
