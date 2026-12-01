cmake_minimum_required(VERSION 3.25.0)

# --- VST3 SDK location (default: ../sdks/vst3sdk next to this project) ---------------------
set(vst3sdk_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../sdks/vst3sdk" CACHE PATH "Path to the VST3 SDK")
if(NOT EXISTS "${vst3sdk_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "VST3 SDK not found at ${vst3sdk_SOURCE_DIR}")
endif()

option(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES "" OFF)
option(SMTG_ENABLE_VST3_HOSTING_EXAMPLES "" OFF)
option(SMTG_CREATE_PLUGIN_LINK "" OFF)   # we install with scripts/install.ps1 instead
option(SMTG_USE_STATIC_CRT "" ON)        # no VC++ runtime needed on the user's PC

project(UptempoKick VERSION 1.0.0 DESCRIPTION "High Voltage Kick VST3")

set(SMTG_VSTGUI_ROOT "${vst3sdk_SOURCE_DIR}")
add_subdirectory(${vst3sdk_SOURCE_DIR} ${PROJECT_BINARY_DIR}/vst3sdk)
smtg_enable_vst3_sdk()

smtg_add_vst3plugin(UptempoKick
    source/version.h
    source/plugids.h
    source/params.h
    source/presets.h
    source/macros.h
    source/state.h
    source/entry.cpp
    source/processor.h
    source/processor.cpp
    source/controller.h
    source/controller.cpp
    source/ui/theme.h
    source/ui/drawing.h
    source/ui/background.h
    source/ui/background.cpp
    source/ui/knob.h
    source/ui/knob.cpp
    source/ui/selector.h
    source/ui/selector.cpp
    source/ui/kickpreview.h
    source/ui/kickpreview.cpp
    source/ui/icons_data.h
    source/ui/credits.h
    source/ui/credits.cpp
    source/ui/openurl.h
    source/ui/openurl.cpp
    source/ui/texture.h
    source/ui/texture.cpp
    source/ui/vumeter.h
    source/ui/vumeter.cpp
    source/ui/capimage.h
    source/ui/capview.h
    source/ui/capview.cpp
    source/dsp/halfband_coefs.h
    source/dsp/biquad.h
    source/dsp/envelopes.h
    source/dsp/kickengine.h
    source/dsp/kickengine.cpp
    source/dsp/ott.h
    source/dsp/limiter.h
    source/dsp/sanatorium.h
    source/dsp/meter.h
    source/ui/editor.h
    source/ui/editor.cpp
)

target_link_libraries(UptempoKick PRIVATE sdk vstgui_support)
target_compile_features(UptempoKick PRIVATE cxx_std_17)

if(MSVC)
    target_compile_options(UptempoKick PRIVATE /utf-8 /W3)
endif()

if(SMTG_WIN)
    target_sources(UptempoKick PRIVATE resource/win32resource.rc)
endif()

# Display fonts (SIL OFL) -> <bundle>/Contents/Resources/Fonts. VSTGUI loads every font in that folder
# on Windows 10+ (DirectWrite font set). Licenses ship next to them. See docs/UI_STYLE.md §3.
smtg_target_add_plugin_resources(UptempoKick
    RESOURCES
        resource/fonts/Federo-Regular.ttf
        resource/fonts/Limelight-Regular.ttf
    OUTPUT_SUBDIRECTORY Fonts
)
# Halftone textures (UI_STYLE.md §6.13): black dots + alpha, blends baked at editor open (texture.cpp).
smtg_target_add_plugin_resources(UptempoKick
    RESOURCES
        resource/textures/halftone_big.png
        resource/textures/halftone_tile.png
    OUTPUT_SUBDIRECTORY Textures
)
# Capacitor image (CAPACITOR_SPEC §5): 3 art layers + baked fade mask (lab/gen_capacitor_mask.py).
smtg_target_add_plugin_resources(UptempoKick
    RESOURCES
        resource/capacitor/capacitor_body.png
        resource/capacitor/capacitor_skeleton.png
        resource/capacitor/capacitor_rays.png
        resource/capacitor/capacitor_mask.png
        resource/capacitor/capacitor_glow.png
    OUTPUT_SUBDIRECTORY Capacitor
)
# Font licenses: NOT in Fonts/ (VSTGUI tries to load every file there as a font).
smtg_target_add_plugin_resources(UptempoKick
    RESOURCES
        resource/fonts/OFL-Federo.txt
        resource/fonts/OFL-Limelight.txt
    OUTPUT_SUBDIRECTORY Licenses
)
