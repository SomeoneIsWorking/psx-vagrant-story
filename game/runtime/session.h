#pragma once

#include "boot/exec_title_tail.h"
#include "boot/resident_phase.h"
#include "cd/libds_field.h"
#include "frame/draw_replay.h"
#include "game_runtime.h"
#include "images/overlay_images.h"
#include "mouse_look.h"
#include "render/battle_projection.h"
#include "render/title_splash.h"
#include "runtime/title_state.h"
#include "save/title_memcard_init.h"
#include "save/title_save_check.h"
#include "title/save_point_start.h"
#include "title/title_exec_phase.h"

#include <array>

class Core;

namespace vagrant {

// What one Core of Vagrant Story owns outside guest RAM, created with its Game.
class Session final : public psx::game::TitleSessionState {
public:
  explicit Session(Core &core);
  // The overlay table a test stages in place of the disc's.
  Session(Core &core, std::array<OverlaySpec, 3> specs);

  OverlayImages overlayImages;
  cd::LibDsField libDsField{};
  ResidentPhase residentPhase{};
  // The title re-authors its viewport every field, so nothing is remembered.
  BattleProjectionOwner battleProjection{};
  TitleSplashPhase titleSplash{};
  TitleMemcardInit titleMemcardInit{};
  TitleSaveCheck titleSaveCheck{};
  SavePointStart savePointStart{};
  TitleExecPhase titleExec{};
  ExecTitleTail execTitleTail{};
  DrawReplay drawReplay;
  psx::input::MouseTurn mouseTurn{}; // stick_camera's
  bool stickWalks = true;            // stick_walk's: the push is light
  bool cardSlotBackingOut = false;   // card_slot's: the player left the saves, so the menu closes
  // Last: it holds references to the owners above.
  TitleState titleState;
};

// The session of the Game `core` belongs to; aborts when it has none.
Session &session(Core &core);
const Session &session(const Core &core);

} // namespace vagrant
