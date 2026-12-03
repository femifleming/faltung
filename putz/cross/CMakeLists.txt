# putz for Windows and Linux: the same idea as the Mac putz (putz/Sources, Swift, macOS only, built by putz/build.sh),
# made with JUCE like the rest of faltung, sharing its look (Source/Ui.*, the fonts in FaltungData). Each system gets
# its own rules (Source/Core.cpp): what is worth cleaning differs per system. It also builds on macOS, for working on
# the shared engine; there the Mac putz is the one that ships.
#   cmake --build build --target putz_cross        then  putz --selftest / putz --scan / putz
set(PUTZ_VERSION 1.0.0)
juce_add_gui_app(putz_cross
    PRODUCT_NAME "putz"
    VERSION ${PUTZ_VERSION}
    COMPANY_NAME "faltung"
    BUNDLE_ID com.faltung.putz.cross
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/../Resources/icon.png")
target_sources(putz_cross PRIVATE Source/Main.cpp Source/Core.cpp ${CMAKE_SOURCE_DIR}/Source/Ui.cpp)
target_include_directories(putz_cross PRIVATE Source ${CMAKE_SOURCE_DIR}/Source)
target_compile_definitions(putz_cross PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_APPLICATION_NAME_STRING="putz" JUCE_APPLICATION_VERSION_STRING="${PUTZ_VERSION}" PUTZ_VERSION="${PUTZ_VERSION}")
if(MSVC)
    target_compile_options(putz_cross PRIVATE /utf-8)
endif()
target_link_libraries(putz_cross PRIVATE FaltungData juce::juce_gui_extra juce::juce_audio_processors
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
if(WIN32)
    target_link_libraries(putz_cross PRIVATE shell32 advapi32)
endif()
