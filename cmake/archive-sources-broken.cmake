# ctest archive_sources_broken: the check of cmake/archive-sources.cmake on
# a copy of archive/sources/ with one byte of dhandler-2.10/dhandler.bb2
# changed (tools/bytepatch) must fail and name the file (with-workdir.cmake,
# WANT_FAIL; the test matches the message).
#   cmake -DROOT=REPO -DBYTEPATCH=PROGRAM -DWORK=DIR -P archive-sources-broken.cmake
set(aminet ${ROOT}/archive/aminet/amibl2src)
if(NOT IS_DIRECTORY ${aminet}/bb2src OR NOT IS_DIRECTORY ${aminet}/bblibsrc)
	message(STATUS "skipped: ${aminet} not fetched (cmake/fetch-originals.cmake)")
	cmake_language(EXIT 77)
endif()
file(MAKE_DIRECTORY ${WORK}/sources)
foreach(d ted-1.1 blitz2-1.95)
	file(COPY ${ROOT}/archive/sources/${d} DESTINATION ${WORK}/sources)
endforeach()
file(MAKE_DIRECTORY ${WORK}/sources/dhandler-2.10)
file(COPY ${ROOT}/archive/sources/dhandler-2.10/dhandler.bb2.xtra DESTINATION ${WORK}/sources/dhandler-2.10)
# the byte at 0x0A, "l" (6c) of the first line's "~.l", changed to "m"
execute_process(COMMAND ${BYTEPATCH} ${ROOT}/archive/sources/dhandler-2.10/dhandler.bb2
	${WORK}/sources/dhandler-2.10/dhandler.bb2 0x0A 6c 6d RESULT_VARIABLE rc)
if(rc)
	message(STATUS "bytepatch failed (${rc}): the test cannot change the byte")
	cmake_language(EXIT 1)
endif()
include(${ROOT}/cmake/archive-sources.cmake)
archive_sources_check(${WORK}/sources ${aminet})
