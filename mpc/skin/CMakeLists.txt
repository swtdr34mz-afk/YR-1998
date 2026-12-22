# YR-1998's MPC skin renderer: the VST3's own art (src/Art.cpp, src/Parts.cpp with res/parts, src/Theme.h), each MPC page drawn at the MPC's screen size and
# every control cut out at every value, with a manifest for make_skin.py.
#   cmake -S mpc/skin -B build-skin -DYR_JUCE_DIR=/path/to/JUCE && cmake --build build-skin
#   build-skin/yr1998_skin_render_artefacts/Release/yr1998_skin_render mpc/build/skin-render
#   python3 mpc/skin/make_skin.py mpc/build/skin-render mpc/plugin/skins
#   ... yr1998_skin_render mpc/build/skin-preview --preview      (each page as a picture, with the function keys)
# (Only when the pages change: the result, mpc/plugin/skins/, is kept in the repository.)
cmake_minimum_required(VERSION 3.22)
project(Yr1998SkinRender VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(YR_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(YR_JUCE_DIR)
    add_subdirectory(${YR_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

set(R ${CMAKE_CURRENT_SOURCE_DIR}/../..)
juce_add_console_app(yr1998_skin_render PRODUCT_NAME "yr1998_skin_render")
file(GLOB JP_PARTS CONFIGURE_DEPENDS ${R}/res/parts/*.png)   # (tools/parts/render_parts.py)
juce_add_binary_data(YrSkinData SOURCES ${JP_PARTS}
    ${R}/fonts/Poppins-Medium.ttf
    ${R}/fonts/Poppins-Bold.ttf
    ${R}/res/swtdr34mz-tag.png)
target_sources(yr1998_skin_render PRIVATE render_skin.cpp ${R}/src/Art.cpp ${R}/src/Parts.cpp ${R}/dsp/params.c ${R}/dsp/presets.c ${R}/dsp/jp.c ${R}/dsp/fx.c)
target_include_directories(yr1998_skin_render PRIVATE ${R}/dsp ${R}/src)
target_compile_definitions(yr1998_skin_render PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0
    JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XSHM=0 JUCE_USE_XRENDER=0 JUCE_USE_XCURSOR=0 JUCE_MODAL_LOOPS_PERMITTED=0)
target_link_libraries(yr1998_skin_render PRIVATE YrSkinData juce::juce_gui_basics juce::juce_recommended_config_flags)
