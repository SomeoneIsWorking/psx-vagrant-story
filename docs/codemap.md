# Codemap

Where code lives in the Vagrant Story port. Capability state is in `docs/project-state.md`, feature hops in
`docs/features.md`, the evidence chain in `docs/re-frontier.md`, atomic work in `docs/issues/`, the BATTLE
render plan in `docs/battle-rendering.md`. The framework side is `external/psxport/docs/codemap.md`.

Product path: `run.sh` → `tools/run.py` (provision, build) → the framework main (`psxport_add_product`, target
`vagrant_port`) → `psx::host::ProductHost` over `vagrant::createCatalog` → `TitleSession` →
`vagrant::Runtime` (`admitExecutable`, `registerOverrides`, `startProgram`) → `vagrant::FrameDriver::stepFrame`
once per display field on psxport's Lightrec executor.

Frame loop: owned. Each step begins at `psx::frame::LogicFrame::begin`, commits the fields of the guest's last VSync `0x8001F6C4` (`Timing::takeStepFields`; the frame wait in `vs_main_gametimeUpdate` `0x8004261C`), then resumes the resident/TITLE/BATTLE phases, whose update and draw run as guest code to their next wait (issue 0054).

## Placement rules

- Everything is in namespace `vagrant` (sub-namespaces `cd`, `dynarec`, `heap`, `resident`, `sync`, `pad`, … for
  facts). Includes name the owning directory: `"runtime/runtime.h"`; psxport headers are bare.
- `vagrant::dynarec` (`game/execution/dynarec_dispatch.*`) is the only module that spells an `ExecutionBudget`,
  resolves an image identity or chooses a dispatch form. Everything else calls guest code through it.
- `installResidentNativeOwners` decides which resident leaves are native and runs from `admitExecutable`, never
  from `registerOverrides`, which runs before any image exists.
- Per-Core title state lives on `vagrant::Session`, reached through `session(core)`; the runtime holds only what
  is the same for every Core (stock library bindings, pad layout, widescreen policy).
- A measured address goes into the decomp's symbol map first, then at a name in its owner's `*_facts.h` until plan 0001 generates them.
- psxport (`external/psxport`, a link to the live checkout) owns the executor, override keys, the stock
  VSync/libcd/libgte/DMA/pad classes and presentation. This repository supplies addresses and title behaviour.

## Owners

| Owner | Path | What it owns |
|---|---|---|
| `createCatalog` | `game/product/catalog.*` | The one-title catalog over `kTitleIdentity`, provisioned under `scratch/bin` |
| `vagrant::Runtime` | `game/runtime/runtime.*` | The `GameRuntime`: header check and resident publication (`admitExecutable`), `startProgram` into `ResidentPhase`, `StockVSync`/`StockLibcd`/`StockDmaCallbacks` bound at this executable's addresses, `CD_cw`, `deliverPad`, Record, the widescreen policy, the `warp` command, the run-end OT census |
| `vagrant::Session`, `session(core)` | `game/runtime/session.*` | Per-Core owners: overlay residency, libds field, resident/TITLE/save phases, the exec tail, BATTLE projection |
| `TitleState` | `game/runtime/title_state.*`, `state_codec.h` | The machine state's `vagrant.host` section (`Runtime::nativeState`): the overlay slots, libds field and resident/TITLE/BATTLE phases with their suspended guest calls; a load stages owner copies, `restored` adopts them, rebuilds the slots through `OverlayImages::adoptRestored` and installs a restored BATTLE generation's owners |
| `vagrant::FrameDriver` | `game/frame/frame_driver.*` | One guest frame: `LogicFrame::begin` (clock, OT spans, pad), audio per field, the one `presentation.commit` of the last wait's fields, CD IRQ poll, libds field, an armed warp, then the phases resume |
| `vagrant::DebugMenu` | `game/debug/debug_menu.*` | The title debug menu (psxport `TitleDebugMenu`): the warp catalogue (`save point N`), `room <location> <x> <z>`, `ending` (the credits) and `start <save point | prologue>` |
| `LocationWarp` | `game/frame/location_warp.*` | The arrival at a save point or any room: BATTLE's location transition `func_8007C694`, called as the Teleportation spell calls it |
| facts | `game/frame/vsync_facts.h` | libetc `VSync` and the field counter it polls |
| `DrawReplay` | `game/frame/draw_replay.*` | BATTLE's replay frame: the camera track and the event zoom (the GTE's H alone), sampled at the draw tail's entry, the model pass's scope for `ActorMotion`, and the steps withheld from in-betweens: the texture animation, the resident sound calls and LoadImage |
| `DrawSection` | `game/frame/draw_section.*` | The draw tail `func_80069D78` to the present `func_8007629C`, whose DrawOTag follows its field wait |
| `ActorMotion` | `game/frame/actor_motion.*` | BATTLE's models in an in-between: position, angles, root offset and joint angles recorded at `func_800B07DC` in the real model pass and blended there in replays |
| `ShotCuts` | `game/frame/shot_cuts.h` | The event camera's placements and follow-camera switches, carried to the record that draws them as cuts |
| facts | `game/frame/battle_draw_facts.h` | The draw tail, the present, the texture animation step, `vs_scratch.camera` and the camera cut sites |
| `ResidentPhase` | `game/boot/resident_phase.*` | The resident bootstrap and TITLE reinitialisation as host states, one per retail VSync; hands TITLE and the `vs_main_execTitle` tail to suspended guest calls |
| `ExecTitleTail` | `game/boot/exec_title_tail.*` | `vs_main_execTitle` after TITLE returns: loading screen, `_loadBattlePrg`, `vs_battle_exec`, one suspended guest call; reports whether it stopped at the guest's VSync |
| boot helpers | `game/boot/game_heap.*`, `game_time.*`, `guest_rect.*` | `vs_main_initHeap`, the game-time tick, a guest RECT |
| facts | `game/boot/resident_facts.h`, `resident_image.h` | Resident addresses and load bases; the header facts and `kTitleIdentity` |
| `cd::handleCdCommand`, `handleDsControl` | `game/cd/cd_command.*`, `ds_control.*` | `CD_cw` through the stock libcd plus the libds completion it owes; the blocking `DsControlB` body |
| `cd::LibDsField` | `game/cd/libds_field.*` | The libds field tick and the synchronous `DsInit` postcondition |
| disk loads | `game/cd/disk_loads.*` | The resident disk's loads finished in the asking call: `_processCdQueue` `0x80044C74` reads every queued file in retail priority order, `vs_main_diskLoadFile` `0x8004493C` delivers its file at once |
| `cd::readNativeFile` | `game/cd/native_file.*` | Whole-sector disc reads into guest RAM; a failed read leaves RAM untouched |
| `vagrant::dynarec` | `game/execution/dynarec_dispatch.*`, `guest_phase.*` | Guest calls, original calls, resumable calls across fields |
| `installResidentNativeOwners` | `game/execution/native_owners.*` | Which resident leaves are native, registered against the published generation |
| `OverlayImages` | `game/images/overlay_images.*` | TITLE/BATTLE/INITBTL and the effect plugins (`plugin_catalog.inc`, read at 0x800F9800) residency: authenticate, publish, retire the replaced generation |
| transfers | `game/images/title_transfer.*`, `battle_transfer.*` | TITLE.PRG and BATTLE.PRG+INITBTL.PRG reads published as images |
| `PadBuffers` | `game/input/pad_buffers.*` | `StockPadBuffers` at the PadInitDirect buffers, button bytes in this driver's order |
| `stick_walk` | `game/input/stick_walk.*` | BATTLE's field movement `0x8006E7F0` gets a full push at the stick's angle, with the walk button held for a light one (psxport plan 0303) |
| controls | `game/input/controls.*` | The keys, controller buttons and touch buttons of the game's actions (`docs/controls.md`, plan 0071), through `Runtime::keyLayout` and `touchLayout` |
| stick camera | `game/camera/stick_camera.*`, `camera_facts.h` | The right stick and the mouse (`Pad::mouseLook`) on BATTLE's own camera angles: after `cameraOrbitInput` `0x8006E158` (yaw, room pitch range) and before `firstPersonLook` `0x8006EC7C` |
| Options | `game/ui/options_menu.*`, `options_word.inc` | The title menu's Options (where Vibration stood) and Sound, and the pause menu's Options row, open the port's menu (`assets/menu`, plan 0072); the title's demo timer waits behind it |
| the game's own options | `game/title/game_options.*` | `vs_main_settings` `0x80060020` follows the settings file at each frame start |
| title settings | `game/title/settings.*` | The settings-menu rows through the config owner; `Runtime::analogPad`/`hostOwnsRightStick` follow it |
| `TitleSplashPhase` | `game/render/title_splash.*` | The publisher/developer splash, one host field per retail VSync |
| `BattleProjectionOwner` | `game/render/battle_projection.*` | Observes the four resident SDK leaves that publish the 4:3 viewport |
| battle cull | `game/render/battle_cull.*` | BATTLE's room quad reject `0x80098014`, widened by the canvas margin |
| battle cards | `game/render/battle_cards.*` | BATTLE's GIM cards (`gims` `0x800EB9BC`): a card's background colour and its torn-edge wipe go on over the wide margins; a card whose picture fills the screen with no background holds the aspect at 4:3; the crossfades `0x800CC128` and `0x800CC600` darken the margins with the middle |
| vision ring | `game/render/vision_ring.*` | SCREFF2's white ring `0x800F9FB8`, to the wide picture's corners |
| motion blur | `game/render/motion_blur.*` | BATTLE's blur `0x8007D734`: the last picture, turned and scaled, carried on into the margins |
| battle menu | `game/render/battle_menu.*` | `vs_battle_menuState.currentMenu` `0x800F51C0`: a MENU?.PRG screen (menu 1..0x1E) is up, so `AspectPolicy` holds 4:3; the command list (menu 0) stays widened |
| guest RAM reads | `game/render/guest_ram.h` | `readGuest<N>` for the render owners |
| battle HUD | `game/render/battle_hud.*` | The HUD elements at the sides of the 320-column picture (`0x800CA2DC` gauges and figure, `0x8008AC78` minimap, the part names, chain words and target arrow) at the drawn picture's edges |
| battle sky | `game/render/battle_sky.*` | BATTLE's sky dome `0x8009820C` and tiled backdrop `0x8009147C` (native, rejects widened) and the flat backdrop fill in `0x8008EC48`, spanning the canvas margins |
| battle effects | `game/render/battle_effects.*` | the scanline pass `0x800BB874` (packets re-spanned) and the room particle passes natively, their seen test on the widened columns: rain `0x8008F440`, snow `0x8008FDC4`, embers `0x8008FAC8`, screen-space dust `0x80090434` (and its 320-column repeats in the margins) |
| battle packets | `game/render/battle_packets.*` | BATTLE's packet scratch for the native passes: the hand-over of a filling packet buffer to the host (`makeRoom`), cursor, OT, view matrix, AddPrim, insertTPage, RotTransPers and its SWC2 with the vertex place, RotTrans, rsin/rcos |
| `SavePointStart` | `game/title/save_point_start.*` | `start <save point>`: in place of the title menu, TITLE's Continue exit (`setTitleExitFlags(1)`) over the new-game data with the save point's spawn point; `start prologue` (the index past the last save point): TITLE's New Game exit (`setTitleExitFlags(0)`) |
| `TitleExecPhase` | `game/title/title_exec_phase.*` | TITLE `vs_title_exec` after the save check, as guest code; reports the option it returned |
| save phases | `game/save/title_save_check.*`, `title_memcard_init.*` | `_saveFileExists` and `_initMemcard` with finite reads in place of the CD queue |
| `card_slot::install` | `game/save/card_slot_answer.*` | Overrides `showSaveMenu` and `loadFileMenu` in TITLE and MENU7: confirms the slot question, leaves the menu when the file list is backed out of |
| `save_menu::rewordTexts` | `game/save/save_menu_texts.*` | The save and load menus' texts (`MENU/MCMAN.BIN` in guest memory), reworded when a menu opens |
| tools | `tools/` | Launcher, disc resolution and provisioning |

## The frame turn

| Hop | Owner |
|---|---|
| product spine | `ProductHost` → `TitleSession`: `admitExecutable` → `registerOverrides` → `startProgram` |
| field | `FrameDriver::stepFrame`: `LogicFrame::begin`, `spu_audio.frame` per field, `presentation.commit` (paces the `Timing::takeStepFields` fields through `GameRuntime::presentDeadline`), `hle.irqPoll` on `PW_IRQ`, `LibDsField::serviceField` per field, warp, `TitleSplashPhase` + `ResidentPhase::advanceAfterField` |
| guest that spans fields | `GuestPhase` over a resumable call; a VSync or a spent turn suspends it, the next field resumes it |
| presentation | psxport's record path replays the guest's GP0 output; one commit per field, at 30 or 15 fps as the game chooses |

## Input, CD, widescreen, debug

| Concern | Owner |
|---|---|
| host pad | psxport `Pad::serviceFrame`, then `Runtime::deliverPad` → `PadBuffers`; analog (ID 0x73) while the right-stick camera is on, the right stick centred for the guest |
| right-stick camera | `stick_camera` overrides on the BATTLE generation, installed with the other BATTLE owners in `loadBattleProgramsOverride` |
| libcd | `StockLibcd` (`CdSync` stock; `CD_cw` wrapped by `cd::handleCdCommand`); reads are synchronous |
| libds | `LibDsField` per field; `DsControlB` native |
| memory card | `TitleSaveCheck` → `TitleMemcardInit`; psxport libcard HLE delivers the card events |
| widescreen | `Runtime::guestWidescreenProjection` widens the record canvas, `AspectPolicy` holds 4:3 unless BATTLE is the published overlay (`_loadTitlePrg` `0x80041F34` republishes TITLE); `0x8005E248` is never written; `battle_cull`, `battle_sky`, `battle_effects` draw into the margins |
| warp | `DebugMenu` (`game/debug/debug_menu.*`, psxport `TitleDebugMenu`) → `FrameDriver::armWarp` → `LocationWarp::apply` at a BATTLE VSync field in free roam |
| start | `DebugMenu` → `SavePointStart::arm` → `ResidentPhase` after the save check → `SavePointStart::take` → `ExecTitleTail` with start state 1 |
| run report | `Runtime::reportRun` |

## Where does it go?

| Responsibility | Owner |
|---|---|
| A measured address | the decomp first (`external/rood-reverse/config/<image>/symbol_addrs_findings.txt`, the chain in its `docs/re-frontier.md`), then the owner's `*_facts.h` until plan 0001 generates them |
| Calling or re-entering guest code | `game/execution/dynarec_dispatch.*` only |
| A new native resident leaf | `game/execution/native_owners.cpp` |
| A display field, a presentation fence or a debug route | `vagrant::FrameDriver`, and only there |
| Per-Core state | a member of `vagrant::Session`; host state a loaded guest depends on also goes in `TitleState` (a `version()` bump reads the one before through `loadVersion`) |
| BATTLE world camera, objects, interpolation | the semantic owner planned in `docs/battle-rendering.md` |
| Executor, presentation, stock library mechanics | psxport |
