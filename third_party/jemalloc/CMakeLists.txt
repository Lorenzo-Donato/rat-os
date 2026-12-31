# The real jemalloc, for the native laboratory of Rat Memories. Its sources
# are downloaded; the headers its "configure" would write are here, because
# Windows has no shell to run it. See README.md.
include(FetchContent)
FetchContent_Declare(
  jemalloc
  URL https://github.com/jemalloc/jemalloc/releases/download/5.4.0/jemalloc-5.4.0.tar.bz2
  URL_HASH SHA256=200776fac271093e7c2f21edd6d62657ecd2be578d9328633f2a86bfa6ef4f1d
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(jemalloc)

set(names
  arena.c
  arenas_management.c
  background_thread.c
  base.c
  bin.c
  bin_info.c
  bitmap.c
  buf_writer.c
  cache_bin.c
  ckh.c
  conf.c
  counter.c
  ctl.c
  decay.c
  div.c
  ecache.c
  edata.c
  edata_cache.c
  ehooks.c
  emap.c
  eset.c
  exp_grow.c
  extent.c
  extent_dss.c
  extent_mmap.c
  fxp.c
  hpa.c
  hpa_central.c
  hpa_hooks.c
  hpa_utils.c
  hpdata.c
  inspect.c
  jemalloc.c
  jemalloc_fork.c
  jemalloc_init.c
  large.c
  log.c
  malloc_dispatch.c
  malloc_io.c
  mutex.c
  nstime.c
  pa.c
  pa_extra.c
  pac.c
  pages.c
  peak_event.c
  prof.c
  prof_data.c
  prof_log.c
  prof_recent.c
  prof_stats.c
  prof_sys.c
  psset.c
  rtree.c
  safety_check.c
  san.c
  san_bump.c
  sc.c
  sec.c
  stats.c
  sz.c
  tcache.c
  test_hooks.c
  thread_event.c
  thread_event_registry.c
  ticker.c
  tsd.c
  util.c
  witness.c
)
list(TRANSFORM names PREPEND "${jemalloc_SOURCE_DIR}/src/")
add_library(ratos_jemalloc STATIC ${names})

if(WIN32)
  set(headers ${CMAKE_CURRENT_SOURCE_DIR}/windows)
elseif(APPLE)
  set(headers ${CMAKE_CURRENT_SOURCE_DIR}/macos)
else()
  set(headers ${CMAKE_CURRENT_SOURCE_DIR}/linux)
endif()
# Ours first: the download has no jemalloc.h of its own.
target_include_directories(ratos_jemalloc SYSTEM PUBLIC ${headers})
target_include_directories(ratos_jemalloc PRIVATE ${jemalloc_SOURCE_DIR}/include)
target_compile_definitions(ratos_jemalloc PUBLIC JEMALLOC_EXPORT= PRIVATE JEMALLOC_NO_PRIVATE_NAMESPACE _REENTRANT)
set_target_properties(ratos_jemalloc PROPERTIES C_EXTENSIONS ON)
if(MSVC)
  # jemalloc.h includes strings.h, which Visual C++ does not have.
  target_include_directories(ratos_jemalloc SYSTEM PUBLIC ${jemalloc_SOURCE_DIR}/include/msvc_compat)
  target_compile_options(ratos_jemalloc PRIVATE /w)
else()
  target_compile_definitions(ratos_jemalloc PRIVATE _GNU_SOURCE)
  # A sanitizer of the game's own build has nothing to say about it.
  target_compile_options(ratos_jemalloc PRIVATE -w -fno-sanitize=all)
  if(NOT WIN32)
    find_package(Threads REQUIRED)
    target_link_libraries(ratos_jemalloc PUBLIC Threads::Threads m)
  endif()
endif()
