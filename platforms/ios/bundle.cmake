set(ios_dir "${CMAKE_CURRENT_LIST_DIR}")
target_sources(shin_portable PRIVATE "${ios_dir}/ios_entry.cpp")
target_compile_definitions(shin_portable PRIVATE SHIN_IOS SHIN_MOBILE SHIN_GLES SHIN_HOST_VERSION="0.3.39")
set_target_properties(shin_portable PROPERTIES
 XCODE_GENERATE_SCHEME TRUE
 MACOSX_BUNDLE_INFO_PLIST "${ios_dir}/Info.plist.in"
 XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.lilmik.shinrebuild"
 XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
 XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Automatic"
 XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${SHIN_IOS_TEAM}"
 XCODE_ATTRIBUTE_ENABLE_USER_SCRIPT_SANDBOXING "NO")
add_custom_command(TARGET shin_portable POST_BUILD
 COMMAND /bin/bash "${ios_dir}/resources.sh" "${PROJECT_SOURCE_DIR}" "${CMAKE_BINARY_DIR}"
 VERBATIM)

# Adapt the pinned SDL2 UIKit backend in the build tree only. SDL2 normally
# schedules SDL_main at application launch, before a window scene is available.
set(uikit "${sdl2_SOURCE_DIR}/src/video/uikit")
get_target_property(sdl_sources SDL2-static SOURCES)
foreach(unit SDL_uikitappdelegate SDL_uikitwindow SDL_uikitmodes SDL_uikitvideo)
 set(original "${uikit}/${unit}.m")
 set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${original}")
 file(READ "${original}" code)
 if(unit STREQUAL "SDL_uikitappdelegate")
  string(REPLACE "#ifdef SDL_IPHONE_LAUNCHSCREEN" "#if 0 // SHIN uses the system launch screen" code "${code}")
  string(REPLACE "[self performSelector:@selector(postFinishLaunch) withObject:nil afterDelay:0.0];" "" code "${code}")
  file(READ "${ios_dir}/scene.inc" scene)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ios_dir}/scene.inc")
  string(APPEND code "\n${scene}")
 elseif(unit STREQUAL "SDL_uikitmodes")
  # Only the scene owns a game display. Transient iPad screens must never
  # enter SDL's global display list or its legacy disconnect handler.
  string(REPLACE "for (UIScreen *uiscreen in [UIScreen screens]) {"
   "extern UIWindowScene *ShinScene(void);\n        { UIScreen *uiscreen = ShinScene().screen;" code "${code}")
  string(REPLACE "[SDL_DisplayWatch start];" "" code "${code}")
  string(REPLACE "[SDL_DisplayWatch stop];" "" code "${code}")
 elseif(unit STREQUAL "SDL_uikitvideo")
  string(REPLACE "CGRect frame = screen.bounds;" "extern UIWindowScene *ShinScene(void);\n    CGRect frame = ShinScene().coordinateSpace.bounds;" code "${code}")
  string(REPLACE "frame = data.uiwindow.bounds;" "return data.uiwindow.bounds;" code "${code}")
 else()
  string(REPLACE "scale = windata.uiwindow.screen.nativeScale;" "scale = view.contentScaleFactor;" code "${code}")
  string(REPLACE "uiwindow = [[SDL_uikitwindow alloc] initWithFrame:data.uiscreen.bounds];"
   "extern UIWindowScene *ShinScene(void);\n        uiwindow = [[SDL_uikitwindow alloc] initWithWindowScene:ShinScene()];" code "${code}")
 endif()
 set(generated "${CMAKE_CURRENT_BINARY_DIR}/${unit}.m")
 file(CONFIGURE OUTPUT "${generated}" CONTENT "// Modified by SHIN for UIWindowScene support.\n@code@" @ONLY)
 list(TRANSFORM sdl_sources REPLACE "^.*/${unit}\\.m$" "${generated}")
 set_source_files_properties("${generated}" TARGET_DIRECTORY SDL2-static PROPERTIES INCLUDE_DIRECTORIES "${uikit}")
endforeach()
set_property(TARGET SDL2-static PROPERTY SOURCES "${sdl_sources}")
