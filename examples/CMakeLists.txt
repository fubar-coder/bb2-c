# The example programs of the release (change first-release, design D12):
# NAME.bas, text with LF, tokenised as TED saves them (tedsrc tok with the
# token list of the default libraries) into build/<preset>/examples/NAME.bb2.
# Their test: tests/examples.
set(BB2C_EXAMPLES hello strings newtype windows gadgets menus textview mydir errhandler
	display blits doublebuffer scrolling sprites colorcycle wavegen)
set(BB2C_EXAMPLES_DIR ${CMAKE_CURRENT_BINARY_DIR})
set_property(GLOBAL PROPERTY BB2C_EXAMPLES ${BB2C_EXAMPLES})
set_property(GLOBAL PROPERTY BB2C_EXAMPLES_DIR ${BB2C_EXAMPLES_DIR})

# every NAME.bas here is in the list, and every name of the list has its file
file(GLOB _ex_files RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.bas)
foreach(f IN LISTS _ex_files)
	string(REGEX REPLACE "\\.bas$" "" n ${f})
	if(NOT n IN_LIST BB2C_EXAMPLES)
		message(FATAL_ERROR "examples/${f}: not in BB2C_EXAMPLES (examples/CMakeLists.txt)")
	endif()
endforeach()

set(_ex_tokens ${PROJECT_SOURCE_DIR}/tests/data/ted-tokens.txt)
set(_ex_out)
foreach(n IN LISTS BB2C_EXAMPLES)
	if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${n}.bas)
		message(FATAL_ERROR "examples/${n}.bas: missing (BB2C_EXAMPLES, examples/CMakeLists.txt)")
	endif()
	add_custom_command(OUTPUT ${BB2C_EXAMPLES_DIR}/${n}.bb2
		COMMAND ${TEDSRC} tok ${_ex_tokens} ${CMAKE_CURRENT_SOURCE_DIR}/${n}.bas ${BB2C_EXAMPLES_DIR}/${n}.bb2
		DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${n}.bas ${_ex_tokens} ${TEDSRC} host_tools
		COMMENT "Tokenising examples/${n}.bas"
		VERBATIM)
	list(APPEND _ex_out ${BB2C_EXAMPLES_DIR}/${n}.bb2)
endforeach()
add_custom_target(examples ALL DEPENDS ${_ex_out})
