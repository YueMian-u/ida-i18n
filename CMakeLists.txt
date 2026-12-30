cmake_minimum_required(VERSION 3.25)

project(ida-i18n VERSION 1.0.0 LANGUAGES CXX)

function(idai18n_resolve_qt out_var)
  set(_candidates)
  if(DEFINED QT_ROOT AND NOT "${QT_ROOT}" STREQUAL "")
    list(APPEND _candidates "${QT_ROOT}")
  endif()
  if(DEFINED ENV{QT_ROOT} AND NOT "$ENV{QT_ROOT}" STREQUAL "")
    list(APPEND _candidates "$ENV{QT_ROOT}")
  endif()
  if(DEFINED ENV{QT_DIR} AND NOT "$ENV{QT_DIR}" STREQUAL "")
    list(APPEND _candidates "$ENV{QT_DIR}")
  endif()
  foreach(_drive C D E F G H)
    file(GLOB _qt_dirs LIST_DIRECTORIES true "${_drive}:/Qt/6.12.*")
    foreach(_qt_dir IN LISTS _qt_dirs)
      list(APPEND _candidates "${_qt_dir}/msvc2022_64")
    endforeach()
  endforeach()
  foreach(_candidate IN LISTS _candidates)
    if(EXISTS "${_candidate}/lib/cmake/Qt6/Qt6Config.cmake")
      set(${out_var} "${_candidate}" PARENT_SCOPE)
      return()
    endif()
  endforeach()
  message(FATAL_ERROR "Qt 6.12 was not found. Pass -DQT_ROOT=<Qt 6.12 msvc2022_64 directory>.")
endfunction()

function(idai18n_resolve_idasdk out_var)
  set(_candidates)
  if(DEFINED IDASDK_ROOT AND NOT "${IDASDK_ROOT}" STREQUAL "")
    list(APPEND _candidates "${IDASDK_ROOT}")
  endif()
  if(DEFINED ENV{IDASDK_ROOT} AND NOT "$ENV{IDASDK_ROOT}" STREQUAL "")
    list(APPEND _candidates "$ENV{IDASDK_ROOT}")
  endif()
  if(DEFINED ENV{IDASDK} AND NOT "$ENV{IDASDK}" STREQUAL "")
    list(APPEND _candidates "$ENV{IDASDK}")
  endif()
  list(APPEND _candidates "${CMAKE_SOURCE_DIR}/.deps/idasdk")
  foreach(_candidate IN LISTS _candidates)
    if(EXISTS "${_candidate}/include/kernwin.hpp"
       AND EXISTS "${_candidate}/lib/x64_win_64/ida.lib"
       AND EXISTS "${_candidate}/lib/x64_win_qt/Qt6Widgets.lib")
      set(${out_var} "${_candidate}" PARENT_SCOPE)
      return()
    endif()
  endforeach()
  message(FATAL_ERROR "IDA SDK was not found. Pass -DIDASDK_ROOT=<IDA SDK directory>.")
endfunction()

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
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
  string(REPLACE "/EHsc" "/EHs" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
endif()

find_package(Qt6 6.12 REQUIRED COMPONENTS Core Gui Widgets PATHS "${QT_ROOT}" NO_DEFAULT_PATH)

set(IDASDK_INCLUDE_DIR "${IDASDK_ROOT}/include")
set(IDA_LIB "${IDASDK_ROOT}/lib/x64_win_64/ida.lib")
set(IDA_QT_LIB_DIR "${IDASDK_ROOT}/lib/x64_win_qt")
set(QT_INCLUDE_DIRS "${QT_ROOT}/include")
foreach(_module Core Gui Widgets)
  list(APPEND QT_INCLUDE_DIRS
    "${QT_ROOT}/include/Qt${_module}"
    "${QT_ROOT}/include/Qt${_module}/${Qt6Core_VERSION}"
    "${QT_ROOT}/include/Qt${_module}/${Qt6Core_VERSION}/Qt${_module}")
endforeach()

set(LOCALES_CSV "${CMAKE_CURRENT_SOURCE_DIR}/data/locales.csv")
if(NOT EXISTS "${LOCALES_CSV}")
  message(FATAL_ERROR "Translation catalog not found: ${LOCALES_CSV}")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${LOCALES_CSV}")
file(READ "${LOCALES_CSV}" LOCALES_DATA)
set(LOCALES_DELIMITER "IDAI18NCSV")
string(FIND "${LOCALES_DATA}" ")${LOCALES_DELIMITER}\"" DELIMITER_POS)
if(NOT DELIMITER_POS EQUAL -1)
  set(LOCALES_DELIMITER "IDAI18NCSV2")
endif()
set(LOCALES_CPP "${CMAKE_BINARY_DIR}/generated/locales_csv.cpp")
set(LOCALES_CODE "#include <cstddef>\n\n")
string(APPEND LOCALES_CODE
  "static const char kLocalesCsv[] = R\"${LOCALES_DELIMITER}(${LOCALES_DATA})${LOCALES_DELIMITER}\";\n\n")
string(APPEND LOCALES_CODE
  "extern \"C\" const char *idai18n_locales_csv(std::size_t *size)\n{\n"
  "  if (size)\n    *size = sizeof(kLocalesCsv) - 1;\n  return kLocalesCsv;\n}\n")
file(WRITE "${LOCALES_CPP}" "${LOCALES_CODE}")

add_library(ida_i18n SHARED
  src/plugin.cpp
  src/languages.cpp
  src/languages.h
  src/language_catalog.cpp
  src/language_catalog.h
  src/interface_translator.cpp
  src/interface_translator.h
  "${LOCALES_CPP}"
)

set_target_properties(ida_i18n PROPERTIES
  PREFIX ""
  OUTPUT_NAME "ida_i18n"
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)

target_include_directories(ida_i18n PRIVATE
  "${IDASDK_INCLUDE_DIR}"
  "${IDASDK_ROOT}"
  ${QT_INCLUDE_DIRS}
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
