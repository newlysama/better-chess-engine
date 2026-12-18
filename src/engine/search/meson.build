#----- src/engine/search/meson.build -----#


#- Source files -#
search_src = files(
  'engine_player.cpp',
  'evaluation.cpp',
  'search.cpp',
  'see.cpp'
)

#- Search Library -#
search_lib = library(
  'search',
  search_src,
  include_directories: [inc_src],
  dependencies: [game_dep]
)

#- Exportable Module -#
search_dep = declare_dependency(
  link_with: search_lib,
  include_directories: [inc_src],
  dependencies: [game_dep]
)
