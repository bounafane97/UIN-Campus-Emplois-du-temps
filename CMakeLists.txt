cmake_minimum_required(VERSION 3.28)

project(sujet2_membre_a LANGUAGES CXX)

# Le projet utilise des en-têtes classiques, sans modules C++.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

enable_testing()

add_executable(verifier_salle
    src/salle.cpp
    tests/test_salle.cpp
)

target_include_directories(verifier_salle PRIVATE include)
target_compile_features(verifier_salle PRIVATE cxx_std_20)

if(MSVC)
    target_compile_options(verifier_salle PRIVATE /W4)
else()
    target_compile_options(verifier_salle PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME verification_salle COMMAND verifier_salle)
