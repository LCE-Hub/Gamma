function(gamma_configure_mod target)
  cmake_parse_arguments(GAMMA_MOD "" "GAME_SOURCE_DIR" "INCLUDE_DIRS" ${ARGN})
  if(NOT GAMMA_MOD_GAME_SOURCE_DIR)
    set(GAMMA_MOD_GAME_SOURCE_DIR "${GAMMA_GAME_SOURCE_DIR}")
  endif()
  if(NOT GAMMA_MOD_GAME_SOURCE_DIR)
    message(FATAL_ERROR "gamma_configure_mod requires GAME_SOURCE_DIR")
  endif()
  set_target_properties(${target} PROPERTIES
    PREFIX ""
    OUTPUT_NAME "Main" #neo: Main.dll
    WIN32_EXECUTABLE FALSE
  )
  target_include_directories(${target} PRIVATE
    "${GAMMA_SOURCE_DIR}/Public"
    "${GAMMA_SOURCE_DIR}"
    "${GAMMA_MOD_GAME_SOURCE_DIR}/Minecraft.Client"
    "${GAMMA_MOD_GAME_SOURCE_DIR}/Minecraft.World"
    "${GAMMA_MOD_GAME_SOURCE_DIR}/Minecraft.World/x64headers"
    "${GAMMA_MOD_GAME_SOURCE_DIR}/include"
    "${GAMMA_MOD_GAME_SOURCE_DIR}/Minecraft.Client/Windows64/Iggy/include"
    ${GAMMA_MOD_INCLUDE_DIRS}
  )
  target_compile_definitions(${target} PRIVATE
    _WIN64
    _AMD64_
    WIN32_LEAN_AND_MEAN
    _CRT_NON_CONFORMING_SWPRINTFS
    _CRT_SECURE_NO_WARNINGS
    _HAS_STD_BYTE=0
    _LARGE_WORLDS
    _DEBUG_MENUS_ENABLED
  )
  if(MSVC)
    target_compile_options(${target} PRIVATE /EHsc /GR /W0)
  else()
    target_compile_options(${target} PRIVATE -fms-compatibility -fms-extensions -w)
  endif()
endfunction()
function(gamma_add_mod name)
  cmake_parse_arguments(GAMMA_MOD "" "GAME_SOURCE_DIR;OUTPUT_DIR" "SOURCES;INCLUDE_DIRS;DATA_FILES" ${ARGN})
  add_library(${name} SHARED ${GAMMA_MOD_SOURCES})
  gamma_configure_mod(${name} GAME_SOURCE_DIR "${GAMMA_MOD_GAME_SOURCE_DIR}" INCLUDE_DIRS ${GAMMA_MOD_INCLUDE_DIRS})
  if(GAMMA_MOD_OUTPUT_DIR)
    add_custom_command(TARGET ${name} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E make_directory "${GAMMA_MOD_OUTPUT_DIR}"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:${name}>" "${GAMMA_MOD_OUTPUT_DIR}/Main.dll"
    )
    foreach(_gamma_data_file IN LISTS GAMMA_MOD_DATA_FILES)
      set(_gamma_src "${_gamma_data_file}")
      if(NOT IS_ABSOLUTE "${_gamma_src}")
        set(_gamma_src "${CMAKE_CURRENT_SOURCE_DIR}/${_gamma_data_file}")
      endif()
      get_filename_component(_gamma_data_dir "${_gamma_data_file}" DIRECTORY)
      add_custom_command(TARGET ${name} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${GAMMA_MOD_OUTPUT_DIR}/${_gamma_data_dir}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_gamma_src}" "${GAMMA_MOD_OUTPUT_DIR}/${_gamma_data_file}"
      )
    endforeach()
  endif()
endfunction()
