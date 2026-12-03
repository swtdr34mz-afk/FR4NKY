# the engine's sources (the plugin, the tests and the picture tool all build them)
set(FR4NKY_DSP_DIR ${CMAKE_CURRENT_LIST_DIR})
set(FR4NKY_DSP
    ${FR4NKY_DSP_DIR}/Engine.cpp
    ${FR4NKY_DSP_DIR}/Params.cpp
    ${FR4NKY_DSP_DIR}/Presets.cpp
    ${FR4NKY_DSP_DIR}/pk/Wavetables.cpp
    ${FR4NKY_DSP_DIR}/hy/Waves.cpp
    ${FR4NKY_DSP_DIR}/tz/timezone.c
    ${FR4NKY_DSP_DIR}/tz/params.c
    ${FR4NKY_DSP_DIR}/sol/fx.cpp
    ${FR4NKY_DSP_DIR}/sol/params.cpp)
