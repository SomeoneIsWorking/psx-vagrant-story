cmake_minimum_required(VERSION 3.21)

project(vagrant_story_port LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Python3 REQUIRED COMPONENTS Interpreter)

# The framework owns image publication, invalidation and the Lightrec executor.
set(PSXPORT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/psxport" CACHE PATH
    "psxport framework source directory (default: external/psxport)")
if(NOT EXISTS "${PSXPORT_DIR}/cmake/psxport.cmake")
  message(FATAL_ERROR "PSXPORT_DIR=${PSXPORT_DIR} has no cmake/psxport.cmake — resolve the psxport checkout")
endif()
add_subdirectory("${PSXPORT_DIR}" framework EXCLUDE_FROM_ALL)

# The title's owners; the product links them.
add_library(vagrant_game STATIC
  game/boot/exec_title_tail.cpp
  game/boot/game_heap.cpp
  game/boot/game_time.cpp
  game/boot/guest_rect.cpp
  game/boot/resident_phase.cpp
  game/camera/stick_camera.cpp
  game/cd/cd_command.cpp
  game/cd/ds_control.cpp
  game/cd/libds_field.cpp
  game/cd/disk_loads.cpp
  game/cd/native_file.cpp
  game/execution/dynarec_dispatch.cpp
  game/execution/guest_phase.cpp
  game/execution/native_owners.cpp
  game/frame/actor_motion.cpp
  game/frame/draw_replay.cpp
  game/frame/draw_section.cpp
  game/frame/frame_driver.cpp
  game/debug/debug_menu.cpp
  game/frame/location_warp.cpp
  game/images/battle_transfer.cpp
  game/images/overlay_images.cpp
  game/images/title_transfer.cpp
  game/input/controls.cpp
  game/input/pad_buffers.cpp
  game/input/stick_walk.cpp
  game/render/battle_cull.cpp
  game/render/battle_cards.cpp
  game/render/battle_menu.cpp
  game/render/battle_effects.cpp
  game/render/battle_hud.cpp
  game/render/battle_packets.cpp
  game/render/battle_sky.cpp
  game/render/battle_projection.cpp
  game/render/title_splash.cpp
  game/render/motion_blur.cpp
  game/render/vision_ring.cpp
  game/runtime/runtime.cpp
  game/runtime/session.cpp
  game/runtime/title_state.cpp
  game/save/card_slot_answer.cpp
  game/save/save_menu_texts.cpp
  game/save/title_memcard_init.cpp
  game/save/title_save_check.cpp
  game/title/save_point_start.cpp
  game/title/game_options.cpp
  game/title/settings.cpp
  game/title/title_exec_phase.cpp
  game/ui/options_menu.cpp)
target_include_directories(vagrant_game PUBLIC game)
# touch_ui: battle_hud.cpp asks psxport's TouchPad whether the touch controls show, and that header needs it.
target_link_libraries(vagrant_game PUBLIC psxport PRIVATE touch_ui::touch_ui)
psxport_add_menu_skin(vagrant_game NAME vagrant DIR assets/menu)

# The shipping product: the framework main over the title's catalog and psxport's dynarec-only executor.
psxport_add_product(
  vagrant_port
  CATALOG vagrant::createCatalog
  HEADER product/catalog.h
  SOURCES game/product/catalog.cpp
  LIBRARIES vagrant_game
)
psxport_add_first_run_page(vagrant_port DIR assets/first_run)
