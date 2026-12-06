# The test part of the PREV_INTENDED and PREV_GROW entries (cmake/prev.cmake, tests/README.md "The
# prev build") must name a test that compares with the prev build: one of the corpus passes and
# ted_ab (the runners judge those) or one registered with prev_register (the compile-only
# comparisons).  A mistyped name, or the name of a test that is left out, would be accepted by every
# runner and judged by none.
#   prev_check_entries(ENTRIES REGISTERED [LIST])   FATAL_ERROR naming the entry and LIST (the
#                                                   name of the list, default PREV_INTENDED)
#   prev_check_grow(ENTRIES NOTLARGER)   the PREV_GROW entries: only with PREV_NOTLARGER on, each
#                              TEST:NAME, not ON, no library file and not ted_ab (they name an
#                              executable); FATAL_ERROR naming the entry (the runners check the
#                              rest, lib/previntended)
# Run as a script for the test with broken input (cmake/prev-check-entries-test.cmake).
function(prev_check_entries entries registered)
	set(list PREV_INTENDED)
	if(ARGC GREATER 2)
		set(list ${ARGV2})
	endif()
	set(builtin corpus corpus_runerr corpus_req corpus_serial corpus_serial_runerr ted_ab)
	foreach(e IN LISTS entries)
		if(e MATCHES "^([^:]+):")
			set(t ${CMAKE_MATCH_1})
			if(NOT t IN_LIST builtin AND NOT t IN_LIST registered)
				message(FATAL_ERROR "${list} entry \"${e}\": no test \"${t}\" compares with the prev build "
					"(the corpus passes, ted_ab and the comparisons made with prev_register: cmake/prev.cmake)")
			endif()
		endif()
	endforeach()
endfunction()
function(prev_check_grow entries notlarger)
	if(entries AND NOT notlarger)
		message(FATAL_ERROR "PREV_GROW=${entries}: needs PREV_NOTLARGER=ON")
	endif()
	foreach(e IN LISTS entries)
		if(NOT e MATCHES "^[^:]+:[^:]+$" OR e MATCHES "^ted_ab:")
			message(FATAL_ERROR "PREV_GROW entry \"${e}\": not TEST:NAME of a test that compares "
				"executables (no ON, no library file, no ted_ab entry)")
		endif()
	endforeach()
endfunction()
