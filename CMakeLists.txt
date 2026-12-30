cmake_minimum_required(VERSION 3.40 FATAL_ERROR)


set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


project(tui
    VERSION 0.1.0
    DESCRIPTION "Standalone C++ Console Text Ui and support Framework."
    LANGUAGES CXX
)

set(FRAMEWORK "sl")
set(SRC_PREFIX "${FRAMEWORK}/${PROJECT_NAME}")

set(HEADERS
    ${SRC_PREFIX}/exports.h
    ${SRC_PREFIX}/point.h
    ${SRC_PREFIX}/rect.h
    ${SRC_PREFIX}/event.h
    ${SRC_PREFIX}/event_loop.h
    ${SRC_PREFIX}/event_queue.h
    ${SRC_PREFIX}/input_thread.h
    ${SRC_PREFIX}/thread_pool.h
    ${SRC_PREFIX}/renderer.h
    ${SRC_PREFIX}/command.h
    ${SRC_PREFIX}/colors_db.h
    ${SRC_PREFIX}/elements/bitflags.h
    ${SRC_PREFIX}/elements/widget.h
    ${SRC_PREFIX}/elements/window.h
    ${SRC_PREFIX}/elements/desktop.h
    ${SRC_PREFIX}/tcio/canvas.h
    ${SRC_PREFIX}/tcio/console.h
    ${SRC_PREFIX}/tcio/keymap.h
    ${SRC_PREFIX}/tcio/mouse.h
    ${SRC_PREFIX}/tcio/tcell.h
    ${SRC_PREFIX}/application.h
)

set(SOURCES
    ${SRC_PREFIX}/point.cxx
    ${SRC_PREFIX}/rect.cxx
    ${SRC_PREFIX}/event.cxx
    ${SRC_PREFIX}/event_loop.cxx
    ${SRC_PREFIX}/event_queue.cxx
    ${SRC_PREFIX}/input_thread.cxx
    ${SRC_PREFIX}/thread_pool.cxx
    ${SRC_PREFIX}/renderer.cxx
    ${SRC_PREFIX}/command.cxx
    ${SRC_PREFIX}/colors_db.cxx
    ${SRC_PREFIX}/elements/bitflags.cxx
    ${SRC_PREFIX}/elements/widget.cxx
    ${SRC_PREFIX}/elements/window.cxx
    ${SRC_PREFIX}/elements/desktop.cxx
    ${SRC_PREFIX}/tcio/canvas.cxx
    ${SRC_PREFIX}/tcio/canvas.painter.cxx
    ${SRC_PREFIX}/tcio/console.cxx
    ${SRC_PREFIX}/tcio/console.cin.cxx
    ${SRC_PREFIX}/tcio/keymap.cxx
    ${SRC_PREFIX}/tcio/mouse.cxx
    ${SRC_PREFIX}/tcio/tcell.cxx
    ${SRC_PREFIX}/application.cxx

)

add_subdirectory(modules/libsl)

find_package(Threads REQUIRED)

add_library(${PROJECT_NAME}
    SHARED
    ${SOURCES}
    ${HEADERS}
)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

target_include_directories(${PROJECT_NAME} PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include/${SRC_PREFIX}>
)

get_target_property(MY_INCLUDES ${PROJECT_NAME} INCLUDE_DIRECTORIES)
message(STATUS "Include directories for ${PROJECT_NAME}: ${MY_INCLUDES}")
message(STATUS "source dir: ${CMAKE_CURRENT_SOURCE_DIR}")

set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME ${PROJECT_NAME}
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
)

target_compile_definitions(${PROJECT_NAME}
    PUBLIC "${PROJECT_NAME}_DEBUG=$<CONFIG:Debug>"
    PRIVATE TUI_EXPORT
)

include(GenerateExportHeader)
generate_export_header(${PROJECT_NAME} EXPORT_FILE_NAME "${PROJECT_NAME}_export.h")

IF (EXISTS "${CMAKE_CURRENT_BINARY_DIR}/compile_commands.json")
    EXECUTE_PROCESS(COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_BINARY_DIR}/compile_commands.json
    )
ENDIF ()


target_link_libraries(${PROJECT_NAME} PUBLIC sl Threads::Threads ${CMAKE_DL_LIBS})

option(LIBTUI_BUILD_DEMO "Build the libtui interactive demo" ON)
option(LIBTUI_BUILD_PLAYGROUND "Build the libtui playground tests" ON)

if(LIBTUI_BUILD_DEMO)
    add_executable(libtui_demo examples/demo.cxx)
    set_target_properties(libtui_demo PROPERTIES OUTPUT_NAME libtui-demo)
    target_link_libraries(libtui_demo PRIVATE ${PROJECT_NAME})
endif()

if(LIBTUI_BUILD_PLAYGROUND)
    add_subdirectory (playground)
endif()


install(TARGETS ${PROJECT_NAME}
    EXPORT ${PROJECT_NAME}
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)

install(DIRECTORY ${SRC_PREFIX}/
    DESTINATION include/${FRAMEWORK}
    FILES_MATCHING PATTERN "*.h"
)

add_custom_target("uninstall_${PROJECT_NAME}" COMMENT "Uninstall installed files")
add_custom_command(
    TARGET "uninstall_${PROJECT_NAME}"
    POST_BUILD
    COMMENT "Uninstall ${PROJECT_NAME} files under include and lib"
    COMMAND rm -vrf ${CMAKE_INSTALL_PREFIX}/include/${FRAMEWORK}/${PROJECT_NAME} ${CMAKE_INSTALL_PREFIX}/lib/lib${PROJECT_NAME}* || echo "Nothing in install_manifest.txt to be uninstalled!"
)
