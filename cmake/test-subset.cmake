# test-subset.cmake - the representative subset of a long emulator test
# group (the user's guideline "tests cover the code paths, not every
# combination": a coarse spread of the normal cases and the important
# special cases, chosen so that the code paths under test are covered;
# decision of 2026-12-05, round test-runtime, "Proposals 1-3, the guideline,
# the larger rework deferred").  A subset is a checked-in list of keys,
# one per line, '#' comments; the group has a cache option (default OFF)
# that restores its full set: TED_AB_FULL (tests/ted-ab).
#
# test_subset_keys(OUT FILE)
#   the keys of FILE; a key twice stops the configuration
# test_subset_check(WHAT FILE KEYS ALL)
#   every key of KEYS must be in ALL (a list of what exists), else the
#   configuration stops naming FILE and the key: a stale list would drop
#   its source from the test without anyone noticing
function(test_subset_keys out file)
	file(STRINGS ${file} lines)
	set(keys)
	foreach(l IN LISTS lines)
		string(STRIP "${l}" l)
		if(l AND NOT l MATCHES "^#")
			list(APPEND keys "${l}")
		endif()
	endforeach()
	set(unique ${keys})
	list(REMOVE_DUPLICATES unique)
	list(LENGTH keys n)
	list(LENGTH unique m)
	if(NOT n EQUAL m)
		message(FATAL_ERROR "${file}: a key is listed twice")
	endif()
	set(${out} "${keys}" PARENT_SCOPE)
endfunction()

function(test_subset_check what file keys all)
	foreach(k IN LISTS keys)
		if(NOT k IN_LIST all)
			message(FATAL_ERROR "${file}: ${k} is not ${what}")
		endif()
	endforeach()
endfunction()
