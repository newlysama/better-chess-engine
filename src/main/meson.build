#----- src/main/meson.build -----#

#- Source File -#
app_src = files('main.cpp')

#- Depedencies -#
main_deps = [logging_dep, engine_dep, benchmark_dep, tbb_dep]

# If we compile with -Dconsole=true, compile the console_runner
if console == true
  subdir('console_runner/')
  main_deps += console_runner_dep
endif

# If we compile with -Dserver=true, compile the server_runner
if server == true
  subdir('server_runner/')
  main_deps += server_runner_dep
endif

# If we compile with both, compile the online_runner (play on a server from the console)
if uci == true
  main_deps += uci_dep
endif

if console == true and server == true
  subdir('online_runner/')
  main_deps += online_runner_dep
endif

#- Chess Executable -#
executable(
  'chess',
  app_src,
  include_directories: [inc_src],
  dependencies: main_deps
)
