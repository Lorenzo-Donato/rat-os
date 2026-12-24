# ratos_embed(OUT FILES...): writes a C file with the bytes of each file, as
# kernel_embedded[] of kernel/files.h. The game carries them inside itself,
# and the files stay ordinary sources that an editor and a compiler can read.
function(ratos_embed out)
  set(code "/* Written by cmake/embed.cmake. */\n#include \"kernel/files.h\"\n\n")
  set(table "")
  set(index 0)
  foreach(path IN LISTS ARGN)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
    get_filename_component(name "${path}" NAME)
    file(READ "${path}" hex HEX)
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${hex}")
    string(REPLACE "0x0d,0x0a," "0x0a," bytes "${bytes}") # a checkout with Windows line ends
    string(REGEX REPLACE "(................................................................................)" "\\1\n" bytes "${bytes}")
    string(APPEND code "static const unsigned char file_${index}[] = {\n${bytes}0};\n")
    string(APPEND table "    {\"${name}\", (const char *)file_${index}},\n")
    math(EXPR index "${index} + 1")
  endforeach()
  string(APPEND code "\nconst KernelFile kernel_embedded[] = {\n${table}};\nconst int kernel_embedded_count = ${index};\n")
  file(CONFIGURE OUTPUT "${out}" CONTENT "${code}" @ONLY)
endfunction()
