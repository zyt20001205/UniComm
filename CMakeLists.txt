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

find_package(ghostty-vt 1.1 CONFIG REQUIRED)
find_package(hidapi 0.16 CONFIG REQUIRED)
find_package(ICU REQUIRED COMPONENTS i18n uc)
find_package(KDDockWidgets-qt6 CONFIG REQUIRED)
find_package(Nuspell CONFIG REQUIRED)
find_package(OpenCV 5 CONFIG REQUIRED COMPONENTS core dnn features geometry imgproc objdetect)
find_package(OpenSSL 3 REQUIRED COMPONENTS Crypto)
find_package(PkgConfig REQUIRED)
find_package(Qt6Keychain CONFIG REQUIRED)
pkg_check_modules(AVUTIL REQUIRED IMPORTED_TARGET libavutil)
pkg_check_modules(LUA REQUIRED IMPORTED_TARGET lua5.5)
find_package(yaml-cpp CONFIG REQUIRED)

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
        qml/style/AnimationStyle.qml
        qml/style/CompletionKindStyle.qml
        qml/style/DiffStyle.qml
        qml/style/FontStyle.qml
        qml/style/GitStyle.qml
        qml/style/SymbolKindStyle.qml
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

qt_add_resources(UniComm "web_resources"
        PREFIX "/web"
        BASE "resources/web"
        FILES
        "resources/web/bridge.js"
        "resources/web/markup.html"
        "resources/web/preview.html"
)

set(UNICOMM_INCLUDE "${CMAKE_SOURCE_DIR}/include")
set(THEME_DIR "${CMAKE_SOURCE_DIR}/resources/theme")

#3rd alphabetical order
include(cmake/FetchResources.cmake)

block()
    set(CMAKE_AUTOMOC OFF)
    set(CMAKE_AUTOUIC OFF)
    set(CMAKE_AUTORCC OFF)
    set(CMAKE_POLICY_VERSION_MINIMUM 3.10)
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

set(NODE_MODULES_DIR "${CMAKE_SOURCE_DIR}/3rd/npm/node_modules")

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
set_target_properties(lexilla PROPERTIES PREFIX "" AUTOMOC OFF AUTOUIC OFF AUTORCC OFF CXX_STANDARD 20)

find_file(LUA_DLL NAMES lua55.dll HINTS "${LUA_PREFIX}/bin" REQUIRED)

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
        ${UNICOMM_INCLUDE}/document/assistant
        ${UNICOMM_INCLUDE}/document/module
        ${UNICOMM_INCLUDE}/document/module/scintilla
        ${UNICOMM_INCLUDE}/mainWindow
        ${UNICOMM_INCLUDE}/port
        ${UNICOMM_INCLUDE}/quick
        ${UNICOMM_INCLUDE}/runtime
        ${UNICOMM_INCLUDE}/service
        ${UNICOMM_INCLUDE}/service/git
        ${UNICOMM_INCLUDE}/setting
        ${UNICOMM_INCLUDE}/terminal
        ${UNICOMM_INCLUDE}/terminal/module
        ${UNICOMM_INCLUDE}/types
        ${CMAKE_CURRENT_SOURCE_DIR}/3rd/cmark-gfm/src
        ${CMAKE_CURRENT_SOURCE_DIR}/3rd/cmark-gfm/extensions
        ${CMAKE_CURRENT_BINARY_DIR}/3rd/cmark-gfm/src
        ${DRMINGW_INCLUDE}
        ${SOL2_INCLUDE}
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
        ghostty-vt::ghostty-vt
        hidapi::hidapi
        ICU::uc
        KDAB::kddockwidgets
        lexilla
        PkgConfig::AVUTIL
        PkgConfig::LUA
        Nuspell::nuspell
        opencv_core
        opencv_dnn
        opencv_features
        opencv_geometry
        opencv_imgproc
        opencv_objdetect
        Qt6Keychain::Qt6Keychain
        ScintillaEdit
        simpleble::simpleble
        "${WEBVIEW2_DLL}"
        yaml-cpp::yaml-cpp
        cfgmgr32
        hid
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
        "$<TARGET_FILE:ghostty-vt::ghostty-vt>"
        "$<TARGET_FILE:hidapi::winapi>"
        ${ICU_DLLS}
        "${KDDW_DLL}"
        "${LUA_DLL}"
        ${NUSPELL_DLL}
        "$<TARGET_FILE:opencv_core>"
        "$<TARGET_FILE:opencv_dnn>"
        "$<TARGET_FILE:opencv_features>"
        "$<TARGET_FILE:opencv_geometry>"
        "$<TARGET_FILE:opencv_imgproc>"
        "$<TARGET_FILE:opencv_objdetect>"
        "${QTKEYCHAIN_DLL}"
        "${WEBVIEW2_DLL}"
        "$<TARGET_FILE:yaml-cpp::yaml-cpp>"
)

install(TARGETS UniComm ScintillaEdit lexilla
        RUNTIME DESTINATION "."
)

# Runtime
install(FILES ${UNICOMM_RUNTIME_DLLS} DESTINATION "." COMPONENT Runtime)
install(FILES "${CMAKE_SOURCE_DIR}/resources/config/qt.conf" DESTINATION "." COMPONENT Runtime)
install(CODE "
    set(windeployqt \"$<TARGET_FILE:Qt6::windeployqt>\")
    set(qtpaths \"$<TARGET_FILE:Qt6::qtpaths>\")
    set(qmlDir \"${CMAKE_SOURCE_DIR}/qml\")
    set(ucrtBin \"$<TARGET_FILE_DIR:Qt6::Core>\")
    set(runtimeFiles \"${UNICOMM_RUNTIME_DLLS}\")
    set(CMAKE_GET_RUNTIME_DEPENDENCIES_COMMAND \"${CMAKE_OBJDUMP}\")
    include(\"${CMAKE_SOURCE_DIR}/cmake/DeployRuntime.cmake\")
" COMPONENT Runtime)

# Resources
install(DIRECTORY "${THEME_DIR}/" DESTINATION "theme" COMPONENT Resources)
install(FILES
        "${NODE_MODULES_DIR}/mermaid/dist/mermaid.min.js"
        "${NODE_MODULES_DIR}/@highlightjs/cdn-assets/highlight.min.js"
        DESTINATION "web" COMPONENT Resources)
install(FILES "${NODE_MODULES_DIR}/@highlightjs/cdn-assets/styles/github.min.css"
        DESTINATION "web" RENAME "highlight-light.min.css" COMPONENT Resources)
install(FILES "${NODE_MODULES_DIR}/@highlightjs/cdn-assets/styles/github-dark.min.css"
        DESTINATION "web" RENAME "highlight-dark.min.css" COMPONENT Resources)
install(DIRECTORY "${LUALS_DIR}/" DESTINATION "lua-language-server" COMPONENT Resources PATTERN ".git" EXCLUDE)
install(CODE [[
    file(REMOVE_RECURSE
        "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lua-language-server/meta/3rd/UniComm"
    )
]] COMPONENT Resources)
install(DIRECTORY "${CMAKE_SOURCE_DIR}/resources/meta/" DESTINATION "lua-language-server/meta" COMPONENT Resources)
include(cmake/DeployLangservers.cmake)
include(cmake/DeployDictionary.cmake)
install(FILES ${RIPGREP_FILES} DESTINATION "ripgrep" COMPONENT Resources)
install(FILES "${YOLO_DIR}/yolo26s.onnx" DESTINATION "yolo" COMPONENT Resources)
foreach(model IN ITEMS det rec)
    install(FILES "${PADDLEOCR_DIR}/${model}/inference.onnx" "${PADDLEOCR_DIR}/${model}/inference.yml"
            DESTINATION "paddleocr/${model}" COMPONENT Resources)
endforeach()

set_property(TARGET UniComm APPEND PROPERTY LINK_DEPENDS
        "${CMAKE_SOURCE_DIR}/cmake/DeployRuntime.cmake"
        "${CMAKE_SOURCE_DIR}/cmake/FetchResources.cmake")
add_custom_command(TARGET UniComm POST_BUILD
        COMMAND ${CMAKE_COMMAND} --install "${CMAKE_BINARY_DIR}" --config "$<CONFIG>"
        --component Runtime --prefix "$<TARGET_FILE_DIR:UniComm>"
        COMMAND ${CMAKE_COMMAND} --install "${CMAKE_BINARY_DIR}" --config "$<CONFIG>"
        --component Resources --prefix "$<TARGET_FILE_DIR:UniComm>"
        COMMENT "RUNTIME DEPENDENCIES AND RESOURCES COPIED"
        VERBATIM)
