# Apply the HarmonyOS lifecycle changes only to private build copies of SDL.
# Keep both the download cache and other platforms unchanged.
find_package(Git REQUIRED)
get_target_property(sdl_root SDL3-shared SOURCE_DIR)
set(overlay "${CMAKE_CURRENT_BINARY_DIR}/shin-sdl")
set(exit_patch "${CMAKE_CURRENT_LIST_DIR}/sdl-exit.patch")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${exit_patch}")
foreach(unit IN ITEMS video/openharmony/SDL_openharmonywindow.c
                      core/openharmony/SDL_openharmony.c
                      main/openharmony/SDL_sysmain_runapp.c)
  set(original "${sdl_root}/src/${unit}")
  set(local_copy "${overlay}/${unit}")
  get_filename_component(source_dir "${original}" DIRECTORY)
  configure_file("${original}" "${local_copy}" COPYONLY)
  set_source_files_properties("${original}" TARGET_DIRECTORY SDL3-shared
                              PROPERTIES HEADER_FILE_ONLY TRUE)
  set_source_files_properties("${local_copy}" TARGET_DIRECTORY SDL3-shared
                              PROPERTIES INCLUDE_DIRECTORIES "${source_dir}")
  target_sources(SDL3-shared PRIVATE "${local_copy}")
endforeach()
execute_process(COMMAND "${GIT_EXECUTABLE}" apply --no-index --verbose "${exit_patch}"
                WORKING_DIRECTORY "${overlay}" COMMAND_ERROR_IS_FATAL ANY)
