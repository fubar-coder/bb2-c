# Isolate strings1lib's global init dependency in a private compiler.
# Only for this procedure study with the matching libraries and pass settings.
cmake_minimum_required(VERSION 3.20)
if(NOT BUILD OR NOT OUT)
    message(FATAL_ERROR "Pass the Ninja Amiga build and a scratch directory")
endif()
get_filename_component(build "${BUILD}" ABSOLUTE)
get_filename_component(out "${OUT}" ABSOLUTE)
get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/../../../../.." ABSOLUTE)
find_program(cc m68k-amigaos-gcc REQUIRED)
find_program(ar m68k-amigaos-gcc-ar REQUIRED)
find_program(ninja ninja REQUIRED)
file(MAKE_DIRECTORY "${out}")
file(READ "${root}/programs/blitz2/src/asmlibs.c" code)
# The sizing pass uses the token table. The output pass reads relocations.
function(replace_once original replacement)
    string(FIND "${code}" "${original}" found)
    if(found LESS 0)
        message(FATAL_ERROR "Missing compiler fragment ${original}")
    endif()
    string(REPLACE "${original}" "${replacement}" code "${code}")
    set(code "${code}" PARENT_SCOPE)
endfunction()
replace_once("static void handletoks(const UBYTE *tab)" [=[
/* strings1lib's only globalloc is in its program initializer. Keep
   the program dependency and any previous uses in the procedure. */
static void dependency(struct blitzlib *l, ULONG reloc, UWORD tok, UWORD form)
{
    BOOL global_init = thisproc && (UWORD)l->libnum == 65235 &&
                       tok == 0xc002 && memlib && !(memlib->flags & LIBF_USED);
    maketjsr(reloc, tok, form, NULL);
    if (global_init) {
        memlibstat |= memlib->flags & LIBF_USED;
        memlib->flags &= ~LIBF_USED;
    }
}

static void handletoks(struct blitzlib *l, const UBYTE *tab)]=])
replace_once("        handletoks(tok);" "        handletoks(l, tok);")
replace_once("maketjsr((ULONG)&tjsrscratch, W_(q + 2), form & 0x7fff, NULL);"
             "dependency(l, (ULONG)&tjsrscratch, W_(q + 2), form & 0x7fff);")
replace_once("        maketjsr(reloc, tok, form, NULL);"
             "        dependency(l, reloc, tok, form);")
file(WRITE "${out}/asmlibs.c" "${code}")
function(run)
    execute_process(COMMAND ${ARGV} WORKING_DIRECTORY "${build}" COMMAND_ERROR_IS_FATAL ANY)
endfunction()
run("${cc}" -DBLITZ2_SIZECHECK=1 -I${root}/programs/blitz2/src -I${root}/shared/cmdline
    -I${root}/shared/libunits -m68000 -noixemul -Os -std=gnu2x -fomit-frame-pointer
    -fno-strict-aliasing -Wall -Wno-pointer-sign -Wno-parentheses -Wshadow
    -fbaserel -flto --embed-dir=${build}/libs/compilerlib
    -c "${out}/asmlibs.c" -o "${out}/asmlibs.c.obj")
set(core "programs/blitz2/libblitz2_core_sizecheck.a")
configure_file("${build}/${core}" "${out}/core.a" COPYONLY)
run("${ar}" r "${out}/core.a" "${out}/asmlibs.c.obj")
# Reuse the objects, options and link order of the test compiler.
execute_process(COMMAND "${ninja}" -C "${build}" -t commands blitz2/tedstub-c
    OUTPUT_VARIABLE commands COMMAND_ERROR_IS_FATAL ANY)
string(REGEX MATCH "[^\n&]* -o blitz2/tedstub-c [^&\n]+" link "${commands}")
if(NOT link MATCHES "libblitz2_core_sizecheck.a")
    message(FATAL_ERROR "Missing link command for the direct compiler")
endif()
string(STRIP "${link}" link)
string(REPLACE "${core}" "${out}/core.a" link "${link}")
string(REPLACE "-o blitz2/tedstub-c " "-o ${out}/tedstub-c " link "${link}")
string(REGEX REPLACE "-Wl,-Map,[^ ]+" "-Wl,-Map,${out}/tedstub-c.map" link "${link}")
separate_arguments(args UNIX_COMMAND "${link}")
run(${args})
configure_file("${build}/blitz2/blitz2" "${out}/blitz2" COPYONLY)
