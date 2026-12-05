# ctest bytepatch_tool: the tool bytepatch on files in WORK - a patch made,
# and the broken cases (other bytes at the offset, the patch behind the end
# of the file, no number, unequal lengths, no hexadecimal digits, a missing
# input) refused with their message and exit 1, OUT not written.
#   cmake -DBYTEPATCH=... -DWORK=... -P tooltest.cmake
file(REMOVE_RECURSE ${WORK})
file(MAKE_DIRECTORY ${WORK})

# run bytepatch ARGS; expect exit status RC and (if given) MATCH in stdout+stderr
function(run rc match)
	execute_process(COMMAND ${BYTEPATCH} ${ARGN} RESULT_VARIABLE got OUTPUT_VARIABLE out ERROR_VARIABLE err)
	if(NOT got EQUAL rc)
		message(FATAL_ERROR "bytepatch ${ARGN}: exit ${got}, not ${rc}\n${out}${err}")
	endif()
	if(match AND NOT "${out}${err}" MATCHES "${match}")
		message(FATAL_ERROR "bytepatch ${ARGN}: no \"${match}\" in\n${out}${err}")
	endif()
endfunction()

# the input: 41 42 .. 50 (16 bytes)
file(WRITE ${WORK}/in.bin "ABCDEFGHIJKLMNOP")   # 41 42 .. 50

# the patch: the bytes at offset 4 (45 46 47) replaced
run(0 "" ${WORK}/in.bin ${WORK}/out.bin 4 454647 000102)
file(READ ${WORK}/out.bin got HEX)
if(NOT got STREQUAL "4142434400010248494a4b4c4d4e4f50")
	message(FATAL_ERROR "bytepatch: the patched file is ${got}")
endif()
# 0x offsets
run(0 "" ${WORK}/in.bin ${WORK}/out2.bin 0x0F 50 ff)
file(READ ${WORK}/out2.bin got HEX)
if(NOT got STREQUAL "4142434445464748494a4b4c4d4e4fff")
	message(FATAL_ERROR "bytepatch: the patched file is ${got}")
endif()

# broken: each refused, OUT not written
function(refused match)
	file(REMOVE ${WORK}/bad.bin)
	run(1 "${match}" ${ARGN})
	if(EXISTS ${WORK}/bad.bin)
		message(FATAL_ERROR "bytepatch ${ARGN}: wrote OUT")
	endif()
endfunction()
refused("expected 454648, found 454647" ${WORK}/in.bin ${WORK}/bad.bin 4 454648 000102)
refused("at offset 0x5: expected 454647, found 464748" ${WORK}/in.bin ${WORK}/bad.bin 5 454647 000102)
refused("lies outside the file" ${WORK}/in.bin ${WORK}/bad.bin 15 5051 0000)
refused("lies outside the file" ${WORK}/in.bin ${WORK}/bad.bin 99 50 00)
refused("is no number" ${WORK}/in.bin ${WORK}/bad.bin four 45 00)
refused("differ in length" ${WORK}/in.bin ${WORK}/bad.bin 4 4546 00)
refused("pairs of hexadecimal digits" ${WORK}/in.bin ${WORK}/bad.bin 4 4x 00)
refused("pairs of hexadecimal digits" ${WORK}/in.bin ${WORK}/bad.bin 4 454 000)
refused("cannot read" ${WORK}/none.bin ${WORK}/bad.bin 4 45 00)
# wrong arguments: usage error
run(2 "" ${WORK}/in.bin ${WORK}/bad.bin 4 45)
