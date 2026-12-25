#include "debug/debug_menu.h"

#include "core.h"
#include "frame/frame_driver.h"
#include "frame/location_warp.h"
#include "game.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <vector>

namespace vagrant {
namespace {

std::string notInGame(Core &core) {
  return core.game->frameDriverIf<FrameDriver>() != nullptr ? std::string() : "the game loop is not running";
}

} // namespace

DebugMenu::DebugMenu() {
  warp({
      .levels = {"save point"},
      .places =
          [](Core &) {
            std::vector<psx::game::WarpPlace> points;
            points.reserve(LocationWarp::kSavePoints.size());
            for (std::size_t point = 0; point < LocationWarp::kSavePoints.size(); ++point) {
              points.push_back({
                  .name = lucent::format("save point {}", point),
                  .arrive =
                      [point](Core &core) {
                        return core.game->frameDriverAs<FrameDriver>().armWarp(LocationWarp::target(point),
                                                                               lucent::format("save point {}", point));
                      },
              });
            }
            return points;
          },
      .refusal = notInGame,
  });
  verb({
      .name = "room",
      .summary = "Warp to a room, at a tile of its grid",
      .params = {psx::game::DebugParam::integer("location", 0, LocationWarp::kLocations - 1),
                 psx::game::DebugParam::integer("x", 0, LocationWarp::kGridTiles - 1),
                 psx::game::DebugParam::integer("z", 0, LocationWarp::kGridTiles - 1)},
      .run =
          [](const psx::game::DebugCall &call) {
            const LocationWarp::Target target{
                .location = call.values.u32(0), .x = call.values.u32(1), .z = call.values.u32(2)};
            call.reply = call.core.game->frameDriverAs<FrameDriver>().armWarp(
                target, lucent::format("room {}", target.location));
          },
      .refusal = notInGame,
  });
  verb({
      .name = "ending",
      .summary = "The credits and the return to the title",
      .params = {},
      .run =
          [](const psx::game::DebugCall &call) {
            session(call.core).execTitleTail.showEnding(call.core);
            call.reply = "ok: the ending starts";
          },
      .refusal =
          [](Core &core) {
            const Session &owners = session(core);
            return owners.overlayImages.resident(OverlayKind::Battle).has_value() &&
                           owners.execTitleTail.suspendedAtField()
                       ? std::string()
                       : "no game is being played";
          },
  });
  verb({
      .name = "start",
      .summary = "New game at a save point",
      .params = {psx::game::DebugParam::named("save point",
                                              {.count =
                                                   [](Core &) {
                                                     return static_cast<int>(SavePointStart::newGameIndex()) + 1;
                                                   },
                                               .name =
                                                   [](Core &, int point) {
                                                     return static_cast<std::size_t>(point) ==
                                                                    SavePointStart::newGameIndex()
                                                                ? std::string("prologue")
                                                                : lucent::format("save point {}", point);
                                                   }})},
      .run =
          [](const psx::game::DebugCall &call) {
            call.reply = session(call.core).savePointStart.arm(call.values.u32(0));
          },
      .refusal =
          [](Core &core) {
            return session(core).titleExec.state() == TitleExecState::Cold ? std::string()
                                                                           : "the title menu has already opened";
          },
  });
}

} // namespace vagrant
