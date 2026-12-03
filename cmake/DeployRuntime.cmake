file(TO_CMAKE_PATH "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}" deployDir)
set(executables "${deployDir}/UniComm.exe" "${deployDir}/qmlls.exe")
# These optional SQL drivers need external database clients. UniComm uses SQLite.
execute_process(
        COMMAND "${windeployqt}" --force --qtpaths "${qtpaths}" --qmldir "${qmlDir}"
                --exclude-plugins qsqlibase,qsqlmysql,qsqlpsql --list relative ${executables}
        OUTPUT_VARIABLE qtFiles
        OUTPUT_STRIP_TRAILING_WHITESPACE
        COMMAND_ERROR_IS_FATAL ANY)

# Scan only plugins selected for this deployment.
string(REPLACE "\\" "/" qtFiles "${qtFiles}")
string(REPLACE "\n" ";" qtFiles "${qtFiles}")
set(plugins)
foreach (file IN LISTS qtFiles)
    if (file MATCHES "/.*[.]dll$")
        list(APPEND plugins "${deployDir}/${file}")
    endif ()
endforeach ()

set(libraries)
foreach (file IN LISTS runtimeFiles)
    cmake_path(GET file FILENAME name)
    list(APPEND libraries "${deployDir}/${name}")
endforeach ()

set(CMAKE_GET_RUNTIME_DEPENDENCIES_TOOL objdump)
if (POLICY CMP0207)
    cmake_policy(SET CMP0207 NEW)
endif ()
file(GET_RUNTIME_DEPENDENCIES
        EXECUTABLES ${executables}
        LIBRARIES ${libraries}
        MODULES ${plugins}
        DIRECTORIES "${deployDir}" "${ucrtBin}"
        PRE_EXCLUDE_REGEXES "^(api|ext)-ms-"
        POST_EXCLUDE_REGEXES [=[[/\\][Ss][Yy][Ss][Tt][Ee][Mm]32[/\\]]=]
        RESOLVED_DEPENDENCIES_VAR dependencies)
foreach (file IN LISTS dependencies)
    cmake_path(GET file PARENT_PATH directory)
    if (NOT directory STREQUAL deployDir)
        file(INSTALL "${file}" DESTINATION "${CMAKE_INSTALL_PREFIX}")
    endif ()
endforeach ()
