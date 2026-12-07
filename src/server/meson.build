#----- src/server/meson.build -----#

#- Subdirs -#
subdir('core/')

# The network layer is only needed to run the server
if server == true
    subdir('network/')
endif
