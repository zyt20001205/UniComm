block()
    set(nodeDir "${CMAKE_CURRENT_LIST_DIR}/../3rd/nodejs/node-v26.8.1-win-x64")
    cmake_path(GET NODE_MODULES_DIR PARENT_PATH npmDir)
    set(server "vscode-langservers-extracted")

    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${npmDir}/package.json" "${npmDir}/package-lock.json")
    execute_process(
            COMMAND "${nodeDir}/node.exe" "${nodeDir}/node_modules/npm/bin/npm-cli.js"
                    query "#${server}, #${server} *" --package-lock-only --offline --logs-max=0 --no-update-notifier
            WORKING_DIRECTORY "${npmDir}"
            OUTPUT_VARIABLE packages
            COMMAND_ERROR_IS_FATAL ANY)
    string(JSON count LENGTH "${packages}")
    if (count EQUAL 0)
        message(FATAL_ERROR "Missing ${server} in ${npmDir}/package-lock.json")
    endif ()

    install(PROGRAMS "${nodeDir}/node.exe" DESTINATION "nodejs" COMPONENT Resources)
    install(FILES "${nodeDir}/LICENSE" DESTINATION "nodejs" COMPONENT Resources)
    math(EXPR last "${count} - 1")
    foreach (index RANGE ${last})
        string(JSON location GET "${packages}" ${index} location)
        # The HTML server looks for TypeScript in node_modules next to the server package.
        string(REGEX REPLACE "^node_modules/(${server}(/.*)?)$" "\\1" destination "${location}")
        install(DIRECTORY "${npmDir}/${location}/" DESTINATION "langservers/${destination}"
                COMPONENT Resources MESSAGE_NEVER PATTERN "node_modules" EXCLUDE)
    endforeach ()

    # Keep the native compiler and its standard library declarations together.
    install(DIRECTORY "${NODE_MODULES_DIR}/@typescript/typescript-win32-x64/"
            DESTINATION "langservers/typescript" COMPONENT Resources MESSAGE_NEVER)

    set_property(TARGET UniComm APPEND PROPERTY LINK_DEPENDS
            "${CMAKE_CURRENT_LIST_FILE}" "${nodeDir}/node.exe" "${npmDir}/package-lock.json")
endblock()
