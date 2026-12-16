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

# The WebSocket client, to play on a server from the console
if uci == true or mode == 'test'
    subdir('uci/')
endif

if console == true and server == true
    subdir('client/')
endif

if mode != 'test'
    subdir('main/')
endif