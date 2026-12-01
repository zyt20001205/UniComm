find_package(Python3 REQUIRED COMPONENTS Interpreter)

# WidgetGen reads its templates, scripts and interface relative to qt/ScintillaEdit.
set(widget_dir "${CMAKE_CURRENT_BINARY_DIR}/qt/ScintillaEdit")
set(generator_inputs
        qt/ScintillaEdit/ScintillaEdit.cpp.template
        qt/ScintillaEdit/ScintillaEdit.h.template
        include/Scintilla.iface
        scripts/Face.py
        scripts/FileGenerator.py
)
foreach (input IN LISTS generator_inputs)
    configure_file("${input}" "${input}" COPYONLY)
endforeach ()

add_custom_command(
        OUTPUT "${widget_dir}/ScintillaEdit.cpp" "${widget_dir}/ScintillaEdit.h"
        COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/qt/ScintillaEdit/WidgetGen.py"
        WORKING_DIRECTORY "${widget_dir}"
        DEPENDS qt/ScintillaEdit/WidgetGen.py ${generator_inputs}
        VERBATIM
)

file(GLOB core_sources CONFIGURE_DEPENDS src/*.cxx)
add_library(ScintillaEdit SHARED
        ${core_sources}
        "${widget_dir}/ScintillaEdit.cpp"
        qt/ScintillaEdit/ScintillaDocument.cpp
        qt/ScintillaEditBase/PlatQt.cpp
        qt/ScintillaEditBase/ScintillaEditBase.cpp
        qt/ScintillaEditBase/ScintillaQt.cpp
)
target_sources(ScintillaEdit PUBLIC FILE_SET HEADERS
        BASE_DIRS "${widget_dir}"
        FILES "${widget_dir}/ScintillaEdit.h"
)
target_include_directories(ScintillaEdit PUBLIC include src qt/ScintillaEdit qt/ScintillaEditBase)
target_compile_definitions(ScintillaEdit PRIVATE SCINTILLA_QT=1 MAKING_LIBRARY=1)
target_link_libraries(ScintillaEdit PUBLIC Qt6::Widgets PRIVATE Qt6::Core5Compat)
set_target_properties(ScintillaEdit PROPERTIES
        PREFIX ""
        OUTPUT_NAME ScintillaEdit5
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
