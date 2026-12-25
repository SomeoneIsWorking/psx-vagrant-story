#pragma once

#include "debug/debug_menu.h"
#include "game_runtime.h"
#include "guest_widescreen_projection.h"
#include "input/pad_buffers.h"
#include "stock_dma_callbacks.h"
#include "stock_libcd.h"
#include "stock_vsync.h"

#include <memory>
#include <span>

class Core;
class Game;

namespace vagrant {

// TITLE's splashes, movie and menu, the loading card and BATTLE's GIM cards are 320-wide pictures with VRAM beside
// them; only BATTLE's world draws into the canvas margins.
class AspectPolicy final : public psx::present::GuestWidescreenProjection {
public:
  psx::present::PresentationAspect presentationAspect(const Core &core) const override;
};

// Vagrant Story (SLUS_010.40) on Record: the resident boot phases, the stock libetc/libcd/libapi bindings at
// this executable's addresses, the PadInitDirect buffers and the debug menu.
class Runtime final : public psx::game::GameRuntime {
public:
  // The game draws 224 lines, 8 below the television's first.
  psx::present::VisibleLines visibleLines() const override {
    return {.top = 8, .count = 224};
  }
  Runtime();

  // Checks the title PS-X header, publishes the resident generation and registers its native leaves against it.
  psx::cpu::PsxExeLoadResult admitExecutable(Core &core, std::span<const std::uint8_t> bytes) override;
  // The resident bootstrap is host phases, entered here instead of crt0.
  void startProgram(Core &core) override;
  void registerOverrides(Game &game) override;
  std::unique_ptr<psx::game::TitleSessionState> createSession(Game &game) override;
  std::unique_ptr<psx::game::FrameDriver> createFrameDriver(Game &game) override;
  void deliverPad(Core &core, const psx::input::PadDelivery &delivery) override;
  // With the right-stick camera the pad is a DualShock in analog mode, which the pad code reads: the left stick walks,
  // and in free look it looks. The right stick turns the camera instead of entering free look as retail's R3.
  bool analogPad() const override;
  bool hostOwnsRightStick() const override;
  psx::input::CameraStickAxes cameraStickAxes() const override;
  bool mouseLook() const override;
  psx::input::KeyLayout keyLayout() const override;
  bool quickSaves() const override {
    return true;
  }
  const psx::ui::MenuSkin *menuSkin() const override;
  psx::input::TouchLayout touchLayout() const override;
  std::span<const psx::game::TitleIntSetting> titleIntSettings() const override;

  // The canvas holds the margins and BATTLE's culls widen what is drawn; the projection word is gameplay state.
  const psx::present::GuestWidescreenProjection *guestWidescreenProjection() const override;

  // BATTLE's logic runs at 30 or 15 fps; its draw tail is replayed between frames.
  bool interpolates() const override {
    return true;
  }
  psx::present::ReplayFrame *replayFrame(Core &core) override;
  // The overlay slots and the host phases a loaded guest resumes in.
  psx::state::NativeStatePort *nativeState(Core &core) const override;
  // A camera the event script placed without a move, or the switch to the follow camera.
  bool sealedFrameIsCut(Core &core) const override;

  const psx::game::TitleDebugMenu &debugMenu() const override {
    return debugMenu_;
  }
  // The guest-leg producer census beside the framework's run-end report.
  void reportRun(Core &core) const override;

  const psx::cd::StockLibcd &libcd() const {
    return libcd_;
  }

  // The runtime of the title running on `core`; another title's core stops the run.
  static const Runtime &from(const Core &core);

private:
  psx::hle::StockVSync vsync_;
  psx::cd::StockLibcd libcd_;
  psx::hle::StockDmaCallbacks dmaCallbacks_;
  PadBuffers pad_;
  AspectPolicy widescreen_;
  DebugMenu debugMenu_;
};

} // namespace vagrant
