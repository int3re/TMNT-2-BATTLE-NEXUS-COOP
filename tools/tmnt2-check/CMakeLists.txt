cmake_minimum_required(VERSION 3.20)
project(TMNT2-Check VERSION 1.1.0 LANGUAGES CXX RC)

# Standalone diagnostic. Configuring it must not require the game, SDL or Steam.
configure_file(version.rc.in version.rc @ONLY)
add_executable(TMNT2-Check WIN32 main.cpp exe.cpp resources.cpp ../../src/common/sha256.cpp
  "${CMAKE_CURRENT_BINARY_DIR}/version.rc")
target_include_directories(TMNT2-Check PRIVATE ../../src)
target_compile_features(TMNT2-Check PRIVATE cxx_std_17)
target_compile_definitions(TMNT2-Check PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN
  NOMINMAX CHECK_VERSION="${PROJECT_VERSION}")
target_compile_options(TMNT2-Check PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4;/utf-8;/permissive->)
target_link_libraries(TMNT2-Check PRIVATE bcrypt comdlg32)
set_target_properties(TMNT2-Check PROPERTIES MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
