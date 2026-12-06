# prev_check_entries and prev_check_grow with broken input: -DENTRIES=... -DREGISTERED=...
# [-DGROW=ON: the entries are PREV_GROW's, -DNOTLARGER=ON|OFF] -P; the message names the entry (the test passes on
# FATAL_ERROR with it, PASS_REGULAR_EXPRESSION)
include(${CMAKE_CURRENT_LIST_DIR}/prev-check-entries.cmake)
if(GROW)
	prev_check_grow("${ENTRIES}" "${NOTLARGER}")
	prev_check_entries("${ENTRIES}" "${REGISTERED}" PREV_GROW)
else()
	prev_check_entries("${ENTRIES}" "${REGISTERED}")
endif()
message(STATUS "prev-check-entries: all entries name a registered test")
