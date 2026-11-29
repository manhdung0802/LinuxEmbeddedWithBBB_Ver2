project(display)

add_library(${PROJECT_NAME} src/display.cpp)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK3 REQUIRED gtk+-3.0)

target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include PRIVATE ${GTK3_INCLUDE_DIRS})

target_link_libraries(${PROJECT_NAME} PRIVATE ${GTK3_LIBRARIES})
