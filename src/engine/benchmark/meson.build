#----- src/engine/benchmark/meson.build -----#


#- Source files -#
benchmark_src = files(
  'perft_benchmark.cpp',
  'report.cpp',
  'search_benchmark.cpp'
)

#- Benchmark Library -#
benchmark_lib = library(
  'benchmarks',
  benchmark_src,
  include_directories: [inc_src],
  dependencies: [engine_dep, tbb_dep]
)

#- Exportable Module -#
benchmark_dep = declare_dependency(
  link_with: benchmark_lib,
  include_directories: [inc_src],
  dependencies: [engine_dep, tbb_dep]
)
