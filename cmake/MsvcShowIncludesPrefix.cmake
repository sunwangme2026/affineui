# CMake detects MSVC's "/showIncludes" note by reading the compiler's output and
# storing the text in CMAKE_CXX_CL_SHOWINCLUDES_PREFIX; CMakeFiles/<ver>/
# CMakeCXXCompiler.cmake then copies it into CMAKE_CL_SHOWINCLUDES_PREFIX, which
# the generators write into ninja's `msvc_deps_prefix`. The detection decodes the
# compiler's bytes through the host code page, so a localized Visual Studio
# yields mojibake: ninja strips a prefix that no compiler line starts with,
# records **zero** header dependencies for every object, and editing a header
# stops rebuilding the translation units that include it. That is not just a slow
# incremental build — a stale object compiled against an older struct layout
# crashes the first time it reads a new field.
#
# This module asks the compiler for the note once, reads the bytes it actually
# printed, and rewrites the prefix variables with that exact text, so ninja is
# told to strip what the compiler really emits. An unrecognized note leaves
# CMake's own detection alone (English round-trips as ASCII and already works).
#
# Included after project() because it needs CMAKE_CXX_COMPILER.

function(affineui_detect_showincludes_prefix)
    if(NOT MSVC OR NOT WIN32)
        return()
    endif()

    set(_dir "${CMAKE_BINARY_DIR}/CMakeFiles/showincludes_prefix")
    set(_src "${_dir}/probe.cpp")
    set(_obj "${_dir}/probe.obj")
    set(_out "${_dir}/probe.txt")

    file(MAKE_DIRECTORY "${_dir}")
    file(WRITE "${_src}" "#include <stddef.h>\nint affineui_showincludes_probe = 0;\n")

    execute_process(
        COMMAND "${CMAKE_CXX_COMPILER}" /nologo /showIncludes /c "${_src}" "/Fo${_obj}"
        OUTPUT_FILE "${_out}"
        ERROR_QUIET
        RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0 OR NOT EXISTS "${_out}")
        return()
    endif()

    # Raw bytes as hex, so the comparison never goes through a code page.
    file(READ "${_out}" _hex HEX)

    # What cl.exe prints before the included path, trailing separator spaces
    # included (ninja treats the rest of the line as the dependency path).
    set(_notes
        "Note: including file: "
        "注意: 包含文件:  "
        "メモ: インクルード ファイル: "
        "Hinweis: Einlesen der Datei: "
        "Remarque : inclusion du fichier : "
        "Nota: incluyendo el archivo: "
    )

    foreach(_note IN LISTS _notes)
        string(HEX "${_note}" _note_hex)
        string(FIND "${_hex}" "${_note_hex}" _pos)
        if(_pos GREATER -1)
            # Parent scope, not cache: CMakeCXXCompiler.cmake set these in the
            # top-level scope during project(), and the generator reads the
            # variable from there.
            set(CMAKE_CL_SHOWINCLUDES_PREFIX "${_note}" PARENT_SCOPE)
            set(CMAKE_C_CL_SHOWINCLUDES_PREFIX "${_note}" PARENT_SCOPE)
            set(CMAKE_CXX_CL_SHOWINCLUDES_PREFIX "${_note}" PARENT_SCOPE)
            message(STATUS "AffineUI: MSVC include-note prefix detected")
            return()
        endif()
    endforeach()

    message(STATUS
        "AffineUI: MSVC include-note prefix not recognized, so ninja may miss "
        "header dependencies. Add the text cl.exe prints before an included path "
        "to cmake/MsvcShowIncludesPrefix.cmake (probe output: ${_out}).")
endfunction()

affineui_detect_showincludes_prefix()
