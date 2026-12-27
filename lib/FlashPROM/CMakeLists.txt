add_library(FlashPROM
src/FlashPROM.cpp
)
target_include_directories(FlashPROM PUBLIC
src
${PROJECT_SOURCE_DIR}/headers
)
target_link_libraries(FlashPROM
pico_stdlib
pico_multicore
hardware_flash
)
