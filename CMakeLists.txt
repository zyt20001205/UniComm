cmake_minimum_required(VERSION 3.31)
project(UniComm)

set(CMAKE_INSTALL_PREFIX "D:/Workspace/CLionProjects/UniComm-dist/latest" CACHE PATH "UniComm install directory" FORCE)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS
        Concurrent
        Core
        Core5Compat
        Graphs
        Gui
        HttpServer
        Multimedia
        Network
        Pdf
        PrintSupport
        Qml
        Quick
        QuickControls2
        QuickWidgets
        SerialPort
        Sql
        Svg
        TextToSpeech
        WebSockets
        Widgets
)

find_package(ICU REQUIRED COMPONENTS i18n uc)
find_package(KDDockWidgets-qt6 CONFIG REQUIRED)
find_package(Nuspell CONFIG REQUIRED)
find_package(OpenCV 5 CONFIG REQUIRED COMPONENTS core features geometry imgproc)
find_package(OpenSSL 3 REQUIRED COMPONENTS Crypto)
find_package(PkgConfig REQUIRED)
find_package(Qt6Keychain CONFIG REQUIRED)
pkg_check_modules(LUA REQUIRED IMPORTED_TARGET lua5.5)
# The UCRT64 Tesseract target references OpenMP and CURL.
find_package(OpenMP REQUIRED COMPONENTS CXX)
find_package(CURL CONFIG REQUIRED)
find_package(Tesseract CONFIG REQUIRED)

if (CMAKE_BUILD_TYPE STREQUAL "Release")
    set(GUI_TYPE WIN32)
else ()
    set(GUI_TYPE "")
endif ()

file(GLOB_RECURSE UNICOMM_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/src/*.cpp"
        "${CMAKE_SOURCE_DIR}/include/*.h"
)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(UniComm ${GUI_TYPE}
        resources/icon/app.rc
        ${UNICOMM_SOURCES}
)

file(GLOB_RECURSE UNICOMM_QML CONFIGURE_DEPENDS
        RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
        "qml/*.qml"
)

set_source_files_properties(
        qml/util/CompletionKindStyle.qml
        qml/util/DiffStyle.qml
        qml/util/GitStyle.qml
        qml/util/SymbolKindStyle.qml
        PROPERTIES QT_QML_SINGLETON_TYPE TRUE
)

qt_add_qml_module(UniComm
        URI UniComm
        RESOURCE_PREFIX "/"
        NO_RESOURCE_TARGET_PATH
        QML_FILES
        ${UNICOMM_QML}
)

# Publish the module descriptor on Qt's import path while keeping the existing qrc:/qml URLs.
qt_add_resources(UniComm "qml_import"
        PREFIX "/qt/qml/UniComm"
        BASE "${CMAKE_CURRENT_BINARY_DIR}/UniComm"
        FILES "${CMAKE_CURRENT_BINARY_DIR}/UniComm/qmldir"
)

file(GLOB_RECURSE UNICOMM_ICON CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/resources/*.ico"
        "${CMAKE_SOURCE_DIR}/resources/*.png"
        "${CMAKE_SOURCE_DIR}/resources/*.svg"
)

qt_add_resources(UniComm "icon_resources"
        PREFIX "/icon"
        BASE "${CMAKE_SOURCE_DIR}/resources/icon"
        FILES
        ${UNICOMM_ICON}
)

qt_add_resources(UniComm "config_resources"
        PREFIX "/config"
        BASE "resources/config"
        FILES
        "resources/config/config.json"
        "resources/config/api.json"
)

set(UNICOMM_INCLUDE "${CMAKE_SOURCE_DIR}/include")
set(THEME_DIR "${CMAKE_SOURCE_DIR}/resources/theme")

set(MISC_DIR "${CMAKE_SOURCE_DIR}/3rd/misc")
set(MISC_BIN "${MISC_DIR}/bin")

#3rd alphabetical order
block()
    set(CMAKE_AUTOMOC OFF)
    set(CMAKE_AUTOUIC OFF)
    set(CMAKE_AUTORCC OFF)
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    set(CMARK_TESTS OFF)
    set(CMARK_SHARED OFF)
    set(CMARK_STATIC ON)
    add_subdirectory(3rd/cmark-gfm EXCLUDE_FROM_ALL)
endblock()

find_path(DRMINGW_INCLUDE NAMES exchndl.h REQUIRED)
find_library(DRMINGW_LIB NAMES exchndl HINTS "${DRMINGW_INCLUDE}/../lib" REQUIRED)
find_file(EXCHNDL_DLL NAMES exchndl.dll HINTS "${DRMINGW_INCLUDE}/../bin" REQUIRED)
find_file(MGWHELP_DLL NAMES mgwhelp.dll HINTS "${DRMINGW_INCLUDE}/../bin" REQUIRED)
set(DRMINGW_DLLS "${EXCHNDL_DLL}" "${MGWHELP_DLL}")

# FindICU exposes MinGW import libraries; the runtime DLLs are in bin.
cmake_path(GET ICU_INCLUDE_DIR PARENT_PATH ICU_PREFIX)
string(REGEX MATCH "^[0-9]+" ICU_MAJOR "${ICU_VERSION}")
set(ICU_DLLS
        "${ICU_PREFIX}/bin/libicudt${ICU_MAJOR}.dll"
        "${ICU_PREFIX}/bin/libicuin${ICU_MAJOR}.dll"
        "${ICU_PREFIX}/bin/libicuuc${ICU_MAJOR}.dll"
)

set(JAVASCRIPT_DIR "${CMAKE_SOURCE_DIR}/3rd/javascript")

set(KDDW_DLL "$<TARGET_FILE:KDAB::kddockwidgets>")

file(GLOB LEXILLA_SOURCES CONFIGURE_DEPENDS
        3rd/lexilla/lexers/Lex*.cxx
        3rd/lexilla/lexlib/*.cxx
)
add_library(lexilla SHARED
        ${LEXILLA_SOURCES}
        3rd/lexilla/src/Lexilla.cxx
        3rd/lexilla/src/LexillaVersion.rc
)
target_include_directories(lexilla PUBLIC 3rd/lexilla/include PRIVATE 3rd/lexilla/lexlib 3rd/scintilla/include)
set_target_properties(lexilla PROPERTIES PREFIX "" AUTOMOC OFF AUTOUIC OFF AUTORCC OFF CXX_STANDARD 17)

find_file(LUA_DLL NAMES lua55.dll HINTS "${LUA_PREFIX}/bin" REQUIRED)

set(LUALS_DIR "${CMAKE_SOURCE_DIR}/3rd/lua-language-server")

set(Nuspell_Dict "${CMAKE_SOURCE_DIR}/3rd/nuspell/dict")
set(NUSPELL_DLL "$<TARGET_FILE:Nuspell::nuspell>")

set(QTKEYCHAIN_DLL "$<TARGET_FILE:Qt6Keychain::Qt6Keychain>")

pkg_get_variable(PCRE2_PREFIX libpcre2-8 prefix)
find_program(RIPGREP_EXE NAMES rg HINTS "${PCRE2_PREFIX}/bin" NO_DEFAULT_PATH REQUIRED)
set(RIPGREP_FILES
        "${RIPGREP_EXE}"
        "${PCRE2_PREFIX}/bin/libpcre2-8-0.dll"
)

add_subdirectory(3rd/scintilla)

block()
    set(CMAKE_AUTOMOC OFF)
    set(CMAKE_AUTOUIC OFF)
    set(CMAKE_AUTORCC OFF)
    set(BUILD_SHARED_LIBS OFF)
    set(SIMPLEBLE_INSTALL OFF)
    add_subdirectory(3rd/simpleble/simpleble EXCLUDE_FROM_ALL)
    if(MINGW)
        cmake_host_system_information(RESULT sdk QUERY WINDOWS_REGISTRY
                "HKLM/SOFTWARE/Microsoft/Windows Kits/Installed Roots" VALUE KitsRoot10)
        file(GLOB projections "${sdk}/Include/*/cppwinrt")
        list(SORT projections COMPARE NATURAL ORDER DESCENDING)
        find_path(CPPWINRT_INCLUDE winrt/base.h HINTS ${projections} REQUIRED)
        target_include_directories(simpleble SYSTEM PRIVATE "${CPPWINRT_INCLUDE}")
        target_compile_features(simpleble PRIVATE cxx_std_20)
        target_link_libraries(simpleble PRIVATE runtimeobject)
    endif()
endblock()

set(SOL2_DIR "${CMAKE_SOURCE_DIR}/3rd/sol2")
set(SOL2_INCLUDE "${SOL2_DIR}/include")

set(Tesseract_Lang "${CMAKE_SOURCE_DIR}/3rd/tesseract/lang")
set(OCR_DLLS "$<TARGET_FILE:Tesseract::libtesseract>" "$<TARGET_FILE:leptonica>")

set(VTERM_DIR "${CMAKE_SOURCE_DIR}/3rd/vterm-unicomm")
add_subdirectory("${VTERM_DIR}" "${CMAKE_BINARY_DIR}/3rd/vterm-unicomm")

find_path(WEBVIEW2_INCLUDE NAMES WebView2.h REQUIRED)
find_file(WEBVIEW2_DLL NAMES WebView2Loader.dll HINTS "${WEBVIEW2_INCLUDE}/../bin" REQUIRED)

target_include_directories(UniComm PRIVATE
        ${UNICOMM_INCLUDE}
        ${UNICOMM_INCLUDE}/agent
        ${UNICOMM_INCLUDE}/agent/module
        ${UNICOMM_INCLUDE}/analysis
        ${UNICOMM_INCLUDE}/core
        ${UNICOMM_INCLUDE}/debug
        ${UNICOMM_INCLUDE}/document
        ${UNICOMM_INCLUDE}/document/module
        ${UNICOMM_INCLUDE}/mainWindow
        ${UNICOMM_INCLUDE}/port
        ${UNICOMM_INCLUDE}/qml
        ${UNICOMM_INCLUDE}/runtime
        ${UNICOMM_INCLUDE}/service
        ${UNICOMM_INCLUDE}/service/git
        ${UNICOMM_INCLUDE}/terminal
        ${UNICOMM_INCLUDE}/terminal/module
        ${UNICOMM_INCLUDE}/types
        ${CMAKE_CURRENT_SOURCE_DIR}/3rd/cmark-gfm/src
        ${CMAKE_CURRENT_SOURCE_DIR}/3rd/cmark-gfm/extensions
        ${CMAKE_CURRENT_BINARY_DIR}/3rd/cmark-gfm/src
        ${DRMINGW_INCLUDE}
        ${SOL2_INCLUDE}
        ${Tesseract_INCLUDE_DIRS}
        ${WEBVIEW2_INCLUDE}
)

target_link_libraries(UniComm PRIVATE
        Qt6::Concurrent
        Qt6::Core
        Qt6::Core5Compat
        Qt6::Gui
        Qt6::Graphs
        Qt6::HttpServer
        Qt6::Multimedia
        Qt6::Network
        Qt6::Pdf
        Qt6::PrintSupport
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::QuickWidgets
        Qt6::SerialPort
        Qt6::Sql
        Qt6::Svg
        Qt6::TextToSpeech
        Qt6::WebSockets
        Qt6::Widgets
        OpenSSL::Crypto
        libcmark-gfm-extensions_static
        libcmark-gfm_static
        ${DRMINGW_LIB}
        ICU::uc
        KDAB::kddockwidgets
        lexilla
        PkgConfig::LUA
        Nuspell::nuspell
        opencv_core
        opencv_features
        opencv_geometry
        opencv_imgproc
        Qt6Keychain::Qt6Keychain
        ScintillaEdit
        simpleble::simpleble
        Tesseract::libtesseract
        UniComm_Vterm
        "${WEBVIEW2_DLL}"
        ole32
)

target_compile_definitions(UniComm PRIVATE
        LUA_BUILD_AS_DLL
        $<$<CONFIG:Release>:QT_NO_DEBUG_OUTPUT>
)

target_compile_options(UniComm PRIVATE
        $<$<CONFIG:Debug>:-g>
        $<$<CONFIG:Release>:-g1>
        $<$<CONFIG:Release>:-fno-omit-frame-pointer>
)

if(MINGW)
    set_source_files_properties(src/runtime/luaInterpreter.cpp PROPERTIES COMPILE_OPTIONS "-Wa,-mbig-obj")
endif()

set(UNICOMM_RUNTIME_DLLS
        ${DRMINGW_DLLS}
        ${ICU_DLLS}
        "${KDDW_DLL}"
        "${LUA_DLL}"
        ${NUSPELL_DLL}
        ${OCR_DLLS}
        "${QTKEYCHAIN_DLL}"
        "${WEBVIEW2_DLL}"
)

install(TARGETS UniComm ScintillaEdit lexilla
        RUNTIME DESTINATION "."
)

install(FILES ${UNICOMM_RUNTIME_DLLS} DESTINATION ".")
install(DIRECTORY "${MISC_BIN}/" DESTINATION ".")

# The features DLL also loads DNN, Protobuf and their runtime dependencies.
install(IMPORTED_RUNTIME_ARTIFACTS opencv_core opencv_features opencv_geometry opencv_imgproc
        RUNTIME_DEPENDENCY_SET OpenCVRuntime
        RUNTIME DESTINATION "." COMPONENT OpenCVRuntime)
install(RUNTIME_DEPENDENCY_SET OpenCVRuntime
        PRE_EXCLUDE_REGEXES "^(api|ext)-ms-"
        POST_EXCLUDE_REGEXES "[/\\\\][Ss][Yy][Ss][Tt][Ee][Mm]32[/\\\\]"
        RUNTIME DESTINATION "." COMPONENT OpenCVRuntime)

install(DIRECTORY "${THEME_DIR}/"
        DESTINATION "theme"
)
install(DIRECTORY "${JAVASCRIPT_DIR}/"
        DESTINATION "javascript"
)
install(DIRECTORY "${LUALS_DIR}/"
        DESTINATION "lua-language-server"
)
install(CODE [[
    file(REMOVE_RECURSE
        "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lua-language-server/meta/3rd/UniComm"
    )
]])
install(DIRECTORY "${CMAKE_SOURCE_DIR}/resources/meta/"
        DESTINATION "lua-language-server/meta"
)

install(DIRECTORY "${Nuspell_Dict}/"
        DESTINATION "dict"
)
install(FILES ${RIPGREP_FILES}
        DESTINATION "ripgrep"
)
install(DIRECTORY "${Tesseract_Lang}/"
        DESTINATION "."
)
install(FILES "${CMAKE_SOURCE_DIR}/resources/config/qt.conf" DESTINATION "." COMPONENT QtRuntime)
# GraphsView loads this QML module internally, outside qmlimportscanner's input.
install(IMPORTED_RUNTIME_ARTIFACTS Qt6::Graphs2DImpl RUNTIME DESTINATION "." COMPONENT QtRuntime)
install(DIRECTORY "$<TARGET_FILE_DIR:Qt6::qtgraphs2dimplplugin>/"
        DESTINATION "qml/QtGraphs2D/impl" COMPONENT QtRuntime)
install(CODE "
    execute_process(
        COMMAND \"$<TARGET_FILE:Qt6::windeployqt>\" --force --qtpaths \"$<TARGET_FILE:Qt6::qtpaths>\"
                --qmldir \"${CMAKE_SOURCE_DIR}/qml\"
                \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/$<TARGET_FILE_NAME:UniComm>\"
        COMMAND_ERROR_IS_FATAL ANY)
" COMPONENT QtRuntime)

add_custom_command(TARGET UniComm POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${UNICOMM_RUNTIME_DLLS} "$<TARGET_FILE_DIR:UniComm>"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${MISC_BIN}" "$<TARGET_FILE_DIR:UniComm>"
        COMMAND ${CMAKE_COMMAND} --install "${CMAKE_BINARY_DIR}" --config "$<CONFIG>"
        --component OpenCVRuntime --prefix "$<TARGET_FILE_DIR:UniComm>"
        COMMAND ${CMAKE_COMMAND} --install "${CMAKE_BINARY_DIR}" --config "$<CONFIG>"
        --component QtRuntime --prefix "$<TARGET_FILE_DIR:UniComm>"
        COMMENT "RUNTIME DEPENDENCIES COPIED"
        VERBATIM)
#theme
add_custom_command(TARGET UniComm POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${THEME_DIR}"
        "${CMAKE_BINARY_DIR}/theme"
        COMMENT "THEME DIR COPIED")
#highlight-11.11.1 + mermaid-11.16.0
add_custom_command(TARGET UniComm POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${JAVASCRIPT_DIR}"
        "${CMAKE_BINARY_DIR}/javascript"
        COMMENT "JAVASCRIPT COPIED")
#lua-language-server-3.18.2 + UniComm assets
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${LUALS_DIR}"
        "${CMAKE_BINARY_DIR}/lua-language-server"
        COMMAND ${CMAKE_COMMAND} -E remove_directory
        "${CMAKE_BINARY_DIR}/lua-language-server/meta/3rd/UniComm"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/resources/meta"
        "${CMAKE_BINARY_DIR}/lua-language-server/meta"
        COMMENT "LUALS DIR AND UNICOMM ASSETS COPIED")
#nuspell
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${Nuspell_Dict}"
        "${CMAKE_BINARY_DIR}/dict"
        COMMENT "NUSPELL DICT COPIED")
#ripgrep
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:UniComm>/ripgrep"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${RIPGREP_FILES} "$<TARGET_FILE_DIR:UniComm>/ripgrep"
        COMMENT "RIPGREP COPIED"
        VERBATIM)
#tesseract
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${Tesseract_Lang}"
        "${CMAKE_BINARY_DIR}"
        COMMENT "TESSERACT LANG COPIED")
