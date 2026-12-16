#----- src/server/core/meson.build -----#

#- Source File -#
server_core_src = files(
  'lobby.cpp',
  'engine_player.cpp',
  'room.cpp'
)

#- Depedency: nlohmann json -#
json_dep = dependency(
  'nlohmann_json',
  include_type: 'system',
  required: true
)

#- Server Core Library -#
server_core_lib = library(
  'server_core',
  server_core_src,
  include_directories: [inc_src],
  dependencies: [logging_dep, engine_dep, json_dep]
)

#- Exportable Module -#
server_core_dep = declare_dependency(
  link_with: server_core_lib,
  include_directories: [inc_src],
  dependencies: [logging_dep, engine_dep, json_dep]
)
