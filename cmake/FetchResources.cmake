set(DEPS_DIR "${CMAKE_SOURCE_DIR}/.deps")

# Debug and Release can configure concurrently against the same cache.
file(LOCK "${DEPS_DIR}/.lock" GUARD FILE)

function(fetch_resource url path sha256)
    file(DOWNLOAD "${url}" "${DEPS_DIR}/${path}"
            EXPECTED_HASH "SHA256=${sha256}"
            TLS_VERIFY ON
            INACTIVITY_TIMEOUT 60
            SHOW_PROGRESS)
endfunction()

function(fetch_archive url path sha256)
    set(directory "${DEPS_DIR}/${path}")
    set(stamp "${directory}.sha256")
    if(IS_DIRECTORY "${directory}" AND EXISTS "${stamp}")
        file(READ "${stamp}" extractedHash)
        if(extractedHash STREQUAL sha256)
            return()
        endif()
    endif()

    fetch_resource("${url}" "${path}.zip" "${sha256}")
    file(REMOVE "${stamp}")
    file(REMOVE_RECURSE "${directory}")
    file(ARCHIVE_EXTRACT INPUT "${directory}.zip" DESTINATION "${directory}")
    file(WRITE "${stamp}" "${sha256}")
endfunction()

set(LUALS_DIR "${DEPS_DIR}/lua-language-server")
fetch_archive("https://github.com/LuaLS/lua-language-server/releases/download/3.19.2/lua-language-server-3.19.2-win32-x64.zip"
        "lua-language-server"
        4a3dc851b3b31e7b75a23f645d1ba4a2137579a55f5fa4edbb17a3e2a6254044)

set(NODE_VERSION "26.8.1")
set(NODE_DIR "${DEPS_DIR}/nodejs/node-v${NODE_VERSION}-win-x64")
fetch_archive("https://nodejs.org/dist/v${NODE_VERSION}/node-v${NODE_VERSION}-win-x64.zip"
        "nodejs"
        57693d8e93d1b04e7b7de46aca53ecd63e97564e73de36a68428d7ff08d83587)

set(PADDLEOCR_DIR "${DEPS_DIR}/paddleocr")
block()
    set(det "https://huggingface.co/PaddlePaddle/PP-OCRv6_medium_det_onnx/resolve/61323801669c338b7891481ec7bac61ce31b576a")
    set(rec "https://huggingface.co/PaddlePaddle/PP-OCRv6_medium_rec_onnx/resolve/50c7eacafc52fa7bcf4194e8cd08e46f8558504b")
    fetch_resource("${det}/inference.onnx" "paddleocr/det/inference.onnx"
            eb13b44b25bb36f89528b68720af8a61d9cf381176107f465db1757b65d086e1)
    fetch_resource("${det}/inference.yml" "paddleocr/det/inference.yml"
            7298d5ead546584af2504d03355f881ac7a7bc0eb1e282d3e159277c1d0af871)
    fetch_resource("${rec}/inference.onnx" "paddleocr/rec/inference.onnx"
            9c09abf0957f7968c7586464b7397b84ad2387a0497a351af40e9acc71b673ba)
    fetch_resource("${rec}/inference.yml" "paddleocr/rec/inference.yml"
            991b700facf5b50a7de193468207d5f4255b538dde0d312ae3b7c7a9b6873129)
endblock()

set(YOLO_DIR "${DEPS_DIR}/yolo")
fetch_resource("https://huggingface.co/prithivMLmods/YOLO26-ONNX/resolve/c526dae7a5a5b4f1d79d704903b4406011da2716/yolo26s/yolo26s.onnx"
        "yolo/yolo26s.onnx"
        6a48834ea650c0fdc525a7b0be9d991d7d03596a56592b17ca270b216c9f84bc)
