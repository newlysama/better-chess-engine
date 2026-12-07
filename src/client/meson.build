#----- src/client/meson.build -----#

#- Source File -#
client_src = files('websocket_client.cpp')

#- Client Library (boost_dep and threads_dep come from src/server/network/) -#
client_lib = library(
  'client',
  client_src,
  include_directories: [inc_src],
  dependencies: [logging_dep, boost_dep, threads_dep]
)

#- Exportable Module -#
client_dep = declare_dependency(
  link_with: client_lib,
  include_directories: [inc_src],
  dependencies: [logging_dep, boost_dep, threads_dep]
)
