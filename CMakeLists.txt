cmake_minimum_required(VERSION 3.20)
# The oldest macOS that runs the packages. The compiler checks each call
# against it; ignored elsewhere.
set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0 CACHE STRING "Oldest macOS supported")

project(RatOS VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(RATOS_WERROR "Treat warnings as errors" OFF)
option(RATOS_USE_SYSTEM_RAYLIB "Use an installed raylib instead of downloading it" OFF)
option(RATOS_BUILD_TESTS "Build the unit tests" ON)
option(RATOS_BUILD_GAME "Build the game window; OFF needs neither raylib nor the network" ON)
include(CMakeDependentOption)
cmake_dependent_option(RATOS_JEMALLOC "Download jemalloc for the native laboratory of Rat Memories" ON
                       "RATOS_BUILD_GAME;NOT RATOS_USE_SYSTEM_RAYLIB" OFF)

set(RATOS_RAYLIB_VERSION 6.2)

# Release builds on Windows carry their own C runtime, so players need no
# Visual C++ redistributable. Set before raylib is fetched, so it follows.
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# --- raylib -----------------------------------------------------------------
if(NOT RATOS_BUILD_GAME)
  message(STATUS "RatOS: headless build, without raylib and the ratos executable")
elseif(RATOS_USE_SYSTEM_RAYLIB)
  find_package(raylib ${RATOS_RAYLIB_VERSION} REQUIRED)
else()
  include(FetchContent)
  set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG ${RATOS_RAYLIB_VERSION}
    GIT_SHALLOW TRUE
  )
  FetchContent_MakeAvailable(raylib)
  # raylib saves a screenshot000.png in the current folder at each F12, which
  # here is the key of R-07.
  target_compile_definitions(raylib PRIVATE SUPPORT_SCREEN_CAPTURE=0)
  # It is linked into the game: "cmake --install" must not add its headers
  # and library to the player's system.
  set_property(DIRECTORY "${raylib_SOURCE_DIR}" PROPERTY EXCLUDE_FROM_ALL ON)
endif()

# --- warnings ---------------------------------------------------------------
function(ratos_warnings target)
  if(MSVC)
    # C4324: a struct holding a jmp_buf is padded to align it, as it should be
    target_compile_options(${target} PRIVATE /W4 /wd4324 /utf-8)
    target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
    if(RATOS_WERROR)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wno-sign-conversion)
    if(RATOS_WERROR)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  endif()
endfunction()

# --- core library (no raylib: logic that tests can run headless) -----------
include(cmake/embed.cmake)
set(RATOS_KERNEL_KIT
  boot.S kernel.ld kernel.c console.h console.c panic.h panic.c video.h aparelhos.h memoria.h tarefas.h
  vectors.S cpu.h interrupts.h interrupts.c clock.h clock.c keyboard.h keyboard.c
  serial.h serial.c ports.h support.c spare.c
  multiboot.h memory.h memory.c notes.h notes.c
  tasks.h tasks.c rats.h rats.c comandos.h shell.h shell.c commands.h commands.c paginacao.h paging.h paging.c
  disco.h disk.h disk.c disk_boot.S disk_loader.c disk_image.S disk.ld messages.pt.h messages.en.h
  build.sh build.ps1 LEIAME.md README.md)
list(TRANSFORM RATOS_KERNEL_KIT PREPEND "${CMAKE_SOURCE_DIR}/kernel/")
ratos_embed(${CMAKE_BINARY_DIR}/kernel_embedded.c ${RATOS_KERNEL_KIT})

add_library(ratos_core STATIC
  ${CMAKE_BINARY_DIR}/kernel_embedded.c
  src/kernel/files.c
  src/kernel/parts.c
  src/kernel/build.c
  src/kernel/stamps.c
  src/core/i18n.c
  src/term/utf8.c
  src/term/grid.c
  src/term/split.c
  src/term/font.c
  src/term/palette.c
  src/core/prefs.c
  src/core/buffer.c
  src/core/buffer_edit.c
  src/core/buffer_format.c
  src/core/buffer_brackets.c
  src/core/highlight.c
  src/core/complete.c
  src/vm/vm.c
  src/vm/messages.c
  src/vm/source.c
  src/vm/lexer.c
  src/vm/lexer_text.c
  src/vm/lexer_macros.c
  src/vm/lexer_directives.c
  src/vm/pp_expr.c
  src/vm/symbols.c
  src/vm/expr.c
  src/vm/expr_calls.c
  src/vm/expr_places.c
  src/vm/expr_constants.c
  src/vm/types.c
  src/vm/decl.c
  src/vm/init.c
  src/vm/print.c
  src/vm/lib.c
  src/vm/threads.c
  src/vm/varargs.c
  src/vm/facts.c
  src/vm/parser.c
  src/vm/parser_statements.c
  src/vm/parser_jumps.c
  src/vm/memory.c
  src/vm/memory_stack.c
  src/vm/memory_heap.c
  src/vm/memory_faults.c
  src/vm/memory_snapshot.c
  src/vm/machine.c
  src/vm/machine_trace.c
  src/vm/machine_calls.c
  src/vm/machine_values.c
  src/core/diff.c
  src/core/mission.c
  src/memories/chapters.c
  src/memories/theory_basics.c
  src/memories/theory_heap.c
  src/memories/theory_faults.c
  src/memories/theory_allocators.c
  src/memories/first_bytes.c
  src/memories/beneath.c
  src/memories/no_return.c
  src/memories/rent.c
  src/memories/zero.c
  src/memories/grow.c
  src/memories/letgo.c
  src/memories/ghosts.c
  src/memories/broken.c
  src/memories/alignment.c
  src/memories/the_arena.c
  src/memories/the_pool.c
  src/memories/kingdom.c
  src/memories/beyond.c
  src/memories/wars.c
  src/memories/architect.c
  src/memories/trials_basics.c
  src/memories/trials_owners.c
  src/memories/trials_alignment.c
  src/memories/trials_arena.c
  src/memories/trials_pool.c
  src/memories/trials_kingdom.c
  src/memories/trials_beyond.c
  src/memories/trials_architect.c
  src/memories/judge.c
  src/memories/ledger.c
  src/memories/progress.c
  src/memories/sandbox.c
  src/memories/native.c
  src/core/dnb.c
  src/core/radio.c
  src/core/radio_tracks.c
  src/core/radio_drums.c
  src/core/radio_space.c
  src/core/radio_deck.c
  src/core/radio_voices.c
  src/core/radio_queue.c
  src/story/story.c
  src/story/story_drama.c
  src/story/story_code_pt.c
  src/story/story_code_en.c
  src/story/story_team.c
  src/story/story_chapters.c
  src/core/catalog.c
  src/core/catalog_easy.c
  src/core/catalog_easy_more.c
  src/core/catalog_medium.c
  src/core/catalog_medium_more.c
  src/core/catalog_hard.c
  src/core/catalog_hard_more.c
  src/core/teaching.c
  src/core/teaching_lists.c
  src/core/teaching_basics.c
  src/core/teaching_functions.c
  src/core/teaching_pointers.c
  src/core/teaching_parts.c
  src/core/teaching_bridges.c
  src/core/teaching_memory_bridges.c
  src/core/teaching_structures.c
  src/core/teaching_indexes.c
  src/core/teaching_algorithms.c
  src/core/teaching_records.c
  src/core/teaching_networks.c
  src/core/teaching_sorts.c
  src/core/teaching_patterns.c
  src/core/teaching_craft.c
  src/core/teaching_threads.c
  src/core/teaching_bits.c
  src/core/teaching_fluent.c
  src/core/teaching_layouts.c
  src/core/teaching_callbacks.c
  src/core/teaching_behaviors.c
  src/core/teaching_data.c
  src/core/teaching_passing.c
  src/core/teaching_texts.c
  src/core/teaching_kernel.c
  src/core/teaching_devices.c
  src/core/teaching_kmemory.c
  src/core/teaching_ktasks.c
  src/core/teaching_kshell.c
  src/core/teaching_kpaging.c
  src/core/teaching_kboot.c
  src/core/diagram.c
  src/core/diagram_pen.c
  src/core/diagram_boards.c
  src/core/diagram_functions.c
  src/core/diagram_advanced.c
  src/core/diagram_pointing.c
  src/battle/battles.c
  src/core/wrap.c
  src/core/starters.c
  src/core/text.c
  src/core/campaign.c
  src/core/campaign_basics.c
  src/core/campaign_functions.c
  src/core/campaign_pointers.c
  src/core/cases.c
  src/core/campaign_bridges.c
  src/core/campaign_memory_bridges.c
  src/core/campaign_structures.c
  src/core/campaign_chains.c
  src/core/campaign_indexes.c
  src/core/campaign_algorithms.c
  src/core/campaign_records.c
  src/core/campaign_networks.c
  src/core/campaign_sorts.c
  src/core/campaign_patterns.c
  src/core/campaign_craft.c
  src/core/campaign_threads.c
  src/core/campaign_bits.c
  src/core/campaign_fluent.c
  src/core/campaign_layouts.c
  src/core/campaign_callbacks.c
  src/core/campaign_behaviors.c
  src/core/campaign_data.c
  src/core/campaign_passing.c
  src/core/campaign_texts.c
  src/core/campaign_kernel.c
  src/core/kernel_screen.c
  src/core/campaign_devices.c
  src/core/kernel_devices.c
  src/core/campaign_kmemory.c
  src/core/kernel_memory.c
  src/core/campaign_ktasks.c
  src/core/kernel_tasks.c
  src/core/campaign_kshell.c
  src/core/kernel_shell.c
  src/core/campaign_kpaging.c
  src/core/kernel_paging.c
  src/core/campaign_kboot.c
  src/core/kernel_boot.c
  src/progress/brain.c
  src/core/farm.c
  src/core/worktree.c
  src/arena/arena.c
  src/arena/arena_check.c
  src/arena/turn.c
  src/arena/turn_moves.c
  src/arena/turn_actions.c
  src/arena/arena_hash.c
  src/arena/arena_text.c
  src/arena/bugs.c
  src/arena/ecology.c
  src/arena/colony.c
  src/arena/colony_works.c
  src/arena/colony_economy.c
  src/arena/colony_orders.c
  src/arena/thinking.c
  src/arena/classes.c
  src/arena/materials.c
  src/arena/effort.c
  src/arena/crafts.c
  src/arena/gear.c
  src/arena/traps.c
  src/arena/traps_acts.c
  src/arena/vocations.c
  src/arena/api_words.c
  src/arena/words_rat.c
  src/arena/words_map.c
  src/arena/words_acts.c
  src/arena/words_colony.c
  src/arena/words_works.c
  src/arena/words_items.c
  src/arena/words_wilds.c
  src/arena/words_rounds.c
  src/arena/words_callbacks.c
  src/arena/word_help.c
  src/arena/word_card.c
  src/arena/victory.c
  src/arena/archive.c
  src/arena/faults.c
  src/arena/rounds.c
  src/arena/run.c
  src/arena/modules.c
  src/arena/tasks.c
  src/arena/task_proof.c
  src/arena/task_draw.c
  src/arena/task_words.c
  src/arena/run_lib.c
  src/core/code_text.c
  src/arena/run_modules.c
  src/arena/run_tasks.c
  src/arena/run_proof.c
  src/arena/run_rival.c
  src/arena/run_files.c
  src/arena/match_save.c
  src/arena/match_old.c
  src/arena/round_words.c
  src/arena/spells.c
  src/arena/mapgen.c
  src/arena/route.c
  src/arena/rivals.c
  src/arena/rival_library.c
  src/arena/rival_colony.c
  src/arena/rival_trail.c
  src/arena/rival_plans.c
  src/arena/rival_parts.c
  src/arena/bot.c
  src/arena/bot_plan.c
  src/arena/bot_api.c
  src/arena/bot_api_world.c
  src/arena/bot_api_goods.c
  src/arena/bot_api_colony.c
  src/arena/bot_api_shared.c
  src/arena/bot_api_acts.c
  src/arena/bot_api_studies.c
  src/arena/bot_tests.c
  src/arena/drills.c
  src/arena/drill_worlds.c
  src/arena/drill_judge.c
  src/arena/drill_rat.c
  src/arena/drill_nest.c
  src/arena/drill_works.c
  src/arena/drill_items.c
  src/arena/drill_rounds.c
  src/arena/drill_events.c
  src/arena/drill_field.c
  src/arena/drill_news.c
  src/arena/drill_modules.c
  src/arena/profile.c
  src/arena/breaks.c
  src/arena/match.c
    src/arena/feedback.c
  src/arena/rewind.c
  src/arena/chronicle.c
  src/arena/trace.c src/arena/signs.c
  src/arena/waste.c
  src/arena/ledger.c
  src/arena/reactions.c
  src/arena/waste_text.c
  src/arena/scenarios.c
  src/progress/project.c
  src/progress/save_files.c
  src/core/files.c
  src/core/process.c
  src/core/saves.c
  src/core/tutorial.c
  src/guide/guide.c
  src/guide/guide_cards_start.c
  src/guide/guide_cards_tools.c
  src/guide/guide_cards_play.c
  src/guide/guide_profile.c
  src/guide/handbook.c
  src/guide/handbook_tools.c
  src/guide/handbook_basics.c
  src/guide/handbook_memory.c
  src/guide/handbook_advanced.c
  src/guide/handbook_arena.c
  src/guide/handbook_guides.c
  src/guide/handbook_battle.c
  src/guide/handbook_patterns.c
  src/guide/handbook_kernel.c
  src/guide/handbook_run.c src/guide/handbook_colony.c
  src/guide/handbook_memories.c
  src/guide/activity.c
  src/guide/ladder.c
  src/guide/live_code.c
  src/guide/call_site.c
  src/guide/coach_steps.c
  src/guide/coach_match.c
  src/guide/now_fields.c
  src/guide/ladder_basics.c
  src/guide/ladder_memory.c
  src/guide/ladder_structs.c
  src/guide/ladder_patterns.c
  src/guide/ladder_kernel.c
  src/guide/ladder_fields.c
  src/guide/ladder_chapters.c
  src/guide/ladder_problems.c
  src/guide/ladder_memories.c
  src/guide/ladder_rounds.c
  src/guide/ladder_tasks.c
  src/guide/ladder_drills.c
  src/guide/whys.c
  src/guide/whys_map.c
  src/guide/whys_code.c
  src/guide/whys_memory.c
  src/guide/coach.c
  src/guide/coach_tasks.c
  src/guide/coach_findings.c
  src/guide/coach_program.c
  src/guide/tier.c
  src/guide/topics.c
  src/guide/knowledge.c
  src/guide/trail.c
  src/guide/route.c
  src/progress/progress.c
  src/arena/fields.c
  src/arena/field_basics.c
  src/arena/field_basics_en.c
  src/arena/field_lessons.c
  src/arena/field_searches.c
  src/arena/field_searches_en.c
  src/arena/field_behaviors.c
  src/arena/field_behaviors_en.c
  src/arena/field_plans.c
  src/arena/field_plans_en.c
  src/arena/field_works.c
  src/shell/line.c
  src/shell/shell.c
  src/shell/shell_files.c
  src/shell/shell_guess.c
  src/shell/versions.c
  src/core/history.c
  src/battle/conquest.c
  src/battle/difficulty.c
  src/battle/bench.c
  src/battle/run_script.c
  src/battle/matches.c
  src/battle/league.c
  src/core/line_diff.c
)
target_include_directories(ratos_core PUBLIC src)
ratos_warnings(ratos_core)
if(NOT MSVC)
  target_link_libraries(ratos_core PUBLIC m)
endif()

# --- game -------------------------------------------------------------------
if(RATOS_BUILD_GAME)
  add_executable(ratos
    src/main.c
    src/scenes/notice.c
    src/scenes/leave_box.c
    src/app/startup.c
    src/app/display.c
    src/app/settings.c
    src/app/window.c
    src/app/script.c
    src/app/pace.c
    src/app/record.c
    src/term/render.c
    src/fx/crt.c
    src/fx/beep.c
    src/fx/music.c
    src/scenes/boot.c
    src/scenes/desk.c
    src/scenes/story.c
    src/scenes/catalog.c
    src/scenes/memories/scene.c
    src/scenes/memories/work.c
    src/scenes/memories/pages.c
    src/scenes/memories/exercise.c
    src/scenes/memories/inspector.c
    src/scenes/memories/archive.c
    src/scenes/memories/lab.c
    src/scenes/memories/native.c
    src/scenes/drill/scene.c
    src/scenes/drill/draw.c
    src/scenes/drill/panel.c
    src/scenes/guide.c
    src/scenes/guide_hub.c
    src/scenes/guide_route.c
    src/scenes/next_step.c
    src/scenes/guide_card.c
    src/scenes/guide_sandbox.c
    src/scenes/terminal.c
    src/scenes/terminal_commands.c
    src/scenes/terminal_kernel.c
    src/scenes/art.c
    src/scenes/studio/scene.c
    src/scenes/studio/missions.c
    src/scenes/studio/input.c
    src/scenes/studio/draw.c
    src/scenes/studio/panel.c
    src/scenes/studio/pen.c
    src/scenes/studio/lesson_view.c
    src/scenes/studio/memory_view.c
    src/scenes/studio/campaign_view.c
    src/scenes/editor_view.c
    src/scenes/editor_draw.c
  src/scenes/todo_notes.c
    src/scenes/page_view.c
    src/scenes/snapshot_view.c
    src/scenes/handbook_view.c
    src/scenes/mentor_view.c
    src/scenes/studio/brief.c
    src/scenes/arena/brief.c
    src/scenes/memories/brief.c
    src/scenes/drill/brief.c
    src/scenes/tutorial_view.c
    src/scenes/game.c
    src/scenes/title/scene.c
    src/scenes/title/saves_view.c
    src/scenes/title/options.c
    src/scenes/arena/scene.c
    src/scenes/arena/viewer.c
    src/scenes/arena/session.c
    src/scenes/arena/session_build.c
    src/scenes/arena/session_turns.c
    src/scenes/arena/session_end.c
    src/scenes/arena/session_drive.c
    src/scenes/arena/tabs.c
    src/scenes/arena/ui.c
    src/scenes/arena/play_hint.c
    src/scenes/arena/ops.c
    src/scenes/arena/ops_input.c
    src/scenes/arena/ops_log.c
    src/scenes/arena/ops_panels.c
    src/scenes/arena/legend.c
    src/scenes/arena/board.c
    src/scenes/arena/picture.c
    src/scenes/arena/side_panels.c
    src/scenes/arena/turn_fx.c
    src/scenes/arena/setup.c
    src/scenes/arena/league_view.c
    src/scenes/arena/report.c
    src/scenes/arena/replay.c
    src/scenes/arena/round_view.c
    src/scenes/arena/run_view.c
    src/scenes/arena/run_desk.c
    src/scenes/arena/run_keep.c
    src/scenes/arena/draft.c
    src/scenes/arena/director.c
    src/scenes/arena/told_view.c
    src/scenes/arena/bench_view.c
    src/scenes/arena/draft_art.c
    src/scenes/arena/stock_view.c
    src/scenes/code_line.c
    src/scenes/arena/code.c
    src/scenes/arena/code_prompt.c
    src/scenes/arena/code_input.c
    src/scenes/arena/code_draw.c
    src/scenes/arena/monitor.c
    src/scenes/arena/troops_view.c
    src/scenes/arena/troops_detail.c
    src/scenes/arena/stores_view.c
    src/scenes/arena/economy_view.c
    src/scenes/arena/tactics_view.c
    src/scenes/arena/profiler_view.c
    src/scenes/arena/events_view.c
    src/scenes/arena/ranking_view.c
    src/scenes/arena/graph.c
    src/scenes/arena/waste_view.c
    src/scenes/arena/docs.c
    src/scenes/arena/doc_pages.c
    src/scenes/arena/doc_api_pages.c
    src/scenes/arena/doc_rule_pages.c
    src/scenes/arena/doc_battle_pages.c
  )
  target_link_libraries(ratos PRIVATE ratos_core raylib)
  target_compile_definitions(ratos PRIVATE RATOS_VERSION="${PROJECT_VERSION}")
  ratos_warnings(ratos)
  if(WIN32)
    # Icon and version metadata of ratos.exe
    enable_language(RC)
    set(RATOS_ICON_ICO "${CMAKE_SOURCE_DIR}/assets/icons/ratos.ico")
    configure_file(packaging/windows/ratos.rc.in ${CMAKE_BINARY_DIR}/ratos.rc @ONLY)
    target_sources(ratos PRIVATE ${CMAKE_BINARY_DIR}/ratos.rc)
    set_target_properties(ratos PROPERTIES WIN32_EXECUTABLE $<CONFIG:Release>)
    if(MSVC)
      target_link_options(ratos PRIVATE $<$<CONFIG:Release>:/ENTRY:mainCRTStartup>)
    endif()
  endif()
endif()

# --- ratvm: runs one C file on the game's own VM, outside the window ----------
# The player's code never reaches a system compiler: the RatVM inside
# ratos_core runs it. This command-line front end ships with the game.
add_executable(ratvm tools/ratvm.c)
target_link_libraries(ratvm PRIVATE ratos_core)
target_compile_definitions(ratvm PRIVATE RATOS_VERSION="${PROJECT_VERSION}")
ratos_warnings(ratvm)

# --- memlab: real allocators, measured outside the game ------------------------
# The native laboratory of Rat Memories starts it. It only runs the loads
# written in src/memlab, never the player's code. jemalloc is built where the
# headers of third_party/jemalloc fit; elsewhere memlab says it is missing.
add_executable(memlab src/memlab/main.c src/memlab/loads.c src/memlab/allocators.c src/memlab/os.c)
target_include_directories(memlab PRIVATE src)
ratos_warnings(memlab)
string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" processor)
if(RATOS_JEMALLOC AND CMAKE_SIZEOF_VOID_P EQUAL 8 AND
   (APPLE OR (processor MATCHES "^(x86_64|amd64)$" AND CMAKE_SYSTEM_NAME MATCHES "^(Linux|Windows)$")))
  add_subdirectory(third_party/jemalloc)
  target_link_libraries(memlab PRIVATE ratos_jemalloc)
  target_compile_definitions(memlab PRIVATE RATOS_JEMALLOC)
else()
  message(STATUS "RatOS: memlab without jemalloc")
endif()
if(WIN32)
  target_link_libraries(memlab PRIVATE psapi)
else()
  find_package(Threads REQUIRED)
  target_link_libraries(memlab PRIVATE Threads::Threads)
endif()
if(NOT MSVC)
  # In a build with sanitizers it would measure their malloc, not the system's.
  target_compile_options(memlab PRIVATE -fno-sanitize=all)
  target_link_options(memlab PRIVATE -fno-sanitize=all)
endif()

# --- install (cmake --install) ----------------------------------------------
include(GNUInstallDirs)
if(RATOS_BUILD_GAME)
  install(TARGETS ratos RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
install(TARGETS ratvm memlab RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES README.md BETA_READINESS.md LICENSE.txt DESTINATION ${CMAKE_INSTALL_DOCDIR} OPTIONAL)
install(DIRECTORY docs/ DESTINATION ${CMAKE_INSTALL_DOCDIR}/docs)
install(FILES assets/fonts/OFL.txt DESTINATION ${CMAKE_INSTALL_DOCDIR}/licenses RENAME FONT-OFL.txt)
install(FILES third_party/jemalloc/COPYING DESTINATION ${CMAKE_INSTALL_DOCDIR}/licenses RENAME JEMALLOC-COPYING.txt)

# --- tests ------------------------------------------------------------------
if(RATOS_BUILD_TESTS)
  enable_testing()
  add_executable(ratos_tests
    tests/test_main.c
    tests/test_split.c
    tests/test_term.c
    tests/test_vm.c
    tests/test_messages.c
    tests/test_vm_project.c
    tests/test_worktree.c
    tests/test_arena.c
    tests/test_match.c
    tests/test_vm_memory.c
    tests/test_vm_threads.c
    tests/test_vm_callbacks.c
    tests/trials_advanced.c
    tests/trials_pointing.c
    tests/trials_kernel.c
    tests/test_kernel.c
    tests/test_vm_types.c
    tests/test_shell.c
    tests/test_versions.c
    tests/test_campaign.c
    tests/test_teaching.c
    tests/test_editor.c
    tests/test_player.c
    tests/test_saves.c
    tests/test_handbook.c
    tests/test_knowledge.c
    tests/test_route.c
    tests/test_academy.c
    tests/test_modes.c
    tests/test_trail.c
    tests/test_mentor.c
    tests/test_now.c
    tests/test_battle.c
    tests/test_battle_works.c
    tests/test_rivals.c
    tests/test_conquest.c
    tests/test_run.c
    tests/test_tasks.c
    tests/test_waste.c
    tests/test_ledger.c
    tests/test_bench.c
    tests/test_notices.c
    tests/test_rounds.c
    tests/test_trades.c
    tests/test_materials.c
    tests/test_crafts.c
    tests/test_costs.c
    tests/test_frontier.c
    tests/test_gear.c
    tests/test_traps.c
    tests/stage.c
    src/scenes/arena/doc_pages.c
    src/scenes/arena/doc_api_pages.c
    src/scenes/arena/doc_rule_pages.c
    src/scenes/arena/doc_battle_pages.c
    src/scenes/page_view.c
    src/scenes/code_line.c
    tests/test_replay.c
    tests/test_dnb.c
    tests/test_story.c
    tests/test_catalog.c
    tests/test_memories.c
    tests/test_native.c
    tests/test_drills.c)
  target_link_libraries(ratos_tests PRIVATE ratos_core)
  target_compile_definitions(ratos_tests PRIVATE RATOS_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
                             RATOS_MEMLAB_DIR="$<TARGET_FILE_DIR:memlab>"
                             $<$<TARGET_EXISTS:ratos_jemalloc>:RATOS_JEMALLOC>)
  add_dependencies(ratos_tests memlab)
  if(UNIX)
    target_link_libraries(ratos_tests PRIVATE m)
  endif()
  ratos_warnings(ratos_tests)
  add_executable(vm_generated tests/vm_generated.c)
  target_link_libraries(vm_generated PRIVATE ratos_core)
  ratos_warnings(vm_generated)
  add_test(NAME generated COMMAND vm_generated)
  add_executable(old_saves tests/old_saves.c)
  target_link_libraries(old_saves PRIVATE ratos_core)
  ratos_warnings(old_saves)
  add_test(NAME old_saves COMMAND old_saves ${CMAKE_SOURCE_DIR}/tests/saves)
  add_test(NAME unit COMMAND ratos_tests)
  # Journeys through several modules and the disk, closing and reopening.
  add_executable(ratos_integration tests/integration.c tests/trials_advanced.c)
  target_link_libraries(ratos_integration PRIVATE ratos_core)
  ratos_warnings(ratos_integration)
  add_test(NAME integration COMMAND ratos_integration)
  add_executable(kernel_export tests/kernel_export.c)
  target_link_libraries(kernel_export PRIVATE ratos_core)
  ratos_warnings(kernel_export)
  # The documents against the source, when Python is around: links,
  # anchors, stated counts and the RatVM reference.
  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(Python3_Interpreter_FOUND)
    add_executable(save_probe tests/save_probe.c src/core/files.c)
    target_include_directories(save_probe PRIVATE src)
    target_compile_definitions(save_probe PRIVATE RATOS_TEST_IO)
    ratos_warnings(save_probe)
    add_test(NAME save_faults COMMAND ${Python3_EXECUTABLE} -B
             ${CMAKE_SOURCE_DIR}/tests/save_faults.py $<TARGET_FILE:save_probe>)
    # The RatKernel in QEMU; skipped where there is no QEMU or toolchain.
    add_test(NAME kernel_boot COMMAND ${Python3_EXECUTABLE} -B
             ${CMAKE_SOURCE_DIR}/tests/kernel_boot.py $<TARGET_FILE:kernel_export>)
    set_tests_properties(kernel_boot PROPERTIES SKIP_RETURN_CODE 77)
    add_test(NAME ci_version COMMAND ${Python3_EXECUTABLE} -B ${CMAKE_SOURCE_DIR}/tests/test_ci_version.py)
    # Layers, cycles, borders and complexity; and that the check catches them.
    add_test(NAME architecture COMMAND ${Python3_EXECUTABLE} -B ${CMAKE_SOURCE_DIR}/tools/archcheck.py)
    add_test(NAME architecture_rules COMMAND ${Python3_EXECUTABLE} -B ${CMAKE_SOURCE_DIR}/tests/test_archcheck.py)
    add_test(NAME docs COMMAND ${Python3_EXECUTABLE} -B ${CMAKE_SOURCE_DIR}/tools/doccheck.py)
  endif()
  add_executable(balance EXCLUDE_FROM_ALL tools/balance.c)
  target_link_libraries(balance PRIVATE ratos_core)
  ratos_warnings(balance)
  add_executable(stalemate EXCLUDE_FROM_ALL tools/stalemate.c)
  target_link_libraries(stalemate PRIVATE ratos_core)
  ratos_warnings(stalemate)
  add_executable(runs EXCLUDE_FROM_ALL tools/runs.c)
  target_link_libraries(runs PRIVATE ratos_core)
  ratos_warnings(runs)
  add_executable(ost_export EXCLUDE_FROM_ALL tools/ost_export.c)
  target_link_libraries(ost_export PRIVATE ratos_core)
  ratos_warnings(ost_export)
  if(UNIX)
    add_test(NAME differential COMMAND ${CMAKE_SOURCE_DIR}/tests/differential.sh
             $<TARGET_FILE:ratvm> ${CMAKE_C_COMPILER} ${CMAKE_SOURCE_DIR}/tests/c)
  endif()
endif()
