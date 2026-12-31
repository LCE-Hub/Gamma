set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR AMD64)
find_program(GAMMA_CLANG_CL NAMES clang-cl REQUIRED)
find_program(GAMMA_LLD_LINK NAMES lld-link REQUIRED)
find_program(GAMMA_LLVM_LIB NAMES llvm-lib REQUIRED)
find_program(GAMMA_LLVM_RC NAMES llvm-rc REQUIRED)
find_program(GAMMA_LLVM_ML NAMES llvm-ml REQUIRED)
set(CMAKE_C_COMPILER "${GAMMA_CLANG_CL}")
set(CMAKE_CXX_COMPILER "${GAMMA_CLANG_CL}")
set(CMAKE_RC_COMPILER "${GAMMA_LLVM_RC}")
set(CMAKE_ASM_MASM_COMPILER "${GAMMA_LLVM_ML}")
set(CMAKE_AR "${GAMMA_LLVM_LIB}")
set(CMAKE_LINKER "${GAMMA_LLD_LINK}")
set(CMAKE_CROSSCOMPILING TRUE)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded" CACHE STRING "" FORCE)
set(CMAKE_C_LINK_EXECUTABLE "<CMAKE_LINKER> <LINK_FLAGS> <OBJECTS> -out:<TARGET> <LINK_LIBRARIES>")
set(CMAKE_CXX_LINK_EXECUTABLE "<CMAKE_LINKER> <LINK_FLAGS> <OBJECTS> -out:<TARGET> <LINK_LIBRARIES>")
add_compile_options(-fms-compatibility -fms-extensions)
add_compile_definitions(_WIN64 _AMD64_ WIN32_LEAN_AND_MEAN)
set(GAMMA_XWIN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.xwin/splat" CACHE PATH "xwin splat root")
if(EXISTS "${GAMMA_XWIN_ROOT}")
  include_directories(SYSTEM
    "${GAMMA_XWIN_ROOT}/crt/include"
    "${GAMMA_XWIN_ROOT}/sdk/include/ucrt"
    "${GAMMA_XWIN_ROOT}/sdk/include/um"
    "${GAMMA_XWIN_ROOT}/sdk/include/shared"
  )
  link_directories(
    "${GAMMA_XWIN_ROOT}/crt/lib/x86_64"
    "${GAMMA_XWIN_ROOT}/sdk/lib/um/x86_64"
    "${GAMMA_XWIN_ROOT}/sdk/lib/ucrt/x86_64"
  )
endif()
