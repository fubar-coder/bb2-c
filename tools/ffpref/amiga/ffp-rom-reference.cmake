# The mathffp reference data made again (the target ffp-rom-reference,
# CMakeLists.txt here): the generator GEN in the emulator, its text through
# FFPREF convert into OUT. Its text stays in WORK/test/ffp-rom.txt.
#   cmake -DAMIGA_RUN=... -DFFPREF=... -DGEN=... -DWORK=DIR -DOUT=FILE -P ffp-rom-reference.cmake
file(REMOVE_RECURSE ${WORK})
file(MAKE_DIRECTORY ${WORK}/test)
file(COPY ${GEN} DESTINATION ${WORK}/test)
get_filename_component(name ${GEN} NAME)
file(WRITE ${WORK}/run.script "TEST:${name} TEST:ffp-rom.txt\nEcho \"rc=$RC\" >TEST:rc.txt\n")
execute_process(COMMAND ${AMIGA_RUN} --timeout 900 --dir ${WORK} ${WORK}/run.script RESULT_VARIABLE rc)
if(rc EQUAL 77)
	message(FATAL_ERROR "ffp-rom-reference: no emulator (amiga_run exit status 77)")
endif()
set(status "")
if(EXISTS ${WORK}/test/rc.txt)
	file(READ ${WORK}/test/rc.txt status)
endif()
if(rc OR NOT status MATCHES "^rc=0")
	message(FATAL_ERROR "ffp-rom-reference: the generator failed (amiga_run ${rc}, ${status}; ${WORK})")
endif()
execute_process(COMMAND ${FFPREF} convert ${WORK}/test/ffp-rom.txt ${OUT} RESULT_VARIABLE rc)
if(rc)
	message(FATAL_ERROR "ffp-rom-reference: ffpref convert failed")
endif()
