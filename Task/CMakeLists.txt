add_library(Task STATIC

)

target_sources(Task PRIVATE
        Src/LED_Task.c
)

target_include_directories(Task PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/Inc
        ${CMAKE_SOURCE_DIR}/core/Inc
        ${CMAKE_SOURCE_DIR}/App/Inc
)

target_link_libraries(Task PUBLIC stm32cubemx App)
