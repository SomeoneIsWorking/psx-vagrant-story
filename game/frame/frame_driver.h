#pragma once

#include "frame/location_warp.h"
#include "game_runtime.h"

#include <cstdint>
#include <string>

class Core;
class Game;

namespace vagrant {

// One guest frame: LogicFrame::begin (clock, OT spans, pad), audio per field, the one paced presentation commit of the
// fields the guest's last VSync(n) spans, the libds field service, an armed warp, then the resident/TITLE/BATTLE phases
// resume to their next wait.
class FrameDriver final : public psx::game::FrameDriver {
public:
  // The field's work as replaceable steps, so a test drives the shipping stepFrame body.
  struct Services {
    using FieldService = void (*)(Core &);

    FieldService audio = nullptr;
    void (*present)(Core &, std::uint32_t fields) = nullptr;
    FieldService libDs = nullptr;
    FieldService resumeResident = nullptr;
    LocationWarp::Call4 call4 = nullptr;
  };

  static Services productionServices();

  explicit FrameDriver(Game &game);
  FrameDriver(Game &game, Services services);

  void stepFrame(Core &core, std::uint32_t frame) override;
  // Arms an arrival; a later field takes it through BATTLE's own location transition.
  std::string armWarp(const LocationWarp::Target &target, std::string name);

private:
  static void requireServices(const Services &services);

  Game &game_;
  Services services_;
  LocationWarp warp_;
};

} // namespace vagrant
