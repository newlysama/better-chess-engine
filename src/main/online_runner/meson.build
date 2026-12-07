#----- src/main/online_runner/meson.build -----#

#- Source File -#
online_runner_src = files('online_runner.cpp')

#- Online Runner Library (json_dep comes from src/server/core/) -#
online_runner_lib = library(
  'online_runner',
  online_runner_src,
  include_directories: [inc_src],
  dependencies: [logging_dep, engine_dep, console_ui_dep, client_dep, json_dep]
)

#- Exportable Module -#
online_runner_dep = declare_dependency(
  link_with: online_runner_lib,
  include_directories: [inc_src],
  dependencies: [logging_dep, engine_dep, console_ui_dep, client_dep, json_dep]
)
