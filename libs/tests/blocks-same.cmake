# The block cases of two expected data files are the same (#1036): every
# "BLOCK:N QUALIFIER<TAB>COUNT HASH first=KEY" of FILE with QUALIFIER
# (e.g. "[fixed #1036]") equals the one of REF with REF_QUALIFIER (e.g.
# "[orig]"): the same blocks, counts, checksums and first keys.
#   cmake -DFILE=libtest_bb2mullib.txt "-DQUALIFIER=[fixed #1036]"
#         -DREF=libtest_lmullib.txt "-DREF_QUALIFIER=[orig]" -P blocks-same.cmake
foreach(v FILE QUALIFIER REF REF_QUALIFIER)
	if(NOT DEFINED ${v})
		message(FATAL_ERROR "blocks-same: -D${v}=... missing")
	endif()
endforeach()

# the block cases of F with qualifier Q, the qualifier taken out, into OUT
function(blocks f q out)
	file(STRINGS ${f} lines REGEX "^BLOCK:[0-9]+ ")
	string(REPLACE "[" "\\[" qre "${q}")
	string(REPLACE "]" "\\]" qre "${qre}")
	string(REPLACE "#" "\\#" qre "${qre}")
	set(r)
	foreach(l IN LISTS lines)
		if(l MATCHES "^(BLOCK:[0-9]+) ${qre}\t(.+)$")
			list(APPEND r "${CMAKE_MATCH_1}\t${CMAKE_MATCH_2}")
		endif()
	endforeach()
	set(${out} "${r}" PARENT_SCOPE)
endfunction()

blocks(${FILE} "${QUALIFIER}" mine)
blocks(${REF} "${REF_QUALIFIER}" ref)
list(LENGTH mine n)
list(LENGTH ref m)
if(n EQUAL 0)
	message(FATAL_ERROR "blocks-same: ${FILE} has no block case ${QUALIFIER}")
endif()
if(NOT n EQUAL m)
	message(FATAL_ERROR "blocks-same: ${FILE} has ${n} block cases ${QUALIFIER}, "
		"${REF} ${m} ${REF_QUALIFIER}")
endif()
foreach(a b IN ZIP_LISTS mine ref)
	if(NOT a STREQUAL b)
		message(FATAL_ERROR "blocks-same: ${FILE} ${QUALIFIER}: ${a}\n"
			"  differs from ${REF} ${REF_QUALIFIER}: ${b}")
	endif()
endforeach()
message(STATUS "blocks-same: the ${n} block cases of ${FILE} are those of ${REF} ${REF_QUALIFIER}")
