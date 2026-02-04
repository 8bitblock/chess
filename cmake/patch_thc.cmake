message(STATUS "Patching THC Chess library...")

set(FILES_TO_PATCH
    "${SOURCE_DIR}/src/ChessPosition.h"
    "${SOURCE_DIR}/src/ChessDefs.h"
)

foreach(FILE_PATH ${FILES_TO_PATCH})
    if(EXISTS "${FILE_PATH}")
        file(READ "${FILE_PATH}" FILE_CONTENT)
        if(NOT "${FILE_CONTENT}" MATCHES "#include <cstdint>")
            message(STATUS "Injecting <cstdint> into ${FILE_PATH}")
            file(WRITE "${FILE_PATH}" "#include <cstdint>\n${FILE_CONTENT}")
        else()
            message(STATUS "${FILE_PATH} already patched.")
        endif()
    else()
        message(WARNING "File not found for patching: ${FILE_PATH}")
    endif()
endforeach()
