# Writes [OUTPUT], a C++ file that holds the bytes of [INPUT] as the array
# [NAME] and its size as [NAME]Size, in the namespace lucerna:
#
#   cmake -DINPUT=font.ttf -DOUTPUT=font.cpp -DNAME=kFont -P embed.cmake
file(READ ${INPUT} hex HEX)
string(LENGTH "${hex}" length)
math(EXPR size "${length} / 2")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${hex}")
# A line break every 32 bytes keeps the file readable for compilers.
string(REGEX REPLACE "((0x..,){32})" "\\1\n" bytes "${bytes}")
file(WRITE ${OUTPUT}
    "// Generated from ${INPUT} by cmake/embed.cmake.\n"
    "#include <cstddef>\n"
    "namespace lucerna {\n"
    "extern const unsigned char ${NAME}[] = {\n${bytes}\n};\n"
    "extern const std::size_t ${NAME}Size = ${size};\n"
    "}\n")
