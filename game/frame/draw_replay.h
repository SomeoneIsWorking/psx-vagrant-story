#pragma once

#include "frame/actor_motion.h"
#include "frame/draw_section.h"
#include "frame/shot_cuts.h"
#include "image_identity.h"
#include "motion_set.h"
#include "replay_frame.h"

#include <array>

class Core;

namespace vagrant {

// BATTLE's in-betweens: the draw tail replayed with the camera and the models blended, held across the logic's camera
// cuts.
class DrawReplay {
public:
  DrawReplay();

  [[nodiscard]] psx::present::ReplayFrame &frame() {
    return frame_;
  }
  [[nodiscard]] ShotCuts &cuts() {
    return cuts_;
  }
  [[nodiscard]] ActorMotion &actors() {
    return actors_;
  }
  [[nodiscard]] const ActorMotion &actors() const {
    return actors_;
  }
  // The projection distance the real frame draws with, and a replay's between that and the next frame's. An event
  // zooms with it; only the GTE's register is blended, which a replay gives back, never the word the logic reads.
  void keepZoom(Core &core);
  void blendZoom(Core &core, float t) const;
  // Installs the tail's entry, its texture animation step, the model root transform and the camera cut sites on the
  // BATTLE image just loaded.
  [[nodiscard]] static bool install(Core &core);
  // Installs the resident program's sound and upload calls that a replay of the tail leaves to the real frame.
  [[nodiscard]] static bool installResident(Core &core, psx::cpu::ImageIdentity residentImage);

private:
  std::uint32_t zoom_ = 0;
  std::array<psx::present::MotionTrack, 1> tracks_;
  DrawSection section_;
  psx::present::ReplayFrame frame_;
  ShotCuts cuts_;
  ActorMotion actors_;
};

} // namespace vagrant
