# ctest wbicon_tool: the tool wbicon on files in WORK - icons made from the
# original ReadMe icon SOURCE (archive/sources/ted-1.1/README.info: a
# project, default tool blitz2:blitz2) and shown, and the broken cases (a
# cut-off icon, a file that is no icon, a missing file, an unknown type)
# refused with their message, OUT not written.
#   cmake -DWBICON=... -DSOURCE=... -DWORK=... -P tooltest.cmake
file(REMOVE_RECURSE ${WORK})
file(MAKE_DIRECTORY ${WORK})

# run wbicon ARGS; expect exit status RC and (if given) MATCH in stdout+stderr
function(run rc match)
	execute_process(COMMAND ${WBICON} ${ARGN} RESULT_VARIABLE got OUTPUT_VARIABLE out ERROR_VARIABLE err)
	if(NOT got EQUAL rc)
		message(FATAL_ERROR "wbicon ${ARGN}: exit ${got}, not ${rc}\n${out}${err}")
	endif()
	if(match AND NOT "${out}${err}" MATCHES "${match}")
		message(FATAL_ERROR "wbicon ${ARGN}: no \"${match}\" in\n${out}${err}")
	endif()
endfunction()

# the source as it is
run(0 "^type project\ntool blitz2:blitz2\nposition 92 14\nstack 0\nimage 1 46x23x2\n$" show ${SOURCE})

# a project with another default tool and tool types, at another place
run(0 "" make ${SOURCE} ${WORK}/Install.info --type project --tool SYS:Utilities/Installer
	--tooltype "APPNAME=Blitz Basic 2" --tooltype NOLOG --position 18 54 --stack 16384)
run(0 "^type project\ntool SYS:Utilities/Installer\ntooltype APPNAME=Blitz Basic 2\ntooltype NOLOG\nposition 18 54\nstack 16384\nimage 1 46x23x2\n$"
	show ${WORK}/Install.info)
# the image is the source's: its 20 bytes of Image and 276 of planes
file(READ ${SOURCE} src HEX)
file(READ ${WORK}/Install.info got HEX)
string(SUBSTRING "${src}" 156 592 src_image)
string(SUBSTRING "${got}" 156 592 got_image)
if(NOT src_image STREQUAL got_image)
	message(FATAL_ERROR "wbicon make: the image differs from the source's")
endif()
# a disk icon placed by Workbench: a drawer window, no tool
run(0 "" make ${SOURCE} ${WORK}/Disk.info --type disk --no-position)
run(0 "^type disk\nposition none\nstack 0\nimage 1 46x23x2\ndrawer 50 30 400 120\n$" show ${WORK}/Disk.info)
file(SIZE ${WORK}/Disk.info size)
math(EXPR want "78 + 56 + 20 + 276")   # DiskObject, drawer window, Image, planes
if(NOT size EQUAL want)
	message(FATAL_ERROR "wbicon make: Disk.info has ${size} bytes, not ${want}")
endif()
# made again: the same bytes
run(0 "" make ${SOURCE} ${WORK}/Disk2.info --type disk --no-position)
file(SHA256 ${WORK}/Disk.info a)
file(SHA256 ${WORK}/Disk2.info b)
if(NOT a STREQUAL b)
	message(FATAL_ERROR "wbicon make: two runs give different bytes")
endif()

# broken: each refused, OUT not written (cut-off icons: tools/tests/test_wbicon.cpp)
function(refused rc match)
	file(REMOVE ${WORK}/bad.info)
	run(${rc} "${match}" ${ARGN})
	if(EXISTS ${WORK}/bad.info)
		message(FATAL_ERROR "wbicon ${ARGN}: wrote OUT")
	endif()
endfunction()
file(WRITE ${WORK}/text.info "not an icon: a text of more than the 78 bytes of a DiskObject, so that the magic is read\n")
string(ASCII 227 16 1 1 magic)   # E3 10, then version 0x0101
file(WRITE ${WORK}/version.info "${magic}${magic}${magic}${magic}${magic}${magic}${magic}${magic}${magic}${magic}${magic}${magic}${magic}${magic}${magic}${magic}${magic}${magic}${magic}${magic}")
refused(1 "text.info: magic 0x6E6F, not 0xE310" make ${WORK}/text.info ${WORK}/bad.info --type project)
refused(1 "version.info: version 257, not 1" make ${WORK}/version.info ${WORK}/bad.info --type disk)
refused(1 "cannot read .*none.info" make ${WORK}/none.info ${WORK}/bad.info --type project)
refused(1 "text.info: magic" show ${WORK}/text.info)
# wrong arguments: usage error
refused(2 "" make ${SOURCE} ${WORK}/bad.info --type file)
refused(2 "" make ${SOURCE} ${WORK}/bad.info)
refused(2 "" make ${SOURCE} ${WORK}/bad.info --type disk --position 1 2 --no-position)
