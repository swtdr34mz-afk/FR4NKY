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
    ${FR4NKY_DSP_DIR}/sol/params.cpp
    ${FR4NKY_DSP_DIR}/sol/engine.cpp
    ${FR4NKY_DSP_DIR}/sol/presets.cpp
    ${FR4NKY_DSP_DIR}/dro/engine.cpp
    ${FR4NKY_DSP_DIR}/dro/fx.cpp
    ${FR4NKY_DSP_DIR}/dro/params.cpp
    ${FR4NKY_DSP_DIR}/dro/presets.cpp
    ${FR4NKY_DSP_DIR}/fikh/fikh_core.c
    ${FR4NKY_DSP_DIR}/fikh/FikhEngine.cpp
    ${FR4NKY_DSP_DIR}/col/ColDrone.cpp
    ${FR4NKY_DSP_DIR}/sr/schallraum.c
    ${FR4NKY_DSP_DIR}/sr/params.c
    ${FR4NKY_DSP_DIR}/sr/ShimmerRoom.cpp
    ${FR4NKY_DSP_DIR}/Stage2.cpp)
