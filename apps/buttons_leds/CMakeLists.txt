cmake_minimum_required(VERSION 4.2.3)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(buttons_leds)

target_sources(app PRIVATE src/main.c)
