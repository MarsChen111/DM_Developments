add_library(App STATIC)

target_sources(App PRIVATE
    Inc/notes.h
    Inc/spi_led.h
    Src/notes.c
    Src/spi_led.c

)

target_include_directories(App PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Inc
    ${CMAKE_SOURCE_DIR}/core/Inc
)

target_link_libraries(App PUBLIC stm32cubemx)
