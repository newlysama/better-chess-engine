#----- src/meson.build -----#

#- Subdirs -#

subdir('logging/')
subdir('engine/')

if console == true
    subdir('ui/console/')
endif

# The server's core is also built in test mode, to be tested
if server == true or mode == 'test'
    subdir('server/')
endif

if mode != 'test'
    subdir('main/')
endif