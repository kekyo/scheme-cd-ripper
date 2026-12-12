cmake_minimum_required(VERSION 3.16)
project(cd_ripper LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CDRIP_VERSION_VALUE "$ENV{CDRIP_PACKAGE_VERSION}")
set(CDRIP_COMMIT_VALUE "$ENV{CDRIP_PACKAGE_COMMIT}")

if(CDRIP_VERSION_VALUE STREQUAL "")
    find_program(SCREW_UP_EXE screw-up)
    if(NOT SCREW_UP_EXE)
        message(FATAL_ERROR "screw-up not found; install it or set CDRIP_PACKAGE_VERSION in the environment.")
    endif()

    execute_process(
        COMMAND /bin/bash -lc "set -euo pipefail; printf '%s\n' '{version}' | \"${SCREW_UP_EXE}\" -f format | head -n 1"
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE CDRIP_VERSION_VALUE
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
endif()

if(CDRIP_COMMIT_VALUE STREQUAL "")
    set(CDRIP_COMMIT_VALUE "unknown")
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(CDIO REQUIRED libcdio_paranoia)
pkg_check_modules(CDDB REQUIRED libcddb)
# pkg-config name is lowercase 'flac++'
pkg_check_modules(FLACPP REQUIRED flac++)
pkg_check_modules(GIO REQUIRED gio-2.0)
pkg_check_modules(SOUP REQUIRED libsoup-3.0)
pkg_check_modules(JSONGLIB REQUIRED json-glib-1.0)
pkg_check_modules(PNG REQUIRED libpng)
pkg_check_modules(JPEG REQUIRED libjpeg)
pkg_check_modules(LCMS2 REQUIRED lcms2)
pkg_check_modules(EBUR128 REQUIRED libebur128)
include(cmake/BundledChafa.cmake)
set(CMAKE_BUILD_RPATH_USE_ORIGIN ON)

set(VERSION_HEADER ${CMAKE_BINARY_DIR}/generated/version.h)
get_filename_component(VERSION_DIR ${VERSION_HEADER} DIRECTORY)

file(MAKE_DIRECTORY ${VERSION_DIR})
configure_file(${CMAKE_SOURCE_DIR}/version.h.in ${VERSION_HEADER} @ONLY)

add_custom_target(version_header ALL
    DEPENDS ${VERSION_HEADER}
)

set(COMMON_INCLUDES
    ${CDIO_INCLUDE_DIRS}
    ${CDDB_INCLUDE_DIRS}
    ${FLACPP_INCLUDE_DIRS}
    ${GIO_INCLUDE_DIRS}
    ${SOUP_INCLUDE_DIRS}
    ${JSONGLIB_INCLUDE_DIRS}
    ${PNG_INCLUDE_DIRS}
    ${JPEG_INCLUDE_DIRS}
    ${LCMS2_INCLUDE_DIRS}
    ${EBUR128_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${VERSION_DIR}
)

set(COMMON_LIB_DIRS
    ${CDIO_LIBRARY_DIRS}
    ${CDDB_LIBRARY_DIRS}
    ${FLACPP_LIBRARY_DIRS}
    ${GIO_LIBRARY_DIRS}
    ${SOUP_LIBRARY_DIRS}
    ${JSONGLIB_LIBRARY_DIRS}
    ${PNG_LIBRARY_DIRS}
    ${JPEG_LIBRARY_DIRS}
    ${LCMS2_LIBRARY_DIRS}
    ${EBUR128_LIBRARY_DIRS}
)

set(COMMON_LIBS
    ${CDIO_LIBRARIES}
    ${CDDB_LIBRARIES}
    ${FLACPP_LIBRARIES}
    ${GIO_LIBRARIES}
    ${SOUP_LIBRARIES}
    ${JSONGLIB_LIBRARIES}
    ${PNG_LIBRARIES}
    ${JPEG_LIBRARIES}
    ${LCMS2_LIBRARIES}
    ${EBUR128_LIBRARIES}
)

set(COMMON_CFLAGS
    ${CDIO_CFLAGS_OTHER}
    ${CDDB_CFLAGS_OTHER}
    ${FLACPP_CFLAGS_OTHER}
    ${GIO_CFLAGS_OTHER}
    ${SOUP_CFLAGS_OTHER}
    ${JSONGLIB_CFLAGS_OTHER}
    ${PNG_CFLAGS_OTHER}
    ${JPEG_CFLAGS_OTHER}
    ${LCMS2_CFLAGS_OTHER}
    ${EBUR128_CFLAGS_OTHER}
    -Wall
    -Wextra
    -pedantic
)

set(CDRIP_SOURCES
    src/cdrip/album_extractor.cpp
    src/cdrip/config.cpp
    src/cdrip/device_settings.cpp
    src/cdrip/pcm_reader.cpp
    src/cdrip/offset_measurement.cpp
    src/cdrip/cddb_entries.cpp
    src/cdrip/flac_metadata.cpp
    src/cdrip/drives.cpp
    src/cdrip/drive_handle.cpp
    src/cdrip/drive_backend.cpp
    src/cdrip/disc_toc.cpp
    src/cdrip/rip.cpp
    src/cdrip/accuraterip.cpp
    src/cdrip/error.cpp
    src/cdrip/cover_art.cpp
    src/cdrip/replaygain.cpp
    src/cdrip/playlist.cpp
    src/cdrip/track_tags.cpp
    src/cdrip/timestamp.cpp
)

add_library(cdrip_static STATIC ${CDRIP_SOURCES})
set_target_properties(cdrip_static PROPERTIES OUTPUT_NAME cdrip)
target_include_directories(cdrip_static PUBLIC ${COMMON_INCLUDES})
target_link_directories(cdrip_static PRIVATE ${COMMON_LIB_DIRS})
target_compile_options(cdrip_static PRIVATE ${COMMON_CFLAGS})
target_link_libraries(cdrip_static PUBLIC ${COMMON_LIBS})
add_dependencies(cdrip_static version_header)

add_library(cdrip SHARED ${CDRIP_SOURCES})
set_target_properties(cdrip PROPERTIES OUTPUT_NAME cdrip)
target_include_directories(cdrip PUBLIC ${COMMON_INCLUDES})
target_link_directories(cdrip PRIVATE ${COMMON_LIB_DIRS})
target_compile_options(cdrip PRIVATE ${COMMON_CFLAGS})
target_link_libraries(cdrip PUBLIC ${COMMON_LIBS})
add_dependencies(cdrip version_header)

add_library(cdrip_terminal STATIC src/terminal_input.cpp)
target_compile_options(cdrip_terminal PRIVATE -Wall -Wextra -pedantic)

add_executable(cdrip_app src/main.cpp)
set_target_properties(cdrip_app PROPERTIES OUTPUT_NAME cdrip INSTALL_RPATH "$ORIGIN/../lib/cdrip")
target_include_directories(cdrip_app PRIVATE ${COMMON_INCLUDES} ${VERSION_DIR})
target_link_directories(cdrip_app PRIVATE ${COMMON_LIB_DIRS})
target_compile_options(cdrip_app PRIVATE ${COMMON_CFLAGS})
target_link_libraries(cdrip_app PRIVATE cdrip_static cdrip_chafa cdrip_terminal)
add_dependencies(cdrip_app version_header)
install(TARGETS cdrip_app RUNTIME DESTINATION bin COMPONENT cli)

add_executable(cdrip_test_musicbrainz_recrawl_filter
    tests/test_musicbrainz_recrawl_filter.cpp
)
target_include_directories(cdrip_test_musicbrainz_recrawl_filter PRIVATE ${COMMON_INCLUDES})
target_link_directories(cdrip_test_musicbrainz_recrawl_filter PRIVATE ${COMMON_LIB_DIRS})
target_compile_options(cdrip_test_musicbrainz_recrawl_filter PRIVATE ${COMMON_CFLAGS})
target_link_libraries(cdrip_test_musicbrainz_recrawl_filter PRIVATE cdrip_static)
add_dependencies(cdrip_test_musicbrainz_recrawl_filter version_header)

add_executable(cdrip_test_metadata_lookup tests/test_metadata_lookup.cpp)
target_include_directories(cdrip_test_metadata_lookup PRIVATE ${COMMON_INCLUDES})
target_link_libraries(cdrip_test_metadata_lookup PRIVATE cdrip_static cdrip_chafa cdrip_terminal)
target_compile_options(cdrip_test_metadata_lookup PRIVATE ${COMMON_CFLAGS})
target_link_options(cdrip_test_metadata_lookup PRIVATE
    -Wl,--wrap=cddb_query,--wrap=cddb_query_next,--wrap=cddb_read
    -Wl,--wrap=soup_session_send_and_read,--wrap=soup_message_get_status)

add_executable(cdrip_test_requery_seed_tags
    tests/test_requery_seed_tags.cpp
)
target_include_directories(cdrip_test_requery_seed_tags PRIVATE ${COMMON_INCLUDES})
target_link_directories(cdrip_test_requery_seed_tags PRIVATE ${COMMON_LIB_DIRS})
target_compile_options(cdrip_test_requery_seed_tags PRIVATE ${COMMON_CFLAGS})
target_link_libraries(cdrip_test_requery_seed_tags PRIVATE cdrip_static)
add_dependencies(cdrip_test_requery_seed_tags version_header)

add_executable(cdrip_test_replaygain
    tests/test_replaygain.cpp
)
target_include_directories(cdrip_test_replaygain PRIVATE ${COMMON_INCLUDES})
target_link_directories(cdrip_test_replaygain PRIVATE ${COMMON_LIB_DIRS})
target_compile_options(cdrip_test_replaygain PRIVATE ${COMMON_CFLAGS})
target_link_libraries(cdrip_test_replaygain PRIVATE cdrip_static)
add_dependencies(cdrip_test_replaygain version_header)

add_executable(cdrip_test_playlist
    tests/test_playlist.cpp
)
target_include_directories(cdrip_test_playlist PRIVATE ${COMMON_INCLUDES})
target_link_directories(cdrip_test_playlist PRIVATE ${COMMON_LIB_DIRS})
target_compile_options(cdrip_test_playlist PRIVATE ${COMMON_CFLAGS})
target_link_libraries(cdrip_test_playlist PRIVATE cdrip_static)
add_dependencies(cdrip_test_playlist version_header)

add_executable(cdrip_test_activity_observer
    tests/test_activity_observer.cpp
)
target_include_directories(cdrip_test_activity_observer PRIVATE ${COMMON_INCLUDES})
target_link_directories(cdrip_test_activity_observer PRIVATE ${COMMON_LIB_DIRS})
target_compile_options(cdrip_test_activity_observer PRIVATE ${COMMON_CFLAGS})
target_link_libraries(cdrip_test_activity_observer PRIVATE cdrip_static)
add_dependencies(cdrip_test_activity_observer version_header)

add_executable(cdrip_test_discogs_title_search
    tests/test_discogs_title_search.cpp
)
target_include_directories(cdrip_test_discogs_title_search PRIVATE ${COMMON_INCLUDES})
target_link_directories(cdrip_test_discogs_title_search PRIVATE ${COMMON_LIB_DIRS})
target_compile_options(cdrip_test_discogs_title_search PRIVATE ${COMMON_CFLAGS})
target_link_libraries(cdrip_test_discogs_title_search PRIVATE cdrip_static)
add_dependencies(cdrip_test_discogs_title_search version_header)

add_executable(cdrip_test_cover_art_selection
    tests/test_cover_art_selection.cpp
)
target_include_directories(cdrip_test_cover_art_selection PRIVATE ${COMMON_INCLUDES} ${VERSION_DIR})
target_link_directories(cdrip_test_cover_art_selection PRIVATE ${COMMON_LIB_DIRS})
target_compile_options(cdrip_test_cover_art_selection PRIVATE ${COMMON_CFLAGS})
target_link_libraries(cdrip_test_cover_art_selection PRIVATE cdrip_static cdrip_chafa cdrip_terminal)
target_link_options(cdrip_test_cover_art_selection PRIVATE -Wl,--wrap=chafa_canvas_print -Wl,--wrap=read)
add_dependencies(cdrip_test_cover_art_selection version_header)

add_executable(cdrip_test_drive_backend
    tests/test_drive_backend.cpp
)
target_include_directories(cdrip_test_drive_backend PRIVATE ${COMMON_INCLUDES})
target_link_directories(cdrip_test_drive_backend PRIVATE ${COMMON_LIB_DIRS})
target_compile_options(cdrip_test_drive_backend PRIVATE ${COMMON_CFLAGS})
target_link_libraries(cdrip_test_drive_backend PRIVATE cdrip_static)
add_dependencies(cdrip_test_drive_backend version_header)

add_executable(cdrip_test_real_rip_tags
    tests/test_real_rip_tags.cpp
)
target_include_directories(cdrip_test_real_rip_tags PRIVATE ${COMMON_INCLUDES})
target_link_directories(cdrip_test_real_rip_tags PRIVATE ${COMMON_LIB_DIRS})
target_compile_options(cdrip_test_real_rip_tags PRIVATE ${COMMON_CFLAGS})
target_link_libraries(cdrip_test_real_rip_tags PRIVATE cdrip_static)
add_dependencies(cdrip_test_real_rip_tags version_header)

add_executable(cdrip_test_rip_progress_display
    tests/test_rip_progress_display.cpp
)
target_include_directories(cdrip_test_rip_progress_display PRIVATE ${COMMON_INCLUDES} ${VERSION_DIR})
target_link_directories(cdrip_test_rip_progress_display PRIVATE ${COMMON_LIB_DIRS})
target_compile_options(cdrip_test_rip_progress_display PRIVATE ${COMMON_CFLAGS})
target_link_libraries(cdrip_test_rip_progress_display PRIVATE cdrip_static cdrip_chafa cdrip_terminal)
add_dependencies(cdrip_test_rip_progress_display version_header)

add_executable(cdrip_test_accuraterip tests/test_accuraterip.cpp)
target_link_libraries(cdrip_test_accuraterip PRIVATE cdrip_static)
target_compile_options(cdrip_test_accuraterip PRIVATE ${COMMON_CFLAGS})

add_executable(cdrip_test_cli_config tests/test_cli_config.cpp)
target_include_directories(cdrip_test_cli_config PRIVATE ${COMMON_INCLUDES} ${VERSION_DIR})
target_link_libraries(cdrip_test_cli_config PRIVATE cdrip_static cdrip_chafa cdrip_terminal)
target_compile_options(cdrip_test_cli_config PRIVATE ${COMMON_CFLAGS})
