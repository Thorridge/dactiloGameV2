cmake_minimum_required(VERSION 3.20)
project(dactiloGame LANGUAGES CXX)

# SFML (MinGW build). By default we use the copy that lives in the project
# (SFML-2.5.1/ next to this file), so nothing has to be installed.
# If it is missing, we fall back to the Code::Blocks installation.
# In CLion you can also set SFML_ROOT in the CMake profile.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/SFML-2.5.1/include/SFML/Graphics.hpp")
    set(SFML_DEFAULT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/SFML-2.5.1")
else()
    set(SFML_DEFAULT_ROOT "C:/Program Files/CodeBlocks/SFML-2.5.1")
endif()
set(SFML_ROOT "${SFML_DEFAULT_ROOT}" CACHE PATH "SFML folder (MinGW build)")

if(NOT EXISTS "${SFML_ROOT}/include/SFML/Graphics.hpp")
    message(FATAL_ERROR "SFML not found. Check SFML_ROOT in the CLion CMake profile.")
endif()

add_executable(dactiloGame
    src/main.cpp
    src/BossScreen.cpp
    src/Game.cpp
    src/SettingsScreen.cpp
    src/IntroVideo.cpp
    src/LevelScreen.cpp
    src/PopupManager.cpp
    src/ResourceFactory.cpp
    src/TypingTest.cpp
    src/TextLoader.cpp
    include/BossScreen.h
    include/Game.h
    include/GameConfig.h
    include/ScreenUtils.h
    include/SettingsScreen.h
    include/IntroVideo.h
    include/pl_mpeg.h
    include/LevelScreen.h
    include/Level1Screen.h
    include/Level2Screen.h
    include/Level3Screen.h
    include/Level4Screen.h
    include/Level5Screen.h
    include/PopupManager.h
    include/ResourceFactory.h
    include/TypingTest.h
    include/TextLoader.h
)

set_target_properties(dactiloGame PROPERTIES
    CXX_STANDARD 14
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)

target_compile_options(dactiloGame PRIVATE -Wall)
# include/ holds our headers and nlohmann/json.hpp
target_include_directories(dactiloGame PRIVATE include "${SFML_ROOT}/include")

# The Debug version of SFML has the "-d" suffix.
# For each module: link the library and copy its DLL next to the executable.
# The order matters for the linker: audio and graphics depend on system.
foreach(module IN ITEMS audio graphics window system)
    set(libraryName "sfml-${module}$<$<CONFIG:Debug>:-d>")
    target_link_libraries(dactiloGame PRIVATE "${SFML_ROOT}/lib/lib${libraryName}.a")
    add_custom_command(TARGET dactiloGame POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${SFML_ROOT}/bin/${libraryName}-2.dll"
            "$<TARGET_FILE_DIR:dactiloGame>"
        VERBATIM
    )
endforeach()

# sfml-audio needs OpenAL, shipped with SFML under another name.
add_custom_command(TARGET dactiloGame POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${SFML_ROOT}/bin/openal32.dll"
        "$<TARGET_FILE_DIR:dactiloGame>"
    VERBATIM
)

# Copy assets/ (images, fonts, textes.json) next to the executable at every build,
# even when no C++ file changed, so a new image or text is picked up.
add_custom_target(copier_assets
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:dactiloGame>/assets"
    VERBATIM
)
add_dependencies(dactiloGame copier_assets)
