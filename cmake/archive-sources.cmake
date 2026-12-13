# archive-sources.cmake - the sources in git that come from the Aminet
# archive amibl2src.lha (archive/README.md) must be its files, unchanged:
# every file of archive/sources/DIR equal to the file of the same name in
# the unpacked archive (archive/aminet/amibl2src/, cmake/fetch-originals.cmake)
#   sources/ted-1.1/        bb2src/tedt/   (bb2src.zip)
#   sources/blitz2-1.95/    bb2src/        (bb2src.zip)
#   sources/dhandler-2.10/  bblibsrc/      (bblibsrc.lha)
#
#   include(): archive_sources_check(SOURCES AMINET) - SOURCES the directory
#     with the three directories, AMINET the unpacked archive; a difference
#     is a fatal error naming the file
#   cmake [-DSOURCES=DIR] [-DAMINET=DIR] -P archive-sources.cmake - the same
#     (default the repository's archive/sources and archive/aminet/amibl2src);
#     exit 77 (skipped) when AMINET is not there (not fetched)
function(archive_sources_check sources aminet)
	foreach(pair "ted-1.1|bb2src/tedt/" "blitz2-1.95|bb2src/" "dhandler-2.10|bblibsrc/")
		string(REPLACE "|" ";" pair "${pair}")
		list(GET pair 0 dir)
		list(GET pair 1 sub)
		file(GLOB names RELATIVE ${sources}/${dir} ${sources}/${dir}/*)
		if(NOT names)
			message(FATAL_ERROR "${sources}/${dir}: no files")
		endif()
		foreach(f IN LISTS names)
			execute_process(COMMAND ${CMAKE_COMMAND} -E compare_files
				${sources}/${dir}/${f} ${aminet}/${sub}${f} RESULT_VARIABLE diff)
			if(diff)
				message(FATAL_ERROR "archive/sources/${dir}/${f} differs from the Aminet archive (${sub}${f})")
			endif()
		endforeach()
		message(STATUS "archive/sources/${dir}: equal to amibl2src.lha ${sub}")
	endforeach()
endfunction()

if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
	get_filename_component(_root ${CMAKE_CURRENT_LIST_DIR}/.. ABSOLUTE)
	if(NOT SOURCES)
		set(SOURCES ${_root}/archive/sources)
	endif()
	if(NOT AMINET)
		set(AMINET ${_root}/archive/aminet/amibl2src)
	endif()
	if(NOT IS_DIRECTORY ${AMINET}/bb2src OR NOT IS_DIRECTORY ${AMINET}/bblibsrc)
		message(STATUS "skipped: ${AMINET} not fetched (cmake/fetch-originals.cmake)")
		cmake_language(EXIT 77)
	endif()
	archive_sources_check(${SOURCES} ${AMINET})
endif()
