# Profile only the host renderer. Generated PPC and dependencies use their normal flags.
set(LO_RENDERER_PGO_MODE "off" CACHE STRING "Renderer-only PGO: off, generate, use")
set_property(CACHE LO_RENDERER_PGO_MODE PROPERTY STRINGS off generate use)
set(LO_RENDERER_PGO_FILE "" CACHE FILEPATH "Merged renderer instrumentation profile")
if(NOT LO_RENDERER_PGO_MODE MATCHES "^(off|generate|use)$")
    message(FATAL_ERROR "Invalid LO_RENDERER_PGO_MODE")
endif()
if(NOT LO_RENDERER_PGO_MODE STREQUAL "off")
    if(NOT WIN32 OR NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR NOT MSVC)
        message(FATAL_ERROR "Renderer PGO requires Windows clang-cl")
    endif()
    if(NOT LO_PGO_MODE STREQUAL "off")
        message(FATAL_ERROR "Do not combine renderer-only and whole-program PGO")
    endif()
    if(LO_RENDERER_PGO_MODE STREQUAL "generate")
        execute_process(COMMAND "${CMAKE_CXX_COMPILER}" --print-resource-dir
            OUTPUT_VARIABLE _renderer_clang_resources OUTPUT_STRIP_TRAILING_WHITESPACE
            COMMAND_ERROR_IS_FATAL ANY)
        find_library(_renderer_profile_runtime NAMES clang_rt.profile-x86_64
            PATHS "${_renderer_clang_resources}/lib/windows" NO_DEFAULT_PATH REQUIRED)
        set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/gpu/renderer.cpp" APPEND PROPERTY COMPILE_OPTIONS
            /clang:-fprofile-instr-generate /clang:-fprofile-update=atomic)
        set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/gpu/renderer.cpp" APPEND PROPERTY COMPILE_DEFINITIONS
            LO_RENDERER_PGO_GENERATE=1)
        target_link_libraries(LostOdysseyRecomp PRIVATE "${_renderer_profile_runtime}")
        target_link_options(LostOdysseyRecomp PRIVATE /INCLUDE:__llvm_profile_runtime)
    else()
        if(NOT EXISTS "${LO_RENDERER_PGO_FILE}" OR IS_DIRECTORY "${LO_RENDERER_PGO_FILE}")
            message(FATAL_ERROR "LO_RENDERER_PGO_FILE must name an existing merged profile")
        endif()
        set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/gpu/renderer.cpp" APPEND PROPERTY OBJECT_DEPENDS
            "${LO_RENDERER_PGO_FILE}")
        set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/gpu/renderer.cpp" APPEND PROPERTY COMPILE_OPTIONS
            "/clang:-fprofile-instr-use=${LO_RENDERER_PGO_FILE}")
    endif()
endif()

option(LO_PC_ZEN4 "Use the AMD Zen 4 instruction set for runtime and Plume" OFF)
if(LO_PC_ZEN4)
    if(LO_PC_FALLBACK OR NOT WIN32 OR NOT MSVC OR NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "Zen 4 requires the Windows clang-cl performance build")
    endif()
    set(LO_TURBO_PC ON)
    set(_play_arch znver4)
    target_compile_definitions(LostOdysseyRecomp PRIVATE LO_PC_ZEN4=1)
else()
    set(_play_arch x86-64-v3)
endif()
option(LO_TURBO_PC "Compile runtime and Plume Vulkan backend with x86-64-v3 and -O3" ON)
if(LO_TURBO_PC AND WIN32 AND CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND MSVC)
    target_compile_options(LostOdysseyRecomp PRIVATE /clang:-march=${_play_arch} /clang:-O3)
    # Check the ISA before dynamic C++ initialization, on the baseline ISA.
    set_source_files_properties(os/cpu_features_guard.cpp PROPERTIES
        COMPILE_OPTIONS "/clang:-march=x86-64;/clang:-mxsave"
        SKIP_PRECOMPILE_HEADERS ON
        COMPILE_DEFINITIONS LO_REQUIRE_X86_64_V3=1)
    if(TARGET plume)
        target_compile_options(plume PRIVATE /clang:-march=${_play_arch} /clang:-O3)
    endif()
    message(STATUS "LO_TURBO_PC=ON: enabled /clang:-march=${_play_arch} /clang:-O3 on LostOdysseyRecomp and plume")
endif()


if(LO_PC_FALLBACK)
    set_source_files_properties(os/cpu_features_guard.cpp PROPERTIES
        COMPILE_OPTIONS "/clang:-march=x86-64"
        SKIP_PRECOMPILE_HEADERS ON)
endif()
