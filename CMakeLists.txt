cmake_minimum_required(VERSION 3.28)

project(uin_emplois LANGUAGES CXX)

# Le projet utilise des en-têtes classiques, sans modules C++.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

enable_testing()

add_library(uincampus_edt
    src/salle.cpp
    src/planning.cpp
    src/persistance.cpp
)

target_include_directories(uincampus_edt PUBLIC include)
target_compile_features(uincampus_edt PUBLIC cxx_std_20)

option(UIN_COUVERTURE "Instrumenter le code pour gcov (GCC)" OFF)
if(UIN_COUVERTURE)
    if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        message(FATAL_ERROR "La couverture gcov demande GCC.")
    endif()
    target_compile_options(uincampus_edt PUBLIC --coverage -O0 -g)
    target_link_options(uincampus_edt PUBLIC --coverage)
endif()

if(MSVC)
    target_compile_options(uincampus_edt PUBLIC /W4)
else()
    target_compile_options(uincampus_edt PUBLIC -Wall -Wextra -Wpedantic)
endif()

add_executable(uin-emplois app/main.cpp)
target_link_libraries(uin-emplois PRIVATE uincampus_edt)

add_executable(verifier_salle tests/test_salle.cpp)
target_link_libraries(verifier_salle PRIVATE uincampus_edt)
add_test(NAME verification_salle COMMAND verifier_salle)

add_executable(verifier_planning tests/test_planning.cpp)
target_link_libraries(verifier_planning PRIVATE uincampus_edt)
add_test(NAME verification_planning COMMAND verifier_planning "${CMAKE_CURRENT_BINARY_DIR}/planning_test.csv")
add_test(NAME aide COMMAND uin-emplois --aide)
add_test(NAME version COMMAND uin-emplois --version)
add_test(NAME fichier_absent COMMAND uin-emplois --donnees "${CMAKE_CURRENT_BINARY_DIR}/fichier_absent_inexistant.csv")
set_tests_properties(fichier_absent PROPERTIES WILL_FAIL TRUE)
add_test(NAME validation_saisies
    COMMAND "${CMAKE_COMMAND}" "-DPROGRAMME=$<TARGET_FILE:uin-emplois>"
    "-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/validation_saisies.cmake")
add_test(NAME parcours_menu
    COMMAND "${CMAKE_COMMAND}" "-DPROGRAMME=$<TARGET_FILE:uin-emplois>"
    "-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}" "-DDOSSIER=${CMAKE_CURRENT_BINARY_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/parcours_menu.cmake")
add_test(NAME erreurs_menu
    COMMAND "${CMAKE_COMMAND}" "-DPROGRAMME=$<TARGET_FILE:uin-emplois>"
    "-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/erreurs_menu.cmake")

# La mise en forme reste une action explicite et ne modifie pas la compilation.
find_program(CLANG_FORMAT_EXECUTABLE NAMES clang-format)
if(CLANG_FORMAT_EXECUTABLE)
    file(GLOB_RECURSE SOURCES_A_FORMATER CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/app/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")
    add_custom_target(format
        COMMAND "${CLANG_FORMAT_EXECUTABLE}" -i ${SOURCES_A_FORMATER}
        VERBATIM)
    add_custom_target(format-check
        COMMAND "${CLANG_FORMAT_EXECUTABLE}" --dry-run --Werror ${SOURCES_A_FORMATER}
        VERBATIM)
endif()
