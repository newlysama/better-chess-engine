#----- tests/engine/meson.build -----#

#- Source File -#
tests_engine_src = files(
    'test_benchmark.cpp',
    'test_engine_player.cpp',
    'test_evaluation.cpp',
    'test_fen_constructor.cpp',
    'test_fen_export.cpp',
    'test_game_status.cpp',
    'test_hash.cpp',
    'test_make_unmake.cpp',
    'test_movegen.cpp',
    'test_perft.cpp',
    'test_search.cpp',
    'test_see.cpp',
    'test_uci.cpp'
)

#- Tests Library -#
tests_engine_lib = library(
  'tests_engine',
  tests_engine_src,
  include_directories: [inc_src],
  dependencies: [engine_dep, benchmark_dep, gtest_dep]
)

#- Exportable Module -#
tests_engine_dep = declare_dependency(
  link_with: tests_engine_lib,
  include_directories: [inc_src],
  dependencies: [engine_dep, benchmark_dep, gtest_dep]
)
