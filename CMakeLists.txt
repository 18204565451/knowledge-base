cmake_minimum_required(VERSION 3.20)
project(KnowledgeBase VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Output binary to project root for easy access
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# --- Find Qt6 ---
# Set CMAKE_PREFIX_PATH if Qt6 is not in default location
# e.g., cmake -DCMAKE_PREFIX_PATH=D:/Qt6/6.5.3/msvc2019_64 ..
find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)
if(Qt6_FOUND)
    message(STATUS "Qt6 found: ${Qt6_DIR}")
endif()

# --- SQLite3 (embedded amalgamation) ---
# We build SQLite3 from the bundled amalgamation source
set(SQLITE3_SRC ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/sqlite3/sqlite3.c)
set(SQLITE3_HDR ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/sqlite3/sqlite3.h)
if(EXISTS ${SQLITE3_SRC})
    message(STATUS "Using embedded SQLite3 amalgamation")
    add_library(sqlite3_lib STATIC ${SQLITE3_SRC})
    target_include_directories(sqlite3_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/sqlite3)
    # Enable FTS5 and other useful features
    target_compile_definitions(sqlite3_lib PRIVATE
        SQLITE_ENABLE_FTS5
        SQLITE_ENABLE_JSON1
        SQLITE_ENABLE_COLUMN_METADATA
        SQLITE_THREADSAFE=1
    )
    # Suppress warnings from SQLite3 C code
    if(MSVC)
        target_compile_options(sqlite3_lib PRIVATE /W0)
    else()
        target_compile_options(sqlite3_lib PRIVATE -w)
    endif()
    set(SQLITE3_LINK_LIBS sqlite3_lib)
else()
    # Fallback: try system SQLite3
    find_package(SQLite3 REQUIRED)
    message(STATUS "Using system SQLite3: ${SQLite3_INCLUDE_DIRS}")
    set(SQLITE3_LINK_LIBS SQLite::SQLite3)
endif()

# --- Source files ---
set(SOURCES
    src/main.cpp
    src/database.cpp
    src/document.cpp
    src/mainwindow.cpp
    src/categorypanel.cpp
    src/documentlist.cpp
    src/documenteditor.cpp
    src/importdialog.cpp
    src/searchbar.cpp
)

set(HEADERS
    src/database.h
    src/document.h
    src/mainwindow.h
    src/categorypanel.h
    src/documentlist.h
    src/documenteditor.h
    src/importdialog.h
    src/searchbar.h
)

set(RESOURCES
    resources/resources.qrc
)

# --- Build executable ---
add_executable(${PROJECT_NAME} WIN32 ${SOURCES} ${HEADERS} ${RESOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/sqlite3
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Widgets
    Qt6::Sql
    ${SQLITE3_LINK_LIBS}
)

# Windows-specific settings
if(WIN32)
    # Copy Qt DLLs next to executable
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E echo "Copying Qt6 DLLs..."
    )
endif()

# --- Install ---
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)
