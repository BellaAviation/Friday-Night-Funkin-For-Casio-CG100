cmake_minimum_required(VERSION 3.15)
project(FNF VERSION 1.0 LANGUAGES C ASM)
include(${CMAKE_CURRENT_SOURCE_DIR}/../lib/cg100.cmake)

cg100_addin(TARGET fnf FILE "FNF.g3a" NAME "FNF"
  ICON_UNS assets/icon-uns.png ICON_SEL assets/icon-sel.png
  SOURCES src/main.c src/tutorial.c
  ASSETS assets/paper.png assets/title.png assets/words.png
         assets/free.png assets/load.png assets/results.png assets/stage.png assets/feedback.png)

# Check the entire installed package, including the icons and G3A header.
add_custom_target(fnf_size ALL
  COMMAND "${CMAKE_COMMAND}" "-DPACKAGE=${CMAKE_CURRENT_SOURCE_DIR}/FNF.g3a"
          -P "${CMAKE_CURRENT_SOURCE_DIR}/size.cmake"
  DEPENDS fnf
  VERBATIM)
