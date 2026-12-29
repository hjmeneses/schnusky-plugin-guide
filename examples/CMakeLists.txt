# Builds every example against the OBS installed on this Linux machine.
# On Windows and macOS, put an example into the plugin template instead (docs/02-setup.md).
cmake_minimum_required(VERSION 3.28)
project(plugin-guide-examples VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 17)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(libobs REQUIRED)

option(BUILD_DOCK "Build scene-timer-dock (needs Qt 6)" ON)
option(BUILD_TESTING "Build the smoke test" ON)

# add_example(<name> <source>): build out/<name>/<name>.so next to out/<name>/data, the folder
# layout OBS 33 expects, so OBS_PLUGINS_PATH can point at out/
function(add_example name source)
  set(dir "${CMAKE_BINARY_DIR}/out/${name}")
  add_library(${name} MODULE "${name}/src/${source}")
  target_link_libraries(${name} PRIVATE OBS::libobs)
  target_compile_options(${name} PRIVATE -Wall -Wextra)
  set_target_properties(${name} PROPERTIES PREFIX "" LIBRARY_OUTPUT_DIRECTORY "${dir}")
  add_custom_target(
    ${name}-data
    ALL
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/${name}/data" "${dir}/data"
    VERBATIM
  )
endfunction()

add_example(gradient-source gradient-source.c)
add_example(vignette-filter vignette-filter.c)
add_example(smooth-gain-filter smooth-gain-filter.cpp)

if(BUILD_DOCK)
  find_package(obs-frontend-api REQUIRED)
  find_package(Qt6 REQUIRED COMPONENTS Widgets)
  add_example(scene-timer-dock scene-timer-dock.cpp)
  target_link_libraries(scene-timer-dock PRIVATE OBS::obs-frontend-api Qt6::Widgets)
endif()

if(BUILD_TESTING)
  enable_testing()
  find_package(X11 REQUIRED)
  add_executable(smoke "${CMAKE_CURRENT_SOURCE_DIR}/../tests/smoke.c")
  target_link_libraries(smoke PRIVATE OBS::libobs X11::X11 m)
  add_test(NAME smoke COMMAND smoke "${CMAKE_BINARY_DIR}/out")
endif()
