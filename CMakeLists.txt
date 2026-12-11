# wfc-mscomctl: Windows Common Controls (mscomctl.ocx, library MSComctlLib).
#
# The member table is generated from the type-library evidence
# (scripts/New-UiControlTables.ps1 in WFC).
# The table is built static by default; WFC_MSCOMCTL_SHARED builds it as
# mscomctl.ocx so a program can load it at run time instead. The version is
# the one in VERSION and is stamped into the DLL's version resource.
#
# Test names: standalone the CTest names are TC-NNNN-<name>. When another
# project (WFC) adds this directory, every name gets the prefix in
# WFC_MSCOMCTL_TEST_PREFIX, "wfc-mscomctl-" by default, so that names from
# different libraries never collide (wfc-mscomctl-TC-NNNN-<name>). The including
# project may set the variable (also to empty) before add_subdirectory.
#
# Parent project variables used when present: WFC_OCX_SHARED (the default of
# WFC_MSCOMCTL_SHARED) and the functions wfc_enable_strict_warnings and
# wsp_enable_hardening.

# Standalone build: the library outside WFC. WFC itself adds this directory
# with add_subdirectory and supplies the project, CTest and the WSP hardening.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  cmake_minimum_required(VERSION 3.28)
  project(wfc-mscomctl LANGUAGES CXX)
  if(WFC_WINELIB)
    # winegcc writes name.exe (a launcher) and name.exe.so; the platform module
    # resets the suffix when the project is declared, so it is set here.
    set(CMAKE_EXECUTABLE_SUFFIX ".exe")
  endif()
  option(WFC_BUILD_TESTS "Build the tests" ON)
  include(CTest)
  list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
  include(WfcWarnings)
  # WSP-SEC-0015: the pinned WSP baseline supplies the hardening flags (not for
  # the WebAssembly and Winelib targets, whose toolchains do not take them).
  if(
    EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/wsp/tools/cmake/WspBuild.cmake"
    AND NOT EMSCRIPTEN
    AND NOT WFC_WINELIB
  )
    include("${CMAKE_CURRENT_SOURCE_DIR}/wsp/tools/cmake/WspBuild.cmake")
  endif()
endif()

if(NOT DEFINED WFC_MSCOMCTL_TEST_PREFIX)
  # Not PROJECT_IS_TOP_LEVEL: this directory declares no project when it is
  # added, so that variable would still describe the parent's project.
  if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(WFC_MSCOMCTL_TEST_PREFIX "")
  else()
    set(WFC_MSCOMCTL_TEST_PREFIX "wfc-mscomctl-")
  endif()
endif()

if(NOT DEFINED WFC_OCX_SHARED)
  set(WFC_OCX_SHARED OFF)
endif()
option(
  WFC_MSCOMCTL_SHARED
  "Build the WFC mscomctl library as mscomctl.ocx"
  ${WFC_OCX_SHARED}
)

file(
  STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION"
  WFC_MSCOMCTL_VERSION
  LIMIT_COUNT 1
)
set(
  WFC_MSCOMCTL_VERSION
  "${WFC_MSCOMCTL_VERSION}"
  CACHE INTERNAL
  "wfcmscomctl version"
)

set(WFC_MSCOMCTL_SOURCES src/mscomctl_tables.cpp)
if(WIN32 OR WFC_WINELIB)
  list(APPEND WFC_MSCOMCTL_SOURCES src/progress_bar_win32.cpp)
endif()

if(WFC_MSCOMCTL_SHARED AND WIN32)
  enable_language(RC)
  string(REPLACE "." ";" version_parts "${WFC_MSCOMCTL_VERSION}")
  list(GET version_parts 0 WFC_LIB_VERSION_MAJOR)
  list(GET version_parts 1 WFC_LIB_VERSION_MINOR)
  list(GET version_parts 2 WFC_LIB_VERSION_PATCH)
  set(WFC_LIB_VERSION "${WFC_MSCOMCTL_VERSION}")
  file(
    STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/TARGET"
    WFC_LIB_TARGET
    LIMIT_COUNT 1
  )
  configure_file(
    src/registration_info.hpp.in
    "${CMAKE_CURRENT_BINARY_DIR}/registration_info.hpp"
    @ONLY
  )
  set(WFC_LIB_NAME wfcmscomctl)
  set(WFC_LIB_FILE mscomctl.ocx)
  set(WFC_LIB_DESCRIPTION "WFC Windows Common Controls")
  configure_file(
    version.rc.in
    "${CMAKE_CURRENT_BINARY_DIR}/wfcmscomctl.rc"
    @ONLY
  )
  add_library(
    wfc_mscomctl
    SHARED
    ${WFC_MSCOMCTL_SOURCES}
    src/registration.cpp
    src/wfcmscomctl.def
    "${CMAKE_CURRENT_BINARY_DIR}/wfcmscomctl.rc"
  )
  target_include_directories(wfc_mscomctl PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
  target_link_libraries(wfc_mscomctl PRIVATE advapi32 ole32 oleaut32)
  target_compile_definitions(
    wfc_mscomctl
    PUBLIC WFC_MSCOMCTL_SHARED
    PRIVATE WFC_MSCOMCTL_BUILD_DLL
  )
  set_target_properties(
    wfc_mscomctl
    PROPERTIES
      OUTPUT_NAME mscomctl
      SUFFIX ".ocx"
      ARCHIVE_OUTPUT_NAME wfcmscomctl
      PDB_NAME wfcmscomctl
      VERSION "${WFC_MSCOMCTL_VERSION}"
      RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
  )
else()
  add_library(wfc_mscomctl STATIC ${WFC_MSCOMCTL_SOURCES})
  set_target_properties(wfc_mscomctl PROPERTIES OUTPUT_NAME wfcmscomctl_static)
endif()
target_include_directories(
  wfc_mscomctl
  PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_compile_features(wfc_mscomctl PRIVATE cxx_std_20)
if(WIN32 OR WFC_WINELIB)
  target_link_libraries(wfc_mscomctl PRIVATE comctl32 gdi32 user32)
endif()
if(COMMAND wfc_enable_strict_warnings)
  wfc_enable_strict_warnings(wfc_mscomctl)
endif()
if(COMMAND wsp_enable_hardening)
  wsp_enable_hardening(wfc_mscomctl)
endif()

# --- Tests --------------------------------------------------------------------
# The table (any build) and, in the shared build, the DLL itself: a C program
# loads mscomctl.ocx, checks its COM entry points and version resource, and
# registers and unregisters it in the registry of the current user.
if(BUILD_TESTING AND WFC_BUILD_TESTS)
  add_executable(mscomctl_tables_test tests/mscomctl_tables_test.cpp)
  target_link_libraries(mscomctl_tables_test PRIVATE wfc_mscomctl)
  if(WFC_MSCOMCTL_SHARED)
    # Next to the DLL, so the program finds it.
    set_target_properties(
      mscomctl_tables_test
      PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    )
  endif()
  target_compile_features(mscomctl_tables_test PRIVATE cxx_std_20)
  if(COMMAND wfc_enable_strict_warnings)
    wfc_enable_strict_warnings(mscomctl_tables_test)
  endif()
  if(COMMAND wsp_enable_hardening)
    wsp_enable_hardening(mscomctl_tables_test)
  endif()
  add_test(
    NAME ${WFC_MSCOMCTL_TEST_PREFIX}TC-0001-tables
    COMMAND mscomctl_tables_test
  )
  set_tests_properties(
    ${WFC_MSCOMCTL_TEST_PREFIX}TC-0001-tables
    PROPERTIES LABELS "unit;mp-0010;mscomctl" TIMEOUT 120
  )

  add_executable(mscomctl_range_test tests/range_test.cpp)
  target_link_libraries(mscomctl_range_test PRIVATE wfc_mscomctl)
  if(WIN32 AND NOT WFC_WINELIB)
    target_compile_definitions(mscomctl_range_test PRIVATE WFC_TEST_WIN32_PAINT)
    target_link_libraries(mscomctl_range_test PRIVATE comctl32 gdi32 user32)
  endif()
  if(WFC_MSCOMCTL_SHARED)
    # Next to the DLL, so the program finds it.
    set_target_properties(
      mscomctl_range_test
      PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    )
  endif()
  target_compile_features(mscomctl_range_test PRIVATE cxx_std_20)
  if(COMMAND wfc_enable_strict_warnings)
    wfc_enable_strict_warnings(mscomctl_range_test)
  endif()
  if(COMMAND wsp_enable_hardening)
    wsp_enable_hardening(mscomctl_range_test)
  endif()
  add_test(
    NAME ${WFC_MSCOMCTL_TEST_PREFIX}TC-0002-range
    COMMAND mscomctl_range_test
  )
  set_tests_properties(
    ${WFC_MSCOMCTL_TEST_PREFIX}TC-0002-range
    PROPERTIES LABELS "unit;mp-0010;mscomctl" TIMEOUT 120
  )

  add_executable(mscomctl_layout_test tests/layout_test.cpp)
  target_link_libraries(mscomctl_layout_test PRIVATE wfc_mscomctl)
  if(WFC_MSCOMCTL_SHARED)
    # Next to the DLL, so the program finds it.
    set_target_properties(
      mscomctl_layout_test
      PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    )
  endif()
  target_compile_features(mscomctl_layout_test PRIVATE cxx_std_20)
  if(COMMAND wfc_enable_strict_warnings)
    wfc_enable_strict_warnings(mscomctl_layout_test)
  endif()
  if(COMMAND wsp_enable_hardening)
    wsp_enable_hardening(mscomctl_layout_test)
  endif()
  add_test(
    NAME ${WFC_MSCOMCTL_TEST_PREFIX}TC-0003-layout
    COMMAND mscomctl_layout_test
  )
  set_tests_properties(
    ${WFC_MSCOMCTL_TEST_PREFIX}TC-0003-layout
    PROPERTIES LABELS "unit;mp-0010;mscomctl" TIMEOUT 120
  )

  add_executable(mscomctl_items_test tests/items_test.cpp)
  target_link_libraries(mscomctl_items_test PRIVATE wfc_mscomctl)
  if(WFC_MSCOMCTL_SHARED)
    # Next to the DLL, so the program finds it.
    set_target_properties(
      mscomctl_items_test
      PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    )
  endif()
  target_compile_features(mscomctl_items_test PRIVATE cxx_std_20)
  if(COMMAND wfc_enable_strict_warnings)
    wfc_enable_strict_warnings(mscomctl_items_test)
  endif()
  if(COMMAND wsp_enable_hardening)
    wsp_enable_hardening(mscomctl_items_test)
  endif()
  add_test(
    NAME ${WFC_MSCOMCTL_TEST_PREFIX}TC-0004-items
    COMMAND mscomctl_items_test
  )
  set_tests_properties(
    ${WFC_MSCOMCTL_TEST_PREFIX}TC-0004-items
    PROPERTIES LABELS "unit;mp-0010;mscomctl" TIMEOUT 120
  )

  add_executable(mscomctl_toolbar_test tests/toolbar_test.cpp)
  target_link_libraries(mscomctl_toolbar_test PRIVATE wfc_mscomctl)
  if(WFC_MSCOMCTL_SHARED)
    # Next to the DLL, so the program finds it.
    set_target_properties(
      mscomctl_toolbar_test
      PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    )
  endif()
  target_compile_features(mscomctl_toolbar_test PRIVATE cxx_std_20)
  if(COMMAND wfc_enable_strict_warnings)
    wfc_enable_strict_warnings(mscomctl_toolbar_test)
  endif()
  if(COMMAND wsp_enable_hardening)
    wsp_enable_hardening(mscomctl_toolbar_test)
  endif()
  add_test(
    NAME ${WFC_MSCOMCTL_TEST_PREFIX}TC-0005-toolbar
    COMMAND mscomctl_toolbar_test
  )
  set_tests_properties(
    ${WFC_MSCOMCTL_TEST_PREFIX}TC-0005-toolbar
    PROPERTIES LABELS "unit;mp-0010;mscomctl" TIMEOUT 120
  )

  add_executable(mscomctl_tree_test tests/tree_test.cpp)
  target_link_libraries(mscomctl_tree_test PRIVATE wfc_mscomctl)
  if(WFC_MSCOMCTL_SHARED)
    # Next to the DLL, so the program finds it.
    set_target_properties(
      mscomctl_tree_test
      PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    )
  endif()
  target_compile_features(mscomctl_tree_test PRIVATE cxx_std_20)
  if(COMMAND wfc_enable_strict_warnings)
    wfc_enable_strict_warnings(mscomctl_tree_test)
  endif()
  if(COMMAND wsp_enable_hardening)
    wsp_enable_hardening(mscomctl_tree_test)
  endif()
  add_test(
    NAME ${WFC_MSCOMCTL_TEST_PREFIX}TC-0006-tree
    COMMAND mscomctl_tree_test
  )
  set_tests_properties(
    ${WFC_MSCOMCTL_TEST_PREFIX}TC-0006-tree
    PROPERTIES LABELS "unit;mp-0010;mscomctl" TIMEOUT 120
  )

  add_executable(mscomctl_list_test tests/list_test.cpp)
  target_link_libraries(mscomctl_list_test PRIVATE wfc_mscomctl)
  if(WFC_MSCOMCTL_SHARED)
    # Next to the DLL, so the program finds it.
    set_target_properties(
      mscomctl_list_test
      PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    )
  endif()
  target_compile_features(mscomctl_list_test PRIVATE cxx_std_20)
  if(COMMAND wfc_enable_strict_warnings)
    wfc_enable_strict_warnings(mscomctl_list_test)
  endif()
  if(COMMAND wsp_enable_hardening)
    wsp_enable_hardening(mscomctl_list_test)
  endif()
  add_test(
    NAME ${WFC_MSCOMCTL_TEST_PREFIX}TC-0007-list
    COMMAND mscomctl_list_test
  )
  set_tests_properties(
    ${WFC_MSCOMCTL_TEST_PREFIX}TC-0007-list
    PROPERTIES LABELS "unit;mp-0010;mscomctl" TIMEOUT 120
  )

  add_executable(mscomctl_images_test tests/images_test.cpp)
  target_link_libraries(mscomctl_images_test PRIVATE wfc_mscomctl)
  if(WFC_MSCOMCTL_SHARED)
    # Next to the DLL, so the program finds it.
    set_target_properties(
      mscomctl_images_test
      PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    )
  endif()
  target_compile_features(mscomctl_images_test PRIVATE cxx_std_20)
  if(COMMAND wfc_enable_strict_warnings)
    wfc_enable_strict_warnings(mscomctl_images_test)
  endif()
  if(COMMAND wsp_enable_hardening)
    wsp_enable_hardening(mscomctl_images_test)
  endif()
  add_test(
    NAME ${WFC_MSCOMCTL_TEST_PREFIX}TC-0008-images
    COMMAND mscomctl_images_test
  )
  set_tests_properties(
    ${WFC_MSCOMCTL_TEST_PREFIX}TC-0008-images
    PROPERTIES LABELS "unit;mp-0010;mscomctl" TIMEOUT 120
  )

  if(WIN32 AND WFC_MSCOMCTL_SHARED)
    enable_language(C)
    add_executable(mscomctl_dll_test tests/mscomctl_dll_test.c)
    target_link_libraries(mscomctl_dll_test PRIVATE version advapi32)
    add_dependencies(mscomctl_dll_test wfc_mscomctl)
    if(MSVC)
      target_compile_options(mscomctl_dll_test PRIVATE /W4 /WX)
    else()
      target_compile_options(mscomctl_dll_test PRIVATE -Wall -Wextra -Werror)
    endif()
    if(COMMAND wsp_enable_hardening)
      wsp_enable_hardening(mscomctl_dll_test)
    endif()
    add_test(
      NAME ${WFC_MSCOMCTL_TEST_PREFIX}TC-0009-dll
      COMMAND
        mscomctl_dll_test "$<TARGET_FILE:wfc_mscomctl>"
        "${WFC_MSCOMCTL_VERSION}" "${WFC_LIB_TARGET}"
    )
    set_tests_properties(
      ${WFC_MSCOMCTL_TEST_PREFIX}TC-0009-dll
      PROPERTIES
        LABELS "integration;mp-0010;mscomctl"
        RESOURCE_LOCK registry
        SKIP_RETURN_CODE 77
    )
  endif()
endif()

# --- WebAssembly demo ---------------------------------------------------------
# With Emscripten the member table also builds as a module and a page that lists
# the classes (web/index.html); CI opens the page in Chromium for the README
# screenshot.
if(EMSCRIPTEN)
  file(
    STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/TARGET"
    WFC_WEB_TARGET
    LIMIT_COUNT 1
  )
  add_executable(mscomctl_web web/wasm_api.cpp)
  target_link_libraries(mscomctl_web PRIVATE wfc_mscomctl)
  target_compile_features(mscomctl_web PRIVATE cxx_std_20)
  target_compile_definitions(
    mscomctl_web
    PRIVATE
      WFC_WEB_VERSION="${WFC_MSCOMCTL_VERSION}"
      WFC_WEB_TARGET="${WFC_WEB_TARGET}"
  )
  set_target_properties(mscomctl_web PROPERTIES OUTPUT_NAME mscomctl SUFFIX .js)
  set(
    WFC_WEB_NAMES
    library_name
    library_version
    library_target
    class_count
    class_name
    member_count
    event_count
    member_name
    event_name
  )
  string(JOIN "','_" WFC_WEB_EXPORTS ${WFC_WEB_NAMES})
  target_link_options(
    mscomctl_web
    PRIVATE
      -sMODULARIZE=1
      -sEXPORT_NAME=create_mscomctl
      "-sEXPORTED_FUNCTIONS=['_${WFC_WEB_EXPORTS}']"
      "-sEXPORTED_RUNTIME_METHODS=['ccall','UTF8ToString']"
      -sENVIRONMENT=web,node
  )
  add_custom_command(
    TARGET mscomctl_web
    POST_BUILD
    COMMAND
      "${CMAKE_COMMAND}" -E copy "${CMAKE_CURRENT_SOURCE_DIR}/web/index.html"
      "$<TARGET_FILE_DIR:mscomctl_web>/index.html"
  )
endif()
