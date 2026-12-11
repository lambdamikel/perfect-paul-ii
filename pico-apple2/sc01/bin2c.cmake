# cmake -DIN=file.bin -DOUT=file.c -P bin2c.cmake  ->  const uint8_t sc01_rom[512]
file(READ ${IN} HEX HEX)
string(LENGTH "${HEX}" LEN)
if(NOT LEN EQUAL 1024)
  message(FATAL_ERROR "${IN}: expected 512 bytes")
endif()
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," BYTES "${HEX}")
file(WRITE ${OUT} "#include <stdint.h>\nconst uint8_t sc01_rom[512] = {${BYTES}};\n")
