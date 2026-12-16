#----- src/uci/meson.build -----#


#- Source files -#
uci_src = files(
  'uci_engine.cpp'
)

#- Dependencies -#
threads_dep = dependency('threads')

#- UCI Library -#
uci_lib = library(
  'uci',
  uci_src,
  include_directories: [inc_src],
  dependencies: [engine_dep, threads_dep]
)

#- Exportable Module -#
uci_dep = declare_dependency(
  link_with: uci_lib,
  include_directories: [inc_src],
  dependencies: [engine_dep, threads_dep]
)
