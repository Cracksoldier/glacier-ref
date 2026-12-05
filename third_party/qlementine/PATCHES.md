# Local patches to the vendored Qlementine

Everything else under `third_party/qlementine/` is the unmodified upstream
1.5.2 source. Reapply these patches when updating (or drop them once upstream
fixes the issue).

## 0001 — set window flags before the registry lookup

`patches/0001-set-window-flags-before-registry-lookup.patch`

**Problem (found by AddressSanitizer in Glacier Ref's tests):**
- `QlementineStyle::polish()` takes a reference to the widget's
  `PolishedWidgetRegistry` entry (`QMap` node), then calls `polishMenu()`.
- `polishMenu()` changes the menu's window flags. Qt re-creates the widget
  (`setParent` → `inheritStyle`) and unpolishes and re-polishes it
  re-entrantly. The unpolish erases the registry entry.
- The outer `polish()` then writes through the dangling reference (heap
  use-after-free), and installs a second set of event filters.
- `polishComboBoxPopup()` has the same pattern for the item view inside a
  combo-box popup.

**Fix:** a new `polishWindowFlags()` applies both window-flag changes at the
start of `polish()`, before the registry lookup, and only when the flags
actually change. The re-entrant polish completes first, the outer polish
then sees a valid entry with the filters already installed, and
`polishMenu()`/`polishComboBoxPopup()` no longer change window flags.
