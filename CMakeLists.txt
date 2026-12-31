# SPDX-License-Identifier: GPL-3.0-or-later
# Based on PyWinKeyerSerial: Copyright (C) 2021-2026 Michael Bridak (K6GTE)
# Copyright (C) 2026 Stephane Montpetit (VE2SG)
cmake_minimum_required(VERSION 3.20)
project(LinWinKey VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network)

set(CMAKE_AUTOUIC_SEARCH_PATHS ${CMAKE_CURRENT_SOURCE_DIR}/assets)

add_executable(linwinkey
  src/main.cpp
  src/serial_port.h
  src/serial_port.cpp
  src/rpc_server.h
  src/rpc_server.cpp
  src/settings_dialog.h
  src/settings_dialog.cpp
  src/main_window.h
  src/main_window.cpp
  assets/main.ui
  assets/settings.ui
)

target_include_directories(linwinkey PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(linwinkey PRIVATE
  APP_ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
  APP_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(linwinkey PRIVATE
  Qt6::Core
  Qt6::Gui
  Qt6::Widgets
  Qt6::Network
)

include(GNUInstallDirs)
install(TARGETS linwinkey RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES
  assets/JetBrainsMono-Regular.ttf
  assets/OFL.txt
  assets/linwinkey-128.png
  DESTINATION ${CMAKE_INSTALL_DATADIR}/linwinkey
)
install(FILES
  LICENSE
  assets/OFL.txt
  DESTINATION ${CMAKE_INSTALL_DOCDIR}
)
install(FILES assets/linwinkey-128.png
  DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/128x128/apps
  RENAME linwinkey.png
)
install(FILES assets/linwinkey.desktop
  DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)

set(CPACK_GENERATOR "DEB")
set(CPACK_PACKAGE_NAME "linwinkey")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "CW serial keyer controller and XML-RPC bridge")
set(CPACK_PACKAGE_CONTACT "Stephane Montpetit <individu42@users.noreply.github.com>")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Stephane Montpetit (VE2SG) <individu42@users.noreply.github.com>")
set(CPACK_DEBIAN_PACKAGE_SECTION "hamradio")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
include(CPack)
