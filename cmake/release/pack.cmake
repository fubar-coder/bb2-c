# pack.cmake - the release packages (change first-release; the target
# release-packages of cmake/release.cmake, docs/release.md):
#   OUT/icons/           the icons, made by wbicon from the original icons
#                        of archive/sources/ and the pixel grids of
#                        cmake/release/icons/ (the list "the icons" below)
#   OUT/stage/work/      the files of the work disk (volume BB2C), with the
#                        drawer Examples (the examples of examples/, each
#                        NAME.bb2 with a project icon)
#   OUT/stage/extras/    the files of the Extras disk (volume BB2C-Extras)
#   OUT/stage/lha/Blitz2/  the archive's tree: the work disk without
#                        Disk.info, blitz2-compiler and Extras/ (the RWE
#                        userlib sets)
#   OUT/bb2c-VERSION.adf, OUT/bb2c-VERSION-extras.adf (hdftool create, OFS,
#   the date of the commit), OUT/bb2c-VERSION.lha (the toolchain's lha,
#   -lh5-, header level 1), each with a .sha256 next to it.
#
#   cmake -DSRC=REPO -DVERSION=V -DBLITZ2_DIR=DIR -DVARIANTS_DIR=DIR
#         -DDEFAULTDBUG=FILE -DHDFTOOL=PROGRAM -DWBICON=PROGRAM -DLHA=PROGRAM -DOUT=DIR
#         -DEXAMPLES_DIR=DIR -DEXAMPLES=NAME^NAME...
#         [-DEXTRA=DISK|NAME|FILE;...] [-DCHECK_ONLY=ON] -P pack.cmake
#
# Every input file (the icons' sources included) is checked first: none may lie under a directory that
# cmake/fetch-originals.cmake fills (archive/cd, archive/aminet,
# archive/bernd, archive/amiblitz3, archive/ancient), by its path or by
# the path it resolves to; the packages hold only what this repository
# builds or holds.  EXTRA adds inputs (the test release_stage_fetched_broken
# names one under archive/cd); CHECK_ONLY stops after the check.  A disk
# whose files do not fit fails with the disk and the blocks missing named
# (hdftool create) and leaves no ADF; a missing lha fails with its path.
foreach(v SRC VERSION BLITZ2_DIR VARIANTS_DIR DEFAULTDBUG HDFTOOL WBICON LHA OUT EXAMPLES_DIR EXAMPLES)
	if(NOT ${v})
		message(FATAL_ERROR "release: ${v} is needed")
	endif()
endforeach()

set(rel ${SRC}/cmake/release)
set(stage ${OUT}/stage)
set(rwe_sets rwe-1999 rwe-1999-eval rwe-1999-ahi)

# ---- the icons: NAME|HOW|SOURCE|the options of wbicon, separated by ^.
# HOW make: SOURCE's image (an icon of archive/sources/); HOW draw: SOURCE
# a pixel grid of cmake/release/icons/ (a selected image with --selected),
# drawn for the port (design, "Later decisions"; no image of Commodore's
# icons).  ReadMe.info a sheet of text (text.txt), shown with More
# (SYS:Utilities/More on Workbench 1.3 and 3.1); Disk.info of each disk a
# floppy with the image of the BB2 icon on its label (disk.txt, the Extras
# disk's with a plus, disk-extras.txt), with the default tool of
# Workbench's own disk icons; Install.info started by the Installer
# (SYS:Utilities/Installer, AmigaOS 2.1 and later) and Install-Shell.info
# by IconX (C:IconX on 1.3 and later; DELAY in ticks: its window stays
# 15 s after the script) with the image of the original ReadMe icon
# (archive/sources/ted-1.1/README.info, a computer: the scripts set up
# the program).  blitz2.info is the original tool icon, unchanged (an
# input below).  Positions in a row: blitz2 18,14 and ReadMe at x 92 (the
# originals'), Install, Install-Shell and Examples beside them; the drawn
# icons, lower than the 23 rows of the others, lower down by the
# difference, so that all names stand on one line.
set(grids ${rel}/icons)
set(script_image ${SRC}/archive/sources/ted-1.1/README.info)
set(icons
	"ReadMe.info|draw|${grids}/text.txt|--type^project^--tool^SYS:Utilities/More^--position^92^17"
	"Disk.info|draw|${grids}/disk.txt|--type^disk^--tool^SYS:System/DiskCopy"
	"Disk-Extras.info|draw|${grids}/disk-extras.txt|--type^disk^--tool^SYS:System/DiskCopy"
	"Install.info|make|${script_image}|--type^project^--tool^SYS:Utilities/Installer^--tooltype^APPNAME=Blitz Basic 2^--position^166^14^--stack^16384"
	"Install-Shell.info|make|${script_image}|--type^project^--tool^C:IconX^--tooltype^DELAY=750^--position^250^14")
# The examples (first-release design D12): the drawer Examples beside the
# others (a drawer, drawer.txt, pulled out when selected, drawer-open.txt),
# each example NAME.bb2 with a project icon that opens it in blitz2
# (default tool blitz2:blitz2, the image of the original source icon
# archive/sources/ted-1.1/src.info), four in a row in the drawer window.
set(example_image ${SRC}/archive/sources/ted-1.1/src.info)
string(REPLACE "^" ";" examples "${EXAMPLES}")
list(APPEND icons "Examples.info|draw|${grids}/drawer.txt|--type^drawer^--selected^${grids}/drawer-open.txt^--position^334^16")
# The icon of the installed drawer: Install-Shell copies it as DEST.info (the
# Installer makes its own with (infos)).  The same drawing, a drawer window of
# its own; on the disk it is the file DrawerIcon, which Workbench does not
# list (no .info), and no position (Workbench places it).
list(APPEND icons "Blitz2-Drawer.info|draw|${grids}/drawer.txt|--type^drawer^--selected^${grids}/drawer-open.txt^--no-position")
set(n 0)
foreach(e IN LISTS examples)
	math(EXPR x "10 + (${n} % 4) * 90")
	math(EXPR y "5 + (${n} / 4) * 34")
	list(APPEND icons "Examples/${e}.bb2.info|make|${example_image}|--type^project^--tool^blitz2:blitz2^--position^${x}^${y}")
	math(EXPR n "${n} + 1")
endforeach()

# ---- the inputs: DISK|NAME|FILE (DISK work: the work disk and the
# archive's Blitz2/; workdisk: the work disk only; extras: the Extras disk;
# lha: Blitz2/NAME in the archive only)
set(inputs
	"work|blitz2|${BLITZ2_DIR}/blitz2"
	"work|ted|${BLITZ2_DIR}/ted"
	"work|acidlibs|${BLITZ2_DIR}/acidlibs"
	"work|deflibs|${BLITZ2_DIR}/deflibs"
	"work|defaultdbug|${DEFAULTDBUG}"
	"work|blitz2.info|${SRC}/archive/sources/blitz2-1.95/obj.info"
	"work|ReadMe.info|${OUT}/icons/ReadMe.info"
	"workdisk|Disk.info|${OUT}/icons/Disk.info"
	"work|LICENSE|${SRC}/LICENSE"
	"work|RUNTIME-LIBRARY-EXCEPTION|${SRC}/RUNTIME-LIBRARY-EXCEPTION"
	"work|ReadMe|${OUT}/ReadMe"
	"work|Install|${rel}/Install"
	"work|Install.info|${OUT}/icons/Install.info"
	"work|Install-Shell|${rel}/Install-Shell"
	"work|Install-Shell.info|${OUT}/icons/Install-Shell.info"
	"work|Examples.info|${OUT}/icons/Examples.info"
	"work|DrawerIcon|${OUT}/icons/Blitz2-Drawer.info"
	"extras|blitz2-compiler|${BLITZ2_DIR}/blitz2-compiler"
	"extras|LICENSE|${SRC}/LICENSE"
	"extras|RUNTIME-LIBRARY-EXCEPTION|${SRC}/RUNTIME-LIBRARY-EXCEPTION"
	"extras|ReadMe|${OUT}/ReadMe"
	"extras|ReadMe.info|${OUT}/icons/ReadMe.info"
	"extras|Disk.info|${OUT}/icons/Disk-Extras.info"
	"lha|blitz2-compiler|${BLITZ2_DIR}/blitz2-compiler")
foreach(e IN LISTS examples)
	list(APPEND inputs "work|Examples/${e}.bb2|${EXAMPLES_DIR}/${e}.bb2"
		"work|Examples/${e}.bb2.info|${OUT}/icons/Examples/${e}.bb2.info")
endforeach()
foreach(set IN LISTS rwe_sets)
	set(dir ${VARIANTS_DIR}/${set})
	if(NOT IS_DIRECTORY ${dir})
		message(FATAL_ERROR "release: ${dir} missing (the RWE variant ${set})")
	endif()
	file(GLOB_RECURSE files RELATIVE ${dir} ${dir}/*)
	list(SORT files)
	foreach(f IN LISTS files)
		list(APPEND inputs "lha|Extras/${set}/${f}|${dir}/${f}")
	endforeach()
endforeach()
list(APPEND inputs ${EXTRA})

# ---- nothing fetched
set(fetched)
foreach(d cd aminet bernd amiblitz3 ancient)
	list(APPEND fetched ${SRC}/archive/${d})
	if(EXISTS ${SRC}/archive/${d})
		file(REAL_PATH ${SRC}/archive/${d} real)
		list(APPEND fetched ${real})
	endif()
endforeach()
list(REMOVE_DUPLICATES fetched)
foreach(i IN LISTS inputs icons)
	string(REPLACE "|" ";" i "${i}")
	if(i MATCHES "^[^;]*\\.info;(make|draw);")   # an icon: its source and the files of its options
		list(GET i 2 files)
		list(GET i 3 args)
		string(REPLACE "^" ";" args "${args}")
		foreach(a IN LISTS args)
			if(IS_ABSOLUTE "${a}")
				list(APPEND files ${a})
			endif()
		endforeach()
	else()
		list(GET i 2 files)
	endif()
	set(paths)
	foreach(file IN LISTS files)
		list(APPEND paths ${file})
		if(EXISTS ${file})
			file(REAL_PATH ${file} real)
			list(APPEND paths ${real})
		endif()
	endforeach()
	foreach(p IN LISTS paths)
		foreach(f IN LISTS fetched)
			string(FIND "${p}/" "${f}/" at)
			if(at EQUAL 0)
				message(FATAL_ERROR "release: the input ${p} lies under the fetched directory ${f} "
					"(cmake/fetch-originals.cmake): the packages hold only what this repository "
					"builds or holds")
			endif()
		endforeach()
	endforeach()
endforeach()
message(STATUS "release: no input lies under a fetched directory")
if(CHECK_ONLY)
	return()
endif()

if(NOT EXISTS ${LHA})
	message(FATAL_ERROR "release: no lha at ${LHA} (the toolchain's LhA, "
		"\${AMIGA_TOOLCHAIN_PREFIX}/bin/lha, cmake/m68k-amigaos.cmake)")
endif()

# ---- the date: the commit's (SOURCE_DATE_EPOCH, else git), days since 1978-01-01
if(DEFINED ENV{SOURCE_DATE_EPOCH} AND NOT "$ENV{SOURCE_DATE_EPOCH}" STREQUAL "")
	set(epoch $ENV{SOURCE_DATE_EPOCH})
else()
	execute_process(COMMAND git -C ${SRC} log -1 --format=%ct HEAD
		RESULT_VARIABLE rc OUTPUT_VARIABLE epoch OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
	if(rc OR NOT epoch MATCHES "^[0-9]+$")
		message(FATAL_ERROR "release: no commit date (git log in ${SRC}); set SOURCE_DATE_EPOCH")
	endif()
endif()
math(EXPR days "(${epoch} - 252460800) / 86400")

# ---- the ReadMe (cmake/release/ReadMe.in)
configure_file(${rel}/ReadMe.in ${OUT}/ReadMe @ONLY NEWLINE_STYLE UNIX)

# ---- the icons
file(REMOVE_RECURSE ${OUT}/icons)
file(MAKE_DIRECTORY ${OUT}/icons/Examples)
foreach(i IN LISTS icons)
	string(REPLACE "|" ";" i "${i}")
	list(GET i 0 name)
	list(GET i 1 how)
	list(GET i 2 source)
	list(GET i 3 args)
	string(REPLACE "^" ";" args "${args}")
	execute_process(COMMAND ${WBICON} ${how} ${source} ${OUT}/icons/${name} ${args}
		RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE out)
	if(rc)
		message(FATAL_ERROR "release: the icon ${name} cannot be made (${WBICON}):\n${out}")
	endif()
endforeach()

# ---- staging
file(REMOVE_RECURSE ${stage})
file(MAKE_DIRECTORY ${stage}/work/userlibs ${stage}/work/Examples ${stage}/extras
	${stage}/lha/Blitz2/userlibs ${stage}/lha/Blitz2/Examples)
set(work_files)
set(extras_files)
foreach(i IN LISTS inputs)
	string(REPLACE "|" ";" i "${i}")
	list(GET i 0 disk)
	list(GET i 1 name)
	list(GET i 2 file)
	if(NOT EXISTS ${file})
		message(FATAL_ERROR "release: ${file} missing (${disk}: ${name})")
	endif()
	if(disk STREQUAL "work")
		file(COPY_FILE ${file} ${stage}/work/${name})
		file(COPY_FILE ${file} ${stage}/lha/Blitz2/${name})
		list(APPEND work_files ${name})
	elseif(disk STREQUAL "workdisk")
		file(COPY_FILE ${file} ${stage}/work/${name})
		list(APPEND work_files ${name})
	elseif(disk STREQUAL "extras")
		file(COPY_FILE ${file} ${stage}/extras/${name})
		list(APPEND extras_files ${name})
	elseif(disk STREQUAL "lha")
		get_filename_component(d ${stage}/lha/Blitz2/${name} DIRECTORY)
		file(MAKE_DIRECTORY ${d})
		file(COPY_FILE ${file} ${stage}/lha/Blitz2/${name})
	else()
		message(FATAL_ERROR "release: unknown disk ${disk} (${name})")
	endif()
endforeach()

# ---- the ADFs: written under a temporary name, renamed when complete
function(write_adf adf volume dir what)
	set(ops)
	foreach(d userlibs Examples)
		if(IS_DIRECTORY ${dir}/${d})
			list(APPEND ops --mkdir ${d})
		endif()
	endforeach()
	foreach(name IN LISTS ARGN)
		list(APPEND ops --put ${name} ${dir}/${name})
	endforeach()
	file(REMOVE ${adf} ${adf}.part ${adf}.sha256)
	execute_process(COMMAND ${HDFTOOL} create --volume ${volume} --days ${days} ${adf}.part ${ops}
		RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
	if(rc)
		file(REMOVE ${adf}.part)
		if(err MATCHES "([0-9]+) blocks missing")
			message(FATAL_ERROR "release: ${what} (volume ${volume}) does not fit: "
				"${CMAKE_MATCH_1} blocks missing\n${err}")
		endif()
		message(FATAL_ERROR "release: ${what} (volume ${volume}) cannot be written:\n${err}")
	endif()
	file(RENAME ${adf}.part ${adf})
	string(REGEX MATCH "([0-9]+) blocks free" free "${out}")
	message(STATUS "release: ${adf}: ${what}, ${CMAKE_MATCH_1} of 1756 blocks free")
endfunction()
set(base bb2c-${VERSION})
write_adf(${OUT}/${base}.adf BB2C ${stage}/work "the work disk" ${work_files})
write_adf(${OUT}/${base}-extras.adf BB2C-Extras ${stage}/extras "the Extras disk" ${extras_files})

# ---- the archive: Blitz2/... with -lh5- and header level 1
file(REMOVE ${OUT}/${base}.lha ${OUT}/${base}.lha.part ${OUT}/${base}.lha.sha256)
execute_process(COMMAND ${LHA} c1o5q ${OUT}/${base}.lha.part Blitz2
	WORKING_DIRECTORY ${stage}/lha RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE out)
if(rc)
	file(REMOVE ${OUT}/${base}.lha.part)
	message(FATAL_ERROR "release: ${LHA} failed (${rc}):\n${out}")
endif()
file(RENAME ${OUT}/${base}.lha.part ${OUT}/${base}.lha)
message(STATUS "release: ${OUT}/${base}.lha")

# ---- the SHA-256 of each package
foreach(p ${base}.adf ${base}-extras.adf ${base}.lha)
	execute_process(COMMAND ${CMAKE_COMMAND} -E sha256sum ${p} WORKING_DIRECTORY ${OUT}
		RESULT_VARIABLE rc OUTPUT_VARIABLE sum)
	if(rc)
		message(FATAL_ERROR "release: no SHA-256 of ${p}")
	endif()
	file(WRITE ${OUT}/${p}.sha256 "${sum}")
endforeach()
