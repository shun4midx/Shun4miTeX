cmake_minimum_required(VERSION 3.22)
project(shun4mitex VERSION 1.0 DESCRIPTION "A Discord bot Shun4miTeX")

add_subdirectory(DPP)

add_executable(${PROJECT_NAME}
    bot/bot.cpp
    bot/env_parser/env_parser.cpp
    src/latex_render/latex_render.cpp
    src/natural_math/natural_math.cpp
    src/calculator/calculator.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE dpp)

set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
)
