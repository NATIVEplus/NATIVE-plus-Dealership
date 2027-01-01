cmake_minimum_required(VERSION 3.21)
project(Dealership CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "ViceHook plugins are x64 only")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")  # no VC++ redist needed

# The SDK folder shared by every mod: ModDev/sdk, two folders up.
get_filename_component(MODDEV "${CMAKE_SOURCE_DIR}" DIRECTORY)
get_filename_component(MODDEV "${MODDEV}" DIRECTORY)
set(VICEHOOK_SDK "${MODDEV}/sdk/vicehook-0.27.0" CACHE PATH "ViceHook SDK folder (inc/ and lib/)")

# DealershipSelfTest is the same code with a made-up game around it: only for the simulator, never installed.
foreach(NAME Dealership DealershipSelfTest)
  add_library(${NAME} SHARED src/plugin.cpp)
  set_target_properties(${NAME} PROPERTIES SUFFIX ".asi")
  target_include_directories(${NAME} PRIVATE "${VICEHOOK_SDK}/inc")
  target_link_libraries(${NAME} PRIVATE "${VICEHOOK_SDK}/lib/ViceHook.lib")
  target_compile_definitions(${NAME} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
  target_compile_options(${NAME} PRIVATE /W4 /WX /utf-8 /EHsc)
endforeach()
target_compile_definitions(DealershipSelfTest PRIVATE DEALER_SELFTEST)

# The parts with no game in them.
foreach(NAME shop_test map_test orbit_test card_test disguise_test game_blur_test papers_test podium_test story_test words_test greet_test)
  add_executable(${NAME} test/${NAME}.cpp)
  target_include_directories(${NAME} PRIVATE src)
  target_compile_options(${NAME} PRIVATE /W4 /WX /utf-8 /EHsc)
  target_compile_definitions(${NAME} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endforeach()

# vhsim, the plugin simulator, in build/vhsim: tests the plugin without opening the game.
option(VICEHOOK_SIM "Build vhsim, the plugin simulator" ON)
if(VICEHOOK_SIM AND EXISTS "${VICEHOOK_SDK}/sim/CMakeLists.txt")
  add_subdirectory("${VICEHOOK_SDK}/sim" vhsim-build)
endif()
