# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles\\md2cards_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\md2cards_autogen.dir\\ParseCache.txt"
  "CMakeFiles\\md2cards_gui_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\md2cards_gui_autogen.dir\\ParseCache.txt"
  "CMakeFiles\\md2cards_lib_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\md2cards_lib_autogen.dir\\ParseCache.txt"
  "CMakeFiles\\tst_CardParser_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\tst_CardParser_autogen.dir\\ParseCache.txt"
  "md2cards_autogen"
  "md2cards_gui_autogen"
  "md2cards_lib_autogen"
  "tst_CardParser_autogen"
  )
endif()
