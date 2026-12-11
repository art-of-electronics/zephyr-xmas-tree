cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(ctree)

target_include_directories(app PRIVATE include)
target_sources(app PRIVATE
    src/main.c
    src/button.c
    src/led_engine.c
    src/adc_entropy.c
    src/patterns.c
    src/ws2812.c
    src/ws2812_tx.S
)
