# In-game acceptance checklist

These checks have **not** been run in this workspace. Record executable version, SKSE version, Address Library version, display resolution, language, UI mod versions, and results before claiming compatibility.

- Launch with matching prerequisites on 1.5.97, representative 1.6.x runtimes, 1.7.99 and 1.7.104 (SKSE 2.3.1). Confirm plugin loading and absence of timer warnings. Unknown later runtimes must reject loading with an explicit message. Verify the log reports version 0.2.23.
- Compare before/after screenshots at 100%, 125%, 150%, 200%, and 250%. Confirm text and associated key/button symbols grow together, and F8 restores authored sizes.
- Check HUD subtitles during voiced dialogue, changing activation prompts, notifications, dialogue choices, inventory, magic, barter, containers, journal, books, map and message boxes. Report unresized fields explicitly.
- Enable Dialogue Subtitles and General Subtitles. Test an NPC conversation and nearby ambient speech separately, then exit a conversation while the NPC is still speaking. Both subtitle fields must retain the chosen size across that transition.
- With `Scale=1.25`, set `Subtitles=1.20`, `HUD=0`, and `Dialogue=0`; spoken subtitles should be 150% while other HUD/dialogue text stays original. Then set `Subtitles=0` and other categories to 1; subtitles should stay original while other text grows. Check F8 restoration and F10 reload in both situations.
- Check long, multi-line spoken subtitles, translated text, successive lines, fade-out/fade-in, and subtitle options off/on. Confirm that subtitle timing and visibility are unchanged and report clipping. Test vanilla HUD and dialogue layouts before modded replacements.
- Leave the HUD active for ten minutes and reopen each menu repeatedly. Text must not progressively grow, and memory must not accumulate from closed movies.
- Scroll item lists and change selection; newly populated labels must resize. Check sorting, long item names, tooltips, text entry, and keyboard/mouse/controller navigation.
- Toggle F8 several times after a game-driven UI animation; look for baseline drift. Test hidden/revealed widgets and changing resolution.
- Test menu profile 0, global Enabled=0, F10 reload, disabled key code 0, malformed settings and min/max scale. Restart to confirm only INI values persist.
- Verify save/load, a new game, returning to the main menu, alt-tab and a paused menu. Timers may not update while a movie is suspended.
- Test vanilla UI and SkyUI separately, then individual overhauls. Try 1080p, 1440p, 4K and ultrawide; long translations, accented characters and CJK fonts where available.
- In SkyUI test inventory, magic, barter and containers at 125%, 150%, 200% and 250%. Rows and their hit areas should grow together; fewer rows should be visible. Check every scroll position, search, category changes, sorting, columns, transactions, and keyboard/controller selection. Check F8 restores both font sizes and row counts, including after a column change. Repeated refreshes must not inflate the default font used by new layouts. Header labels remain at SkyUI's size; note long-name truncation.
- Measure frame time with/without the mod and in large modded menus. Record worst traversal cost and any 4,096-node truncation.
- Ask low-vision players to evaluate legibility, clipping, ease of reaching controls, and comfortable size. Do not equate larger text with verified accessibility.

Release blockers: crashes, timer registration failures in core menus, compounding magnification, inability to restore baseline, unusable navigation at the default scale, or material frame-time regression. Document clipping per menu and distinguish supported ranges from experimental ones.


## Overlap fixes after 1.0.1-test (pending in game)

Reported on the 1.0.1 test build (main + quantity-slider fix), photos in the project thread.

- Quest Journal tutorial popup (first journal open, `tutorialmenu.swf`): at 125%, 150% and 250% the help text must stay inside its frame and above the Exit button. Larger text should scroll with the popup's scrollbar or mouse wheel instead of growing the box. The title and Exit button keep their previous behaviour. F8 restores the native text.
- Inventory, barter and container item lists (vanilla UI): long names such as "Grand Soul Gem (Grand) (2)" must stop at the column divider. Names that would cross it shrink just enough to fit; shorter names keep the full size. The category divider line must not reach past the column either. Check the selected row, rows above and below it, scrolling, mouse hover and clicks, and F8 restoring native widths.
- Category list: categories keep their alignment and long ones (INGREDIENTS) stay inside the column. The rightward drift seen in the photos looked like camera angle; compare with a straight-on screenshot (F12/Print Screen) to confirm.
- Console (`~`): run enough commands to fill the history at 150% and 250%. History lines must not overlap each other or the input line; the newest line stays visible after each command, and Page Up/Page Down still scroll. The input line itself is not enlarged (unchanged).
- Not addressed: the quest title clipped on the right in the journal behind the popup may be the photo crop; recheck with a screenshot.

### Second round after 1.0.1-test2

Checked against Skyrim SE's own `tutorialmenu.swf` and `startmenu.swf` (from `Skyrim - Interface.bsa`) and the test2 BigText.log.

- Tutorial popups (journal, barter): SE names the title `HelpTitle`, so the first fix never matched. The help text (a CLIK TextArea, 350x120) is now pinned to its authored height with auto-size off. At 135% the text must stay above Tab Exit and scroll with the scrollbar or mouse wheel.
- Main menu: "Continue from your last saved game?" and "Load this game?" keep their authored boxes and shrink to fit instead of growing over the save list. On the load page the "Available Now" banner stays on one line in its authored box and shrinks to fit, with the X key at native size. Compare with F8 at 100%. If the confirm prompt still overlaps the character list there, the overlap is native.
- Item card: hold Up/Down to scroll fast through the barter list and stop on an item. The card must be the same size as when you step onto that item with single presses.
- Journal: the log now reports `Quest_Journal.swf` and the `Journal=` size from `[TextSizes]` applies (before, the URL-encoded `Quest%5FJournal.swf` fell back to `Other`).
- Item list: names that would cross the column shrink, so their text is smaller than short names. That is intended. Other differences in size between rows come from the camera angle.

### Third round after 1.0.1-test3

- Item lists (inventory, barter, container, magic): the column background widens with the text, so long names such as "Common Soul Gem (Common) (2)" stay full size and the divider moves right. Right-aligned category lists still shrink names that would cross their column. The item card may come out a little smaller to stay clear of the wider list.
- Item card: hold Up/Down, stop on an item and watch it for a few seconds. The card must not drift or pulse. After each change of item it settles once, within about 150 ms, and then stays put.

## Sixth round after 1.0.1-test6

- Barter/inventory/container at 140% and 180%: the item card grows right and
  down (stopping at the button bar), and the 3D item moves up and right with
  it, so the item never covers the card title or its type label. The 3D item
  move applies from the next item selected. BigText.log logs one
  "Item 3D offset" line; send it along if the item moves the wrong way or too
  far.
- Zoom an item (inspect) and back: the zoom must behave as in vanilla.
- Lockpicking: the Rotate Pick / Rotate Lock / Exit prompts must not overlap,
  and "Lock Level: Novice" and "Lockpicks Left: N" must show both lines.

## Fifth round after 1.0.1-test5

- Barter/inventory at 140% and 180%: the item card keeps its size when the
  item column widens. Where there is room it slides right instead of
  shrinking; it only stops growing once it fills the space between the item
  column and the screen edge.
- The last category (BOOKS, FOOD...) is clipped at the top of the E Buy /
  Tab Exit bar instead of being drawn underneath it. Scroll the categories
  to the end to check the last one still becomes visible.
- Change the size several times quickly: the "Big Text: NN%" messages in the
  top-left must be spaced apart, not drawn on top of each other.

## Fourth round after 1.0.1-test4

- Barter, inventory and container menus at 150% and above: item names must
  start to the right of the divider between the category and item columns.
  Only the item column widens now; category names stay inside their own
  column and shrink to fit if needed.

## 0.2.5 screenshot regressions (pending in-game verification)

- Aim at Song of the Alchemists: compare F8 off/on at 125%, 150% and 250%. The E button, Read action, item name, weight and value must stay together within the original HUD layout. Repeat with short and long names.
- Open Bleak Falls Barrow in the journal: quest title/list must stay inside their panes, the full description must stay inside its box, and objectives must not overlap it. Switch repeatedly between quests of different lengths and Miscellaneous; verify bottom help labels/date fit.
- Confirm tight fields fit below the requested scale without losing text; do not expect 250% text in every fixed box. Test long subtitles and full book pages, including rich text and page turns.
- F8 must restore original font sizes and automatic sizing behavior. Reopen menus and confirm no progressive growth or drift. Retest SkyUI rows because these deliberately use their separate adapter.


## 0.2.5 visible-resizing regression (pending in-game verification)

- At 100%, 125% and 150%, compare a short HUD item name and a short menu label. Glyphs must visibly enlarge, not merely show a percentage notification. Check Text resizing readbacks in the log; -1 indicates an unsupported font property.
- Change quest selection before/after F7; check the description wraps inside the same width and objectives are repositioned. Check Miscellaneous, empty quests, scrolling and F8 restoration. At 200–250%, report any clipping or overlap in unadapted lists separately.
- A short 20-pixel glyph line needs at least 34 pixels including padding at 150%; the original 24-pixel box was insufficient. The regression test now requires box growth and exact restoration, in addition to checking the font property.


## 0.2.5 missing-property regression

Confirmed from the 0.2.3 game log: fontScaleFactor was unavailable (-1) for discovered fields. The old code returned before touching fonts or geometry. The new path must work without that property, using getTextFormat/setTextFormat exclusively.

Automated checks cover mixed sizes, repeated updates without compounding, exact restoration, inherited sizes after text replacement, bounded traversal and failed-write reporting. They do not render game text.

Pending in game: compare a short HUD item label at 100/150%, inspect TextFormat resize readbacks, change the item under the crosshair, switch quests, and toggle F8. Check subtitle rich text, book headings/body fonts and SkyUI rows. Both visible change and usable layout are required for acceptance.


## 0.2.5 runaway-size regression

Start a fresh process; do not reuse a 0.2.4 session with corrupted baselines. At the default 125%, leave the HUD and journal untouched for 60 seconds. At most one initial jump to configured size is expected; no subsequent growth is acceptable. Repeat with changing item prompts, journal tabs, quest selection and subtitle lines. Cycle 125/135/250/100% and F8; original sizes must return, including mixed-size text that hit 127 points. Check SkyUI rows too. Automated tests simulate integer font rounding and twip-rounded heights over 1,000 redraws; rendered layouts still require in-game confirmation.

## 0.2.6 controls regression
At 200%, press F8 then F7: expect 110%, not 210%. Repeat with F8 then F6: stay at original size; then F7 reaches 110%. Test custom step, disabled INI and menu multipliers. F8 twice without adjustment still returns to the previous size. Automated control-state tests cover these adjustment sequences; in-game check pending.

## 0.2.7 widget and book acceptance (pending in game)

- Start a fresh process. Aim at Song of the Alchemists; at 100/125/150%, verify name, Read, key symbol, divider, weight and value resize together without internal overlap. Change target and input device. F8 must restore the entire group.
- Inspect Fishing Hat and other item cards, footer armor/carry weight/gold and health meter. Check Take/Take All symbols and text, button hit areas, long labels and SkyUI counterparts. At 200/250%, specifically check collisions between separate groups and screen edges.
- Enlarge container categories and scroll them: rows must not cover the footer, and all categories must remain reachable.
- Open a multi-spread book, increase on a later spread, then go back and forward. All cached and newly generated pages should use the latest scale. Repeat F8 and F7 after page turns; close/reopen books and test notes. Book profile must apply to Book.swf. Reference pagination text must remain unchanged. Report clipped content separately: repagination for enlarged type is not implemented.

## 0.2.8 quest viewport and menu-choice checks (pending in game)

- At 125/150/200%, open a quest with a long description and multiple objectives. Scroll with the wheel anywhere in the right pane, drag the thumb and click the track, then use Page Up/Down. Title, description, heading and objectives must move together inside the full right-pane viewport; the left list and footer must stay fixed.
- Activate/toggle objectives using mouse, keyboard and controller. Selection moving offscreen must scroll into view. Check Miscellaneous, no active quests, quest changes, journal tab changes, and revisiting the menu. Wheel over the left list must still navigate quests without scrolling the detail pane.
- Press F8 while scrolled. Native fields, objective scrolling and layout must return, with no white mask rectangles or hidden description. Re-enable and repeat. Save/load and reopen the journal to check listener cleanup.
- Open System > Quit: both Main Menu and Desktop must remain visible at 100/125/150/200%. Check mouse hit targets and keyboard selection, and cancel confirmation dialogs instead of exiting during testing. Also inspect other short menus for lost entries after removal of the generic list refresh.
- Automated tests cover scroll clamping, thumb sizing and keeping selected rows visible; they do not render masks or exercise the game's controls. No in-game success is implied by those tests.

## 0.2.9 native scrollbar and confirmation checks (pending in game)

- Compare Stats and Quests at 125/150/200/250%. In the quest detail pane, test scrollbar arrows, track clicks, thumb dragging, wheel over text, wheel over the scrollbar, Page Up/Page Down and right stick. Title, description and objectives must move together. Check the first and last lines remain reachable and wheel movement is not doubled.
- Switch quests and journal tabs, then press F8 while scrolled. Check native objective scrolling is restored and re-enabling does not attach duplicate listeners.
- At 100/125/150/200/250%, open load-game and quit confirmations. Both Yes and No must remain visible, separated from the prompt and reachable by mouse and keyboard/controller. Cancel instead of completing load/exit during this layout check. Repeat after F8 and while changing size with a confirmation open.
- Automated tests check confirmation fit calculations and scroll bounds; they do not verify rendered controls or mouse hit targets.

## 0.2.10 regression checks (pending in game)

- In the start menu, select Load and a save at 100/125/150/200/250%. Confirm that Yes and No are visible, fit on screen and are clickable. Cancel. Repeat for Continue/New Game/Quit and delete-save prompts without accepting a destructive action; reopen dialogs and use F8 in each.
- In vanilla and SkyUI Quests, check the left scrollbar arrows, thumb and wheel. Leave the pane scrolled for several seconds: it must not jump back or hide its scrollbar during refresh. Reach the last objective, change quests, then reset/re-enable.
- Check the complete date (including year) at each size on all journal tabs. Look for overlap with the level meter or button row as well as clipping at the right screen edge.

## 0.2.11 input and timing checks (pending in game)

- Hover quest text, then the left scrollbar: wheel up/down should move the full detail pane once per notch. Dragging must still work. Hover the quest-title list and verify its normal navigation, then switch tabs and confirm the hidden quest pane does not scroll. Reset with F8 and check native wheel handling returns. Include Moonlight trackpad gestures that send PC wheel events.
- Open inventory, switch items, open/turn book pages, change quests and trigger new subtitles. Compare appearance against 0.2.10: the quarter-second normal-size flash should be gone. Check FPS/stutter in large lists, hold menus open, and verify sizes never grow by themselves. Frame order may still produce a one-frame transition; record the affected menu if visible.

## 0.2.12 map checks (pending in game)

- Hover short and long location names and quest objectives at 100/125/150/200/250%. The complete text should remain visible within the flyout; inspect markers near each screen edge separately. Move rapidly between markers and inspect multiple objective lines for overlap or compounded sizing.
- Check the map footer: date above controls, clear gaps between key symbols and labels, wrapped rows for larger sizes, and no lost buttons. Click each control, switch local/world maps, and test controller prompts. F8 must restore the authored footer layout; re-enable and reopen the map.

## 0.2.13 checks (pending in game)

- Hover Dragonsreach, longer place names and quest targets at 125/150/200/250%, including near screen edges. Check full words are visible, then F8 restores the original sizing policy.
- Open fast travel: frame, prompt, Yes, No and Place Marker must grow together. Test mouse/controller highlighting and cancel without travelling. Repeat for another location and after F8. Check other generic message boxes because the same adapter applies to them.

## 0.2.14 stability checks (pending in game)

- Start a fresh Skyrim process. Open fast travel and click No repeatedly; the box should be at native size and the map should remain open without a CTD. Then verify Yes completes travel from a saved game. Also check keyboard/controller confirmation and other message boxes.
- Hover several locations immediately after opening the map and after panning. Names must remain visible through fade/reveal animations. Verify the complete text at 125/150/200%, then reset with F8.
- If either confirmation still crashes, preserve the new crash report and BigText.log. The native-dialog mitigation does not establish the original crash cause.

## 0.2.15 diagnostic run

- Start Skyrim with no external debugger. Confirm the log says Diagnostic access-violation capture installed=true and version 0.2.15.
- Reproduce the fast-travel choice crash once. Inspect new BigText-access-PID-N.dmp files in the SKSE log directory, retaining all captures because an earlier handled exception is not necessarily the fatal one.
- Automated diagnostic_exception_capture verifies that exception metadata is preserved and normal exception handling continues. This does not establish the Skyrim crash cause or fix it.
# 0.2.19 focused checks

- Leave an inventory item selected for a minute at 125%, 175% and 250%; the card should not drift. Switch between armor, weapons and enchanted items, then use F8.
- Open fast travel repeatedly and exercise Yes, No and Place Marker. Confirm the full dialog enlarges and mouse hit regions still match.
- Inspect the title-screen news and load-game preview with long text; check the heading, promotion control, player information, time and date for overlaps.
- Set `[TextSizes] Books=175` and `SkyUI=125`, press F10 and confirm independent sizes. F6/F7 should change the global size without replacing these overrides. F8 should restore all areas. Restart and confirm the values persist.

## 0.2.20 focused checks (pending in game)

- Trigger a quest-start/update notification at 100%, 140%, 175% and 250%, including a long quest name. Every letter should retain its right edge and original relative spacing throughout the animation. Repeat for objective updates, skill increases and shout notifications. F8 must restore the native parent scale.
- In character creation, move between Body, Eyes and Brow and change selected sliders at each size. Labels should clear the slider track; categories should fit between their frame lines. Check mouse dragging, keyboard changes, scrolling and F8 without resetting a slider value.
- Open Load at the title screen and switch saves. The screenshot and frame must match sizes; the name, level, time and date must be visible above the save list. The promotion must not cover the metadata. Close/reopen Load and use F8 to check restoration and native transitions.
- In vanilla and SkyUI inventory, inspect boots, weapons and enchanted items at each size. The information card should stay within the right panel without drifting or changing its horizontal centre. A full panel may limit magnification. Check the item model's position independently, and verify barter/container views too.
- Automated tests verify layout calculations and traversal boundaries, not actual Scaleform rendering or gameplay interactions.

## 0.2.21 focused checks (pending in game)

- At 100%, 120%, 150%, 200% and 250%, navigate the title-screen list, journal Stats categories and vanilla inventory food list. The centre row should remain at its native selection indicator. Check first/last entries, wheel, mouse hover/click, keyboard and controller navigation. Leave each list idle, switch categories and toggle F8 repeatedly; no progressive movement or growth is acceptable.
- With a full inventory list at 200% and 250%, rows must stay between the native top and bottom edges. Scroll to both ends to confirm every item can reach the centre. F8 must remove only the added clipping and restore the original view; custom UI replacements with dynamic masks need separate verification.
- Check every title-screen option and System > Quit > Main Menu/Desktop remains reachable. Inspect long inventory names and equipped/favourite symbols. SkyUI inventory, barter and container columns should still use their existing row adapter.
- In Quests, check Toggle Active and Show on Map: A/X and Enter/M symbols should align vertically with their labels. Switch input devices while enlarged, then press F8 immediately and re-enable. Check standalone and inventory footer buttons too; label and symbol must never receive magnification twice.
- Repeat the existing fast-travel Yes/No/Place Marker stability check. This update retains the dedicated map and message-box traversal paths; it does not broaden their member enumeration.
- Automated regressions cover centre preservation, 10,000 refreshes, transform rounding, reset and platform-specific artwork replacement. They do not render the game menus or exercise their input handlers.

## 0.2.22 visible list enlargement (pending in game)

- Open the title-screen list, Stats categories and vanilla inventory list at 100%, 145%, 200% and 250%. Compare F8 off/on: both selected and neighbouring labels must visibly enlarge. The centre row must remain aligned with its indicator. Scroll each list, change selection, reset and enlarge again.
- Inspect the log for `Centered list resized` entries: actual scales should equal the authored scales multiplied by the requested factor. `Centered list viewport unavailable` reports a clipping failure, but must not disable enlargement. Report any missing resize entries for a menu that stays original size.
- Check panels and first/last item access at larger scales, and retest journal footer symbols and SkyUI lists. Automated adapter tests catch the unsupported TextField-method failure from 0.2.21; visual/game-input confirmation remains necessary.

## 0.2.23 journal header and prompt checks (pending in game)

- Switch between Quests, General Stats and System at 100%, 145%, 200% and 250%. The selected arrows must widen with each title without covering its letters. Check mouse clicks, keyboard/controller tab changes, selection animation and F8 restoration. Check long translations against neighbouring titles.
- Open journal Quit > Desktop and Quit > Main Menu. The full warning should visibly enlarge, wrap as needed and sit above the Yes/No row inside the pane. Cancel each test, switch input devices, toggle F8 while open and reopen the prompt. Also check load, delete-save and reset-settings confirmations without accepting destructive choices.
- The journal layout regression exercises the actual confirmation reflow helper, verifying requested magnification, wrapping width, bottom anchoring, choice-row centring, repeated updates and reset. It does not render Scaleform or click game controls.

## 0.2.24 regression checks (pending in game)

- Speak to the Statue of Mara and another NPC at 100%, 135%, 200% and 250%. Dialogue options must appear, enlarge and remain selectable with mouse, keyboard and controller. Scroll longer topic lists and open another conversation.
- Hover and select all three journal headers repeatedly. Titles must retain their enlarged size, and selected arrows must widen with them. Toggle F8 and repeat.
- Open Quit > Desktop and Quit > Main Menu, then cancel. Repeat each prompt and check the full warning and Yes/No remain visible and enlarged. Test F8 while the prompt is open and reopen it after cancellation. Check load confirmations without loading during an unsaved session.
- Automated checks exercise the changed layout helpers and dialogue adapter but do not establish actual Scaleform rendering or input correctness.

## 0.2.25 dialogue reveal checks (pending in game)

- Speak to Lucan Valerius and the Statue of Mara. At 100%, 125%, 175% and 250%, options must appear and enlarge while the selected option stays aligned with its divider. Scroll a long conversation list with wheel, keyboard and controller.
- Select a topic, wait for the response, and return to the topic list repeatedly. The native fade/slide and clicked-topic copy must remain visible and correctly aligned. Close and reopen dialogue; toggle F8 while choices are open and confirm reset.
- The regression executes the production dialogue adapter and checks that it scales the holder while making zero transform writes to the animated list, including initialization, reset and repeated topic transitions. Actual reveal rendering and game input remain to be verified.

## 0.2.26 item-card fade checks (pending in game)

- Inspect a food item with an effect description, then return to categories without closing inventory. The card must fade out with the item list and 3D preview. Enter another category and inspect an item; the correct card must reappear. Repeat at 100%, 125%, 175% and 250%.
- Toggle F8 while an item is selected, return to categories, reopen a list and close inventory. Check weapons, apparel, magic, barter and container views, including SkyUI where installed. The card must keep its alignment and never linger.
- Test quantity and confirmation controls on the item card, cancelling destructive actions. Container selection checks do not render native fades or exercise game input.

## Book repagination checks (pending in game)

- Open a long book (for example *The Lusty Argonian Maid* or a skill book) at 100%, 150% and 250%. Larger text must flow onto additional pages; no text may be cut off at the bottom of a page, and the last page must end with the book's final line.
- Press F6/F7 and F8 while a book is open on a later spread. The book should repaginate and stay near the same place in the text, with the current spread visible and page turns working in both directions. Check that the page count changes and the book does not close.
- Open notes and letters (single page) and books with `[pagebreak]` sections, and books with headings and mixed font sizes. Close and reopen a book after changing size.
- Limits: very long books (over 100,000 characters) keep their native pagination and size. Any one-frame flash of native-size pages when opening is a known possibility; record it if seen.
