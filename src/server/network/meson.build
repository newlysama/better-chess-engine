#----- src/server/network/meson.build -----#

#- Source File -#
server_network_src = files(
  'engine_pool.cpp',
  'session.cpp',
  'websocket_server.cpp'
)

#- Depedencies: Boost (Asio / Beast, header only) and threads -#
boost_dep = dependency(
  'boost',
  version: '>=1.81',
  include_type: 'system',
  required: true
)

threads_dep = dependency('threads')

#- Server Network Library -#
server_network_lib = library(
  'server_network',
  server_network_src,
  include_directories: [inc_src],
  dependencies: [logging_dep, server_core_dep, boost_dep, threads_dep]
)

#- Exportable Module -#
server_network_dep = declare_dependency(
  link_with: server_network_lib,
  include_directories: [inc_src],
  dependencies: [logging_dep, server_core_dep, boost_dep, threads_dep]
)
