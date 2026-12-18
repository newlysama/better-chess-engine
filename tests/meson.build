#----- tests/meson.build -----#

#- Depedency: Google Test -#
gtest_dep = dependency(
  'gtest',
  required: true
)

gtest_main_dep  = dependency(
  'gtest_main',
  required: true
)

#- Subdirs -#
subdir('engine/')
subdir('server/')
subdir('uci/')
subdir('main/')

#- Tests executable -#
test_exe = executable('test_engine',
  sources: tests_engine_src,
  dependencies: [tbb_dep, gtest_dep, gtest_main_dep, tests_engine_dep],
  include_directories: inc_src,
)

test('run-tests', test_exe)

#- Server tests executable -#
test_server_exe = executable('test_server',
  sources: tests_server_src,
  dependencies: [gtest_dep, gtest_main_dep, server_core_dep],
  include_directories: inc_src,
)

test('run-server-tests', test_server_exe)

test_uci_exe = executable('test_uci',
  sources: tests_uci_src,
  dependencies: [gtest_dep, gtest_main_dep, uci_dep],
  include_directories: inc_src,
)

test('run-uci-tests', test_uci_exe)

#- Options tests executable -#
test_options_exe = executable('test_options',
  sources: tests_main_src,
  dependencies: [gtest_dep, gtest_main_dep, engine_dep, benchmark_dep],
  include_directories: inc_src,
)

test('run-options-tests', test_options_exe)
