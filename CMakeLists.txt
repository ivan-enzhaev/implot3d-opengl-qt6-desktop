cmake_minimum_required(VERSION 3.21)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug") # "Debug" or "Release"
endif()

project(implot3d-opengl-qt6-desktop LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# =============================================================================
# Paths (All library versions visible in one place)
# =============================================================================
if(WIN32)
    set(LIBS_ROOT "C:/libs")
    set(QT_PATH   "C:/Qt/6.12.0_static_mingw162")
else()
    set(LIBS_ROOT "$ENV{HOME}/libs")
    set(QT_PATH   "${LIBS_ROOT}/qt-6.12.0-static-gcc")
endif()

set(IMGUI_PATH    "${LIBS_ROOT}/imgui-1.93.0")
set(IMPLOT3D_PATH "${LIBS_ROOT}/implot3d-0.5")
set(GLAD_PATH     "${LIBS_ROOT}/glad-0.1.36/opengl-3.3")

list(APPEND CMAKE_PREFIX_PATH "${QT_PATH}")

# =============================================================================
# Packages
# =============================================================================
find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGLWidgets)
if(UNIX AND NOT APPLE)
    find_package(Qt6 QUIET COMPONENTS WaylandClient)
endif()

# =============================================================================
# Target
# =============================================================================
set(APP_TARGET app)

set(PROJECT_SOURCES
    src/main.cpp
    src/mainwindow.h
    src/mainwindow.cpp
)

qt_add_executable(${APP_TARGET} ${PROJECT_SOURCES})

set_target_properties(${APP_TARGET} PROPERTIES
    AUTOMOC ON
)

target_include_directories(${APP_TARGET} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# =============================================================================
# Libraries
# =============================================================================

# --- GLAD (OpenGL 3.3 Core loader) -------------------------------------------
add_library(glad STATIC
    "${GLAD_PATH}/src/glad.c"
)
target_include_directories(glad PUBLIC
    "${GLAD_PATH}/include"
)

# --- Dear ImGui (OpenGL 3.3 backend) -----------------------------------------
add_library(imgui STATIC
    "${IMGUI_PATH}/imgui.cpp"
    "${IMGUI_PATH}/imgui_demo.cpp"
    "${IMGUI_PATH}/imgui_draw.cpp"
    "${IMGUI_PATH}/imgui_tables.cpp"
    "${IMGUI_PATH}/imgui_widgets.cpp"
    "${IMGUI_PATH}/backends/imgui_impl_opengl3.cpp"
)
target_include_directories(imgui PUBLIC
    "${IMGUI_PATH}"
    "${IMGUI_PATH}/backends"
)
target_compile_definitions(imgui PUBLIC
    IMGUI_IMPL_OPENGL_LOADER_GLAD
)
target_link_libraries(imgui PUBLIC
    glad
)

# --- ImPlot3D ----------------------------------------------------------------
add_library(implot3d STATIC
    "${IMPLOT3D_PATH}/implot3d.cpp"
    "${IMPLOT3D_PATH}/implot3d_demo.cpp"
    "${IMPLOT3D_PATH}/implot3d_items.cpp"
    "${IMPLOT3D_PATH}/implot3d_meshes.cpp"
)
target_include_directories(implot3d PUBLIC
    "${IMPLOT3D_PATH}"
)
target_link_libraries(implot3d PUBLIC
    imgui
)

# =============================================================================
# Link Libraries, Flags & Stripping
# =============================================================================
target_link_libraries(${APP_TARGET} PRIVATE
    implot3d
    imgui
    glad
    Qt6::Widgets
    Qt6::OpenGLWidgets
)

if(UNIX AND NOT APPLE)
    if(TARGET Qt6::WaylandClient)
        target_link_libraries(${APP_TARGET} PRIVATE Qt6::WaylandClient)
    endif()
    if(TARGET Qt6::QWaylandIntegrationPlugin)
        qt_import_plugins(${APP_TARGET} INCLUDE Qt6::QWaylandIntegrationPlugin)
    endif()
endif()

target_link_options(${APP_TARGET} PRIVATE -static-libgcc -static-libstdc++)

if(WIN32)
    target_link_libraries(${APP_TARGET} PRIVATE opengl32)
    target_link_options(${APP_TARGET} PRIVATE -static)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        target_link_options(${APP_TARGET} PRIVATE -mconsole)
    else()
        target_link_options(${APP_TARGET} PRIVATE -mwindows)
    endif()
endif()

if(NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(${APP_TARGET} PRIVATE -Os)
    target_link_options(${APP_TARGET} PRIVATE -s)
endif()
