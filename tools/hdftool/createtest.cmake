# ctest hdftool_create: hdftool create on files in WORK - a floppy image
# made from two host files and a directory and read back with info, list,
# cat and check; the same operations give the same bytes; the broken cases
# (files that need more blocks than the floppy has, an existing OUT, a
# missing host file, a file in a missing directory) refused with their
# message and exit 1, OUT not written.
#   cmake -DHDFTOOL=... -DWORK=... -P createtest.cmake
file(REMOVE_RECURSE ${WORK})
file(MAKE_DIRECTORY ${WORK})

# run hdftool ARGS; expect exit status RC and (if given) MATCH in stdout+stderr;
# stdout in OUT
function(run rc match)
	execute_process(COMMAND ${HDFTOOL} ${ARGN} RESULT_VARIABLE got OUTPUT_VARIABLE out ERROR_VARIABLE err)
	if(NOT got EQUAL rc)
		message(FATAL_ERROR "hdftool ${ARGN}: exit ${got}, not ${rc}\n${out}${err}")
	endif()
	if(match AND NOT "${out}${err}" MATCHES "${match}")
		message(FATAL_ERROR "hdftool ${ARGN}: no \"${match}\" in\n${out}${err}")
	endif()
	set(OUT "${out}" PARENT_SCOPE)
endfunction()

# the inputs: a short text and a file of 40000 bytes (82 data blocks, one
# extension block)
file(WRITE ${WORK}/one.txt "first file\n")
string(REPEAT "0123456789" 4000 big)
file(WRITE ${WORK}/two.bin "${big}")

set(ops --mkdir userlibs --put ReadMe ${WORK}/one.txt --put userlibs/two.bin ${WORK}/two.bin)
run(0 "volume BB2C, 1669 blocks free" create --volume BB2C --days 17878 ${WORK}/a.adf ${ops})
file(SIZE ${WORK}/a.adf size)
if(NOT size EQUAL 901120)
	message(FATAL_ERROR "hdftool create: the image has ${size} bytes, not 901120")
endif()
# 1756 free - 1 directory - 2 (ReadMe) - 84 (two.bin: header, 82 data, 1 extension) = 1669
run(0 "" info ${WORK}/a.adf)
if(NOT OUT STREQUAL "raw DOS\\0 blocks 1760 reserved 2 offset 0 root 880 free 1669 volume BB2C\n")
	message(FATAL_ERROR "hdftool info: ${OUT}")
endif()
run(0 "" check ${WORK}/a.adf)
run(0 "" list ${WORK}/a.adf)
string(REPLACE "\n" ";" root "${OUT}")
list(SORT root)
if(NOT root STREQUAL ";ReadMe 11;userlibs/")
	message(FATAL_ERROR "hdftool list: the root holds ${root}")
endif()
run(0 "" list ${WORK}/a.adf userlibs)
if(NOT OUT STREQUAL "two.bin 40000\n")
	message(FATAL_ERROR "hdftool list userlibs: ${OUT}")
endif()
run(0 "" cat ${WORK}/a.adf ReadMe)
if(NOT OUT STREQUAL "first file\n")
	message(FATAL_ERROR "hdftool cat ReadMe: ${OUT}")
endif()
run(0 "" cat ${WORK}/a.adf userlibs/two.bin)
if(NOT OUT STREQUAL big)
	message(FATAL_ERROR "hdftool cat userlibs/two.bin: not the host file")
endif()

# the same operations: the same bytes
run(0 "" create --volume BB2C --days 17878 ${WORK}/b.adf ${ops})
file(SHA256 ${WORK}/a.adf ha)
file(SHA256 ${WORK}/b.adf hb)
if(NOT ha STREQUAL hb)
	message(FATAL_ERROR "hdftool create: two runs with the same operations differ")
endif()

# broken: each refused, OUT not written
function(refused match)
	file(REMOVE ${WORK}/bad.adf)
	run(1 "${match}" create ${ARGN})
	if(EXISTS ${WORK}/bad.adf)
		message(FATAL_ERROR "hdftool create ${ARGN}: refused, but bad.adf written")
	endif()
endfunction()
# 1,000,000 bytes: 2050 data blocks, 28 extension blocks, a header; with one.txt's 2
# blocks 2081 of the 1756: 325 missing
string(REPEAT "${big}" 25 huge)
file(WRITE ${WORK}/huge.bin "${huge}")
refused("volume Big: the files and directories need 2081 blocks, the floppy has 1756 free: 325 blocks missing"
	--volume Big ${WORK}/bad.adf --put a ${WORK}/one.txt --put huge ${WORK}/huge.bin)
refused("missing.bin" ${WORK}/bad.adf --put x ${WORK}/missing.bin)
refused("nodir/x: not found" ${WORK}/bad.adf --put nodir/x ${WORK}/one.txt)
refused("userlibs: exists" ${WORK}/bad.adf --mkdir userlibs --mkdir userlibs)
# an existing OUT is never overwritten
run(1 "a.adf: exists" create ${WORK}/a.adf --put x ${WORK}/one.txt)
file(SHA256 ${WORK}/a.adf ha2)
if(NOT ha2 STREQUAL ha)
	message(FATAL_ERROR "hdftool create: an existing OUT was changed")
endif()
