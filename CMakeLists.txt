cmake_minimum_required(VERSION 3.25)

project(ida-i18n VERSION 1.0.0 LANGUAGES CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(Dependencies)

idai18n_resolve_qt(IDAI18N_QT_ROOT)
idai18n_resolve_idasdk(IDAI18N_IDASDK_ROOT)

set(QT_ROOT "${IDAI18N_QT_ROOT}" CACHE PATH "Qt 6.12.0 installation" FORCE)
set(IDASDK_ROOT "${IDAI18N_IDASDK_ROOT}" CACHE PATH "IDA SDK directory" FORCE)
set(IDA_INSTALL_DIR "D:/IDA Professional 9.5" CACHE PATH "IDA Pro installation directory")
set(IDA_PLUGIN_DIR "${IDA_INSTALL_DIR}/plugins" CACHE PATH "IDA plugins directory")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
  string(REPLACE "/EHsc" "/EHs" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
endif()

find_package(Qt6 6.12 REQUIRED COMPONENTS Core Gui Widgets PATHS "${QT_ROOT}" NO_DEFAULT_PATH)
find_package(Python3 COMPONENTS Interpreter REQUIRED)

set(IDASDK_INCLUDE_DIR "${IDASDK_ROOT}/include")
set(IDA_LIB "${IDASDK_ROOT}/lib/x64_win_64/ida.lib")
set(IDA_QT_LIB_DIR "${IDASDK_ROOT}/lib/x64_win_qt")

set(CATALOG_TSV "${CMAKE_CURRENT_SOURCE_DIR}/data/zh_CN.tsv")
set(GENERATED_DIR "${CMAKE_BINARY_DIR}/generated")
set(GENERATED_CATALOG "${GENERATED_DIR}/catalog_data.cpp")

add_custom_command(
  OUTPUT "${GENERATED_CATALOG}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${GENERATED_DIR}"
  COMMAND "${Python3_EXECUTABLE}"
          "${CMAKE_CURRENT_SOURCE_DIR}/tools/embed_catalog.py"
          "${CATALOG_TSV}" "${GENERATED_CATALOG}"
  DEPENDS "${CATALOG_TSV}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/embed_catalog.py"
  COMMENT "Embedding translation catalog"
  VERBATIM
)

add_library(ida_i18n SHARED
  src/plugin.cpp
  src/language_panel.cpp
  src/translation_catalog.cpp
  src/ui_translator.cpp
  include/ida_i18n/language_panel.h
  include/ida_i18n/translation_catalog.h
  include/ida_i18n/ui_translator.h
  "${GENERATED_CATALOG}"
)

set_target_properties(ida_i18n PROPERTIES
  PREFIX ""
  OUTPUT_NAME "ida_i18n"
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)

target_include_directories(ida_i18n PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${IDASDK_INCLUDE_DIR}"
  "${IDASDK_ROOT}"
  "${QT_ROOT}/include"
  "${QT_ROOT}/include/QtCore"
  "${QT_ROOT}/include/QtGui"
  "${QT_ROOT}/include/QtWidgets"
  "${QT_ROOT}/include/QtCore/6.12.0"
  "${QT_ROOT}/include/QtCore/6.12.0/QtCore"
  "${QT_ROOT}/include/QtGui/6.12.0"
  "${QT_ROOT}/include/QtGui/6.12.0/QtGui"
  "${QT_ROOT}/include/QtWidgets/6.12.0"
  "${QT_ROOT}/include/QtWidgets/6.12.0/QtWidgets"
)

target_compile_definitions(ida_i18n PRIVATE
  __IDP__
  __NT__
  __EA64__=1
  __QT__
  QT_NAMESPACE=QT
  QT_CORE_LIB
  QT_GUI_LIB
  QT_WIDGETS_LIB
  QT_DLL
  QT_THREAD_SUPPORT
  NOMINMAX
  _CRT_SECURE_NO_WARNINGS
)

if(MSVC)
  target_compile_options(ida_i18n PRIVATE
    /EHs
    /utf-8
    /Zc:__cplusplus
    /Zc:wchar_t
    /Zc:inline
    /GR
    /W3
    /wd4127
    /wd4244
    /wd4267
    /wd4996
  )
  target_link_options(ida_i18n PRIVATE /SUBSYSTEM:WINDOWS /MANIFEST:NO)
endif()

target_link_libraries(ida_i18n PRIVATE
  "${IDA_LIB}"
  "${IDA_QT_LIB_DIR}/Qt6Core.lib"
  "${IDA_QT_LIB_DIR}/Qt6Gui.lib"
  "${IDA_QT_LIB_DIR}/Qt6Widgets.lib"
)

option(IDAI18N_COPY_ON_BUILD "Copy plugin DLL into the IDA plugins directory" OFF)
if(IDAI18N_COPY_ON_BUILD)
  add_custom_command(TARGET ida_i18n POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${IDA_PLUGIN_DIR}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:ida_i18n>" "${IDA_PLUGIN_DIR}/$<TARGET_FILE_NAME:ida_i18n>"
    COMMENT "Installing ida_i18n.dll into ${IDA_PLUGIN_DIR}"
  )
endif()

option(IDAI18N_BUILD_TESTS "Build unit tests" ON)
if(IDAI18N_BUILD_TESTS)
  enable_testing()
  add_executable(ida_i18n_tests
    tests/catalog_tests.cpp
    src/translation_catalog.cpp
    include/ida_i18n/translation_catalog.h
    "${GENERATED_CATALOG}"
  )
  set_target_properties(ida_i18n_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
  )
  target_include_directories(ida_i18n_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
  target_compile_features(ida_i18n_tests PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(ida_i18n_tests PRIVATE
      /EHs
      /utf-8
      /Zc:__cplusplus
      /Zc:wchar_t
      /Zc:inline
      /GR
      /W3
    )
  endif()
  target_link_libraries(ida_i18n_tests PRIVATE Qt6::Core)
  add_test(NAME ida_i18n_tests COMMAND ida_i18n_tests)
  get_target_property(_qt_core_location Qt6::Core IMPORTED_LOCATION_RELEASE)
  if(_qt_core_location)
    get_filename_component(_qt_bin_dir "${_qt_core_location}" DIRECTORY)
    set_tests_properties(ida_i18n_tests PROPERTIES
      ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${_qt_bin_dir}"
    )
  endif()
endif()
