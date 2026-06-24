cmake_minimum_required(VERSION 3.10)
project(image_editor_cpp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

set(SOURCES
    src/image_processing.cpp
)

set(HEADERS
    src/image_processing.h
)

add_library(image_processing STATIC ${SOURCES} ${HEADERS})
if(EMSCRIPTEN)
    set(CMAKE_EXECUTABLE_SUFFIX ".js")
    
    add_executable(image_editor_wasm src/wasm_bindings.cpp ${SOURCES})
    
    set_target_properties(image_editor_wasm PROPERTIES
        LINK_FLAGS "-s WASM=1 -s EXPORT_NAME='ImageEditorModule' -s MODULARIZE=1 -s EXPORT_ES6=1 -s ALLOW_MEMORY_GROWTH=1 -s NO_EXIT_RUNTIME=1 -s EXPORTED_RUNTIME_METHODS=['cwrap']"
    )
endif() 