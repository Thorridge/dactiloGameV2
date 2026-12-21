cmake_minimum_required(VERSION 3.20)
project(ProjetE LANGUAGES CXX)

set(SFML_ROOT "C:/Program Files/CodeBlocks/SFML-2.5.1" CACHE PATH "Dossier de SFML pour MinGW")

if(NOT EXISTS "${SFML_ROOT}/include/SFML/Graphics.hpp")
    message(FATAL_ERROR "SFML introuvable. Verifie SFML_ROOT dans le profil CMake de CLion.")
endif()

add_executable(ProjetE
    main.cpp
    src/Game.cpp
    src/IntroVideo.cpp
    src/ParametresScreen.cpp
    include/Game.h
    include/GameConfig.h
    include/IntroVideo.h
    include/ParametresScreen.h
    include/pl_mpeg.h
)

set_target_properties(ProjetE PROPERTIES
    CXX_STANDARD 14
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)

target_compile_options(ProjetE PRIVATE -Wall)

# Decoder la video sans optimisation prend ~21 ms par image (il en faut 30 par
# seconde) : on optimise ce fichier meme en Debug pour descendre a ~8 ms.
set_source_files_properties(src/IntroVideo.cpp PROPERTIES COMPILE_OPTIONS "-O2")
target_include_directories(ProjetE PRIVATE include "${SFML_ROOT}/include")

# La version Debug de SFML porte le suffixe -d.
# L'ordre compte pour l'editeur de liens : audio et graphics dependent de system.
foreach(module IN ITEMS audio graphics window system)
    set(nom "sfml-${module}$<$<CONFIG:Debug>:-d>")
    target_link_libraries(ProjetE PRIVATE "${SFML_ROOT}/lib/lib${nom}.a")
    add_custom_command(TARGET ProjetE POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${SFML_ROOT}/bin/${nom}-2.dll"
            "$<TARGET_FILE_DIR:ProjetE>"
        VERBATIM
    )
endforeach()

# sfml-audio a besoin d'OpenAL, fourni par SFML sous un autre nom.
add_custom_command(TARGET ProjetE POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${SFML_ROOT}/bin/openal32.dll"
        "$<TARGET_FILE_DIR:ProjetE>"
    VERBATIM
)

# Actualiser les images et les polices meme si aucun fichier C++ ne change.
add_custom_target(ressources_jeu
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/ressources"
        "$<TARGET_FILE_DIR:ProjetE>/ressources"
    VERBATIM
)
add_dependencies(ProjetE ressources_jeu)
