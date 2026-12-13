# Host tools used by the m68k build (part of the host side, host/):
#   lib/     the logic, as libraries
#   NAME/    the tools: main.c around lib/
#   tests/   tests of lib/ with inputs built in memory
set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra ${OWN_WARNINGS})

add_subdirectory(lib)
add_subdirectory(blitzlib)
add_subdirectory(hunkcheck)
add_subdirectory(amiga_run)
add_subdirectory(refcheck)
add_subdirectory(mktestdata)
add_subdirectory(bytepatch)
add_subdirectory(blitzres)
add_subdirectory(xtra)
add_subdirectory(testinfo)
add_subdirectory(results)
add_subdirectory(bbsrc)
add_subdirectory(hdftool)
add_subdirectory(wbicon)
add_subdirectory(tedfont)
add_subdirectory(siteexamples)
add_subdirectory(testreg)
add_subdirectory(exprmatrix)
add_subdirectory(exprtables)
add_subdirectory(toklist)
add_subdirectory(ffpref)

add_subdirectory(tests)
