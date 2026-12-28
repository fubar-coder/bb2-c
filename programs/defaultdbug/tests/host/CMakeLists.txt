# Host tests of the debugger module's OS-free core (programs/defaultdbug/
# src/core, design D8), built with the native compiler by
# host/CMakeLists.txt: one snitch program per test file.
#   detok    detokenising a line, the column of a statement, included files
#   history  the ring of executed statements, << and >>, the level test
#   rows     the rows of the window's text model
#   draw     drawing the rows in place, what is cleared behind them (#1424)
#   gadgets  the labels, the title with the help per gadget, the hit test
#   size     the growth of the window for its text (#1387)
set(DBG_CORE ${CMAKE_CURRENT_SOURCE_DIR}/../../src/core)
add_library(defaultdbug_core_host STATIC ${DBG_CORE}/dbgcore.c)
set_target_properties(defaultdbug_core_host PROPERTIES C_STANDARD 99 C_EXTENSIONS OFF)
target_compile_options(defaultdbug_core_host PRIVATE -Wall -Wextra -pedantic)
own_warnings(defaultdbug_core_host)
target_include_directories(defaultdbug_core_host PUBLIC ${DBG_CORE})

foreach(t detok history rows draw gadgets size)
	add_executable(test_defaultdbug_${t} test_${t}.cpp)
	target_link_libraries(test_defaultdbug_${t} PRIVATE defaultdbug_core_host snitch::snitch)
	target_compile_options(test_defaultdbug_${t} PRIVATE -Wall -Wextra)
	own_warnings(test_defaultdbug_${t})
	set_target_properties(test_defaultdbug_${t} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
	add_test(NAME defaultdbug_${t} COMMAND test_defaultdbug_${t})
endforeach()
