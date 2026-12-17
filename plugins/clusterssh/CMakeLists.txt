include(BuildVeyonPlugin)

# Cluster SSH: interactive SSH terminals to the selected computers (teacher side only).
# The terminal widget (qtermwidget) requires Qt >= 6.10 and pseudo terminals (Linux/macOS).
if(VEYON_BUILD_WINDOWS OR VEYON_BUILD_ANDROID OR NOT QT_MAJOR_VERSION EQUAL 6 OR Qt6_VERSION VERSION_LESS 6.10)
	message(STATUS "Cluster SSH plugin disabled (requires Qt >= 6.10 on Linux or macOS)")
	return()
endif()

include(GenerateExportHeader)
include(CheckFunctionExists)

# --- qtermwidget (3rdparty/qtermwidget, built as static library) ---

set(qtermwidget_DIR ${CMAKE_SOURCE_DIR}/3rdparty/qtermwidget/lib)
set(QTERMWIDGET_VERSION_MAJOR 2)
set(QTERMWIDGET_VERSION_MINOR 5)
set(QTERMWIDGET_VERSION_PATCH 0)
set(QTERMWIDGET_INSTALL_DATA_DIR "${VEYON_INSTALL_DATA_DIR}/qtermwidget")
set(QTERMWIDGET_DATA_DIR "${CMAKE_INSTALL_PREFIX}/${QTERMWIDGET_INSTALL_DATA_DIR}")

add_library(veyon-qtermwidget STATIC
	${qtermwidget_DIR}/BlockArray.cpp
	${qtermwidget_DIR}/ColorScheme.cpp
	${qtermwidget_DIR}/Emulation.cpp
	${qtermwidget_DIR}/Emulation.h
	${qtermwidget_DIR}/Filter.cpp
	${qtermwidget_DIR}/Filter.h
	${qtermwidget_DIR}/History.cpp
	${qtermwidget_DIR}/HistorySearch.cpp
	${qtermwidget_DIR}/HistorySearch.h
	${qtermwidget_DIR}/Hyperlink.cpp
	${qtermwidget_DIR}/KeyboardTranslator.cpp
	${qtermwidget_DIR}/konsole_wcwidth.cpp
	${qtermwidget_DIR}/kprocess.cpp
	${qtermwidget_DIR}/kprocess.h
	${qtermwidget_DIR}/kpty.cpp
	${qtermwidget_DIR}/kptydevice.cpp
	${qtermwidget_DIR}/kptydevice.h
	${qtermwidget_DIR}/kptyprocess.cpp
	${qtermwidget_DIR}/kptyprocess.h
	${qtermwidget_DIR}/Pty.cpp
	${qtermwidget_DIR}/Pty.h
	${qtermwidget_DIR}/qtermwidget.cpp
	${qtermwidget_DIR}/qtermwidget.h
	${qtermwidget_DIR}/Screen.cpp
	${qtermwidget_DIR}/ScreenWindow.cpp
	${qtermwidget_DIR}/ScreenWindow.h
	${qtermwidget_DIR}/SearchBar.cpp
	${qtermwidget_DIR}/SearchBar.h
	${qtermwidget_DIR}/SearchBar.ui
	${qtermwidget_DIR}/Session.cpp
	${qtermwidget_DIR}/Session.h
	${qtermwidget_DIR}/ShellCommand.cpp
	${qtermwidget_DIR}/TerminalCharacterDecoder.cpp
	${qtermwidget_DIR}/TerminalDisplay.cpp
	${qtermwidget_DIR}/TerminalDisplay.h
	${qtermwidget_DIR}/tools.cpp
	${qtermwidget_DIR}/Vt102Emulation.cpp
	${qtermwidget_DIR}/Vt102Emulation.h
)

configure_file(${qtermwidget_DIR}/qtermwidget_version.h.in ${CMAKE_CURRENT_BINARY_DIR}/qtermwidget/qtermwidget_version.h @ONLY)
generate_export_header(veyon-qtermwidget
	BASE_NAME QTERMWIDGET
	EXPORT_FILE_NAME ${CMAKE_CURRENT_BINARY_DIR}/qtermwidget/qtermwidget_export.h)

target_include_directories(veyon-qtermwidget PUBLIC ${qtermwidget_DIR} ${CMAKE_CURRENT_BINARY_DIR}/qtermwidget)
target_link_libraries(veyon-qtermwidget PUBLIC Qt6::Widgets)
target_compile_definitions(veyon-qtermwidget
	PUBLIC
		QTERMWIDGET_STATIC_DEFINE
	PRIVATE
		"KB_LAYOUT_DIR=\"${QTERMWIDGET_DATA_DIR}/kb-layouts\""
		"COLORSCHEMES_DIR=\"${QTERMWIDGET_DATA_DIR}/color-schemes\""
		"TRANSLATIONS_DIR=\"${QTERMWIDGET_DATA_DIR}/translations\""
		HAVE_POSIX_OPENPT
		HAVE_SYS_TIME_H)
if(VEYON_BUILD_APPLE)
	target_compile_definitions(veyon-qtermwidget PRIVATE HAVE_UTMPX UTMPX_COMPAT)
endif()
check_function_exists(updwtmpx HAVE_UPDWTMPX)
if(HAVE_UPDWTMPX)
	target_compile_definitions(veyon-qtermwidget PRIVATE HAVE_UPDWTMPX)
endif()
set_target_properties(veyon-qtermwidget PROPERTIES
	POSITION_INDEPENDENT_CODE ON
	UNITY_BUILD OFF
	CXX_STANDARD 20
	CXX_STANDARD_REQUIRED ON)
# third-party code: don't flood the build log with its warnings
target_compile_options(veyon-qtermwidget PRIVATE -w)

install(DIRECTORY ${qtermwidget_DIR}/kb-layouts/ DESTINATION ${QTERMWIDGET_INSTALL_DATA_DIR}/kb-layouts FILES_MATCHING PATTERN "*.keytab")
install(DIRECTORY ${qtermwidget_DIR}/color-schemes/ DESTINATION ${QTERMWIDGET_INSTALL_DATA_DIR}/color-schemes FILES_MATCHING PATTERN "*.*schem*")

# --- plugin ---

build_veyon_plugin(clusterssh
	NAME ClusterSsh
	SOURCES
	ClusterSshFeaturePlugin.cpp
	ClusterSshFeaturePlugin.h
	ClusterSshInputBox.cpp
	ClusterSshInputBox.h
	ClusterSshMacAddressDialog.cpp
	ClusterSshMacAddressDialog.h
	ClusterSshTerminal.cpp
	ClusterSshTerminal.h
	QTermWidgetWrapper.h
	ClusterSshWindow.cpp
	ClusterSshWindow.h
	clusterssh.qrc
)

target_link_libraries(clusterssh PRIVATE veyon-qtermwidget)
# the plugin has no .ui files of its own - without this, AUTOUIC would also generate
# qtermwidget's ui_SearchBar.h (found via its headers), clashing with veyon-qtermwidget
set_target_properties(clusterssh PROPERTIES AUTOUIC OFF)

# own translations (clusterssh_<locale>.qm next to Veyon's translations, loaded by the plugin)
include(CreateTranslations)
file(GLOB clusterssh_translations ${CMAKE_CURRENT_SOURCE_DIR}/clusterssh_*.ts)
file(GLOB clusterssh_translation_sources ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp ${CMAKE_CURRENT_SOURCE_DIR}/*.h)
create_translations(clusterssh "${clusterssh_translations}" "${clusterssh_translation_sources}")
