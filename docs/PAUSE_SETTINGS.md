# Pause settings investigation

## Current behavior

Configure with `--pause-settings` and build `ninja pause-settings`. Add
`--inventory-qol` and use `ninja qol` to include Select sorting. Both
options share one inventory update hook.

**Triangle currently does nothing in the idle bag.** The stock update is
skipped on that new press. Neither safety guarantee below has been established
for SLUS-214.48, so the overlay declines entry before constructing a child.
The host test exercises successful entry with simulated guarantees.

## Admission requirements

* **Sprite and texture residency.** The bag allocates 120 sprite entries
  and options needs another 65. The two tables are separately allocated.
  In `src/dog/dogtexinfo.cpp`, loadTM2 can share by name and increment a
  reference count. findFree selects an empty or unused entry and reports
  exhaustion. releaseTex decrements the reference count. This does not
  establish the peak resource requirement, texture name compatibility or
  availability of the second sprite allocation. AB598 ignores the allocation
  error. Keep optionResourcesReady false until these are guaranteed for the
  entire child lifetime.
* **Window ownership.** MagScene has four slots. In `src/mag/magscene.cpp`,
  func_00135594 accesses per-slot texture state and func_001348B0 removes
  and deletes the window at that index. Both menus have two message window
  objects and a scene window ID. No recovered contract reserves a distinct
  slot for options or proves the driver honors one through cleanup.
  optionWindow therefore returns -1. An empty slot observed at entry would
  be insufficient. The controller also rejects invalid and bag-owned IDs.

## Controller

The overlay keeps aligned child storage keyed to the active bag, preserving
the game's object layout. On admission it constructs and opens MnuOpt,
routes update and rendering exclusively to it, consumes completion locally,
closes and destroys the child, then waits for button release. The bag
destructor also cleans up an outstanding child. No title transition or bag
reinitialization is involved.

## How title options works

See `src/unk/001A6830.{h,cpp}` and `src/mag/maglifemenu.cpp`.

* MnuTitle embeds a 0x10E8-byte MnuOpt at +0x3B80. Its constructor calls func_001AB474 to initialize two message windows, an RPK and cursor limits. The standalone MagLifeMenuOpt wrapper also exists. Its vfunc_09 copies the owner’s scene field into the child, vfunc_12 updates it and vfunc_06 renders it.
* In func_001AAF98 the title opens the child with func_001AB598 and the title’s m_param. It advances to substep 0xF and on subsequent frames passes the pad to func_001AB66C. On nonzero completion the caller runs func_001AB5E4, resets its substep and returns 1. There is no explicit title jump in that close path. A bag implementation should own its own child and consume completion locally. Never start MnuTitle or forward the child result as a bag transition.
* Open allocates 0x41 sprite entries via func_0018BCC0, installs a DogTexInfo pointer and initializes the open state and message window. Allocation can fail (src/spr/sprman.cpp), and open ignores the result. func_001ABA98 uses the current MagSystem and option sprite tables. Rendering needs a context via func_001AB680. Close frees loader and sprite resources (src/unk/0018BD94.cpp), calls two MagScene routines with m_winId and closes the message window.

## Bag input and blockers

* func_001AEACC receives its own texture parameter, allocates 0x78 entries and loads mnuitem.rpk and fonts. func_001AED08 renders three RPKs. The compatible parameter type alone cannot establish that option textures are resident or that the two windows have distinct IDs. Verify both before allowing option cleanup while the bag is alive.
* func_001B1BA0 dispatches on m_unk58. Case 0 calls func_001B1CD4 and sets m_unk54 to 6 on result 1. Other cases handle separate interactions. The m_canOpt fields follow a system flag bit, which alone does not establish a settings command. Do not change progression flags to force access.
* src/mnu/inventoryqol.cpp already wraps func_001B099C for Select sorting. It checks open, active, substate zero and an exact new press, then runs stock update and rechecks state. A modal must intercept Triangle **before** stock handling and suppress bag input while open. Share that hook with inventory QoL. Use BedPad::m_trigger with BEDPAD_BIT_TRIANGLE and wait for release on return to prevent accidental actions.
* func_001B099C and func_001B1CD4 are INCLUDE_ASM, as are the options driver func_001AB720, helpers func_001ABB58 and func_001AC5B0, and title render func_001A972C. The checkout lacks the SLUS executable and generated assembly. We cannot establish which steps accept Triangle, the required texture/window setup, or all side effects of applying and cancelling settings. Wrapping only the bag update also leaves its render and forced teardown paths running independently.

## Smallest alternative

After confirming a free input in the idle bag, toggle vibration without allocating a menu. Read func_00103484 (src/utl/utlgame.cpp, selector 18), then call func_001C9C1C(&D_007812C0, 7, !current). The reconstructed mode 7 in src/game/gamman.cpp updates both the stored value and live vibration flag. The generic selector setter alone writes only the stored value. Verify mode 7 against the executable, test disabling during rumble and provide visible feedback. This would cover vibration only.

## Verification

Compile and run `tests/pause_settings.cpp` using the command at its top.
It simulates both admission outcomes, input routing, rendering, completion,
button release and forced cleanup. It cannot verify the game's allocators.

### Before enabling entry on console

Trace the missing routines with a local disc split. Compare title and bag texture sources, window IDs, render order and heap usage. Exercise repeated open, apply, cancel and forced close, including held Triangle, submenus and Select sorting. Verify brightness, contrast, sound and vibration in gameplay. Compare bag slots, equipment, player position and game flags before and after. Confirm no title transition and test both with and without inventory QoL. Check the default matching build with the flag omitted.
