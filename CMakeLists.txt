cmake_minimum_required(VERSION 3.20)

# =========================================================
# vcpkg configuration (must be before project())
# =========================================================
if(WIN32)
    set(VCPKG_ROOT "$ENV{VCPKG_ROOT}" CACHE PATH "Path to vcpkg")

    if(NOT DEFINED CMAKE_TOOLCHAIN_FILE
       AND EXISTS "${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")
        set(
            CMAKE_TOOLCHAIN_FILE
            "${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
            CACHE FILEPATH "vcpkg toolchain file"
        )
    endif()

    if(NOT DEFINED VCPKG_TARGET_TRIPLET)
        set(VCPKG_TARGET_TRIPLET "x64-windows" CACHE STRING "vcpkg triplet")
    endif()
endif()

project(TODESIGNER LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(libigl CONFIG REQUIRED)
find_package(OpenMesh CONFIG REQUIRED)
find_package(OpenMP REQUIRED)

function(select_existing_target OUTPUT_VARIABLE)
    foreach(CANDIDATE IN LISTS ARGN)
        if(TARGET "${CANDIDATE}")
            set("${OUTPUT_VARIABLE}" "${CANDIDATE}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
    set("${OUTPUT_VARIABLE}" "" PARENT_SCOPE)
endfunction()

select_existing_target(IGL_CORE_TARGET igl::core igl::igl_core igl_core)
select_existing_target(
    IGL_GLFW_TARGET
    igl::glfw igl::opengl_glfw igl::igl_glfw igl::igl_opengl_glfw
)
select_existing_target(
    IGL_IMGUI_TARGET
    igl::imgui igl::opengl_glfw_imgui igl::igl_imgui
    igl::igl_opengl_glfw_imgui
)
select_existing_target(OPENMESH_CORE_TARGET OpenMeshCore OpenMesh::Core)
select_existing_target(OPENMESH_TOOLS_TARGET OpenMeshTools OpenMesh::Tools)

foreach(REQUIRED_TARGET IN ITEMS
        IGL_CORE_TARGET IGL_GLFW_TARGET IGL_IMGUI_TARGET
        OPENMESH_CORE_TARGET OPENMESH_TOOLS_TARGET)
    if(NOT DEFINED ${REQUIRED_TARGET} OR "${${REQUIRED_TARGET}}" STREQUAL "")
        message(FATAL_ERROR "Required CMake target was not found: ${REQUIRED_TARGET}")
    endif()
endforeach()

# Each feature module is a normal .cpp under src/. CONFIGURE_DEPENDS makes
# adding a new team-owned module automatically trigger CMake regeneration.
file(
    GLOB_RECURSE PROJECT_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_executable(todesigner ${PROJECT_SOURCES})
target_include_directories(todesigner PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_link_libraries(
    todesigner
    PRIVATE
        ${IGL_CORE_TARGET}
        ${IGL_GLFW_TARGET}
        ${IGL_IMGUI_TARGET}
        ${OPENMESH_CORE_TARGET}
        ${OPENMESH_TOOLS_TARGET}
        OpenMP::OpenMP_CXX
)

if(MSVC)
    # Eigen 和 libigl 包含大量模板。
    # 同时编译过多源文件可能导致 MSVC C1060：编译器堆空间不足。
    #
    # 默认使用 /MP1，即同一时间只编译一个源文件。
    # 内存充足的机器可以在配置时改成 2：
    #
    # cmake -S . -B build -DTOPOPT_MSVC_COMPILE_PROCESSES=2

    set(
        TOPOPT_MSVC_COMPILE_PROCESSES
        "1"
        CACHE STRING
        "Maximum MSVC compiler processes used by /MP"
    )

    if(
        NOT TOPOPT_MSVC_COMPILE_PROCESSES
        MATCHES "^[1-9][0-9]*$"
    )
        message(
            FATAL_ERROR
            "TOPOPT_MSVC_COMPILE_PROCESSES must be a positive integer."
        )
    endif()

    target_compile_options(
        todesigner
        PRIVATE
            /W4
            /EHsc
            /permissive-
            /utf-8
            "/MP${TOPOPT_MSVC_COMPILE_PROCESSES}"
    )

    target_compile_definitions(
        todesigner
        PRIVATE
            _USE_MATH_DEFINES
            NOMINMAX
            WIN32_LEAN_AND_MEAN
            _CRT_SECURE_NO_WARNINGS
    )
else()
    target_compile_options(todesigner PRIVATE -Wall -Wextra)
endif()

set(IMGUIZMO_LIBRARY "${CMAKE_CURRENT_SOURCE_DIR}/topopt/libimguizmo.lib")
if(EXISTS "${IMGUIZMO_LIBRARY}")
    add_library(imguizmo UNKNOWN IMPORTED)
    set_target_properties(
        imguizmo PROPERTIES IMPORTED_LOCATION "${IMGUIZMO_LIBRARY}"
    )
    # target_link_libraries(todesigner PRIVATE imguizmo)
endif()

# Copy every DLL under topopt/ to the executable directory.
if(WIN32)
    file(
        GLOB_RECURSE TOPOPT_RUNTIME_DLLS
        CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/topopt/*.dll"
    )

    foreach(DLL_PATH IN LISTS TOPOPT_RUNTIME_DLLS)
        get_filename_component(DLL_NAME "${DLL_PATH}" NAME)
        add_custom_command(
            TARGET todesigner
            POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "${DLL_PATH}"
                    "$<TARGET_FILE_DIR:todesigner>"
            COMMENT "Copying topopt DLL: ${DLL_NAME}"
            VERBATIM
        )
    endforeach()
endif()
