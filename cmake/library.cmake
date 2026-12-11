# Builds the engine's own Nox modules (lib/*.nox) into the program:
#   cmake -DOUTPUT=library.cpp -DSOURCES="a.nox;b.nox" -P library.cmake
set(text "// Generated from lib/*.nox by cmake/library.cmake.\n#include \"script/library.hpp\"\n\nnamespace lucerna {\n\nconst LibraryModule kLibrary[] = {\n")
foreach(source ${SOURCES})
    get_filename_component(name ${source} NAME_WE)
    file(READ ${source} content)
    string(FIND "${content}" ")nox\"" found)
    if(NOT found EQUAL -1)
        message(FATAL_ERROR "${source} holds )nox\", which would end the string")
    endif()
    string(APPEND text "    {\"${name}\", R\"nox(${content})nox\"},\n")
endforeach()
string(APPEND text "    {nullptr, nullptr},\n};\n\n}  // namespace lucerna\n")
file(WRITE ${OUTPUT} "${text}")
