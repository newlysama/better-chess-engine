#----- src/main/server_runner/meson.build -----#

#- Source File -#
server_runner_src = files('server_runner.cpp')

#- Server Runner Library -#
server_runner_lib = library(
  'server_runner',
  server_runner_src,
  include_directories: [inc_src],
  dependencies: [logging_dep, server_network_dep]
)

#- Exportable Module -#
server_runner_dep = declare_dependency(
  link_with: server_runner_lib,
  include_directories: [inc_src],
  dependencies: [logging_dep, server_network_dep]
)
