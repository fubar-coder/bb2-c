/*
 * ext_bb2.c - input of the test blitz2_checkcore_broken_extbb2: src/ext_bb2.c
 * with the switch that belongs in src/ext.h only (the out-of-line bodies
 * chosen here instead of by ext.h's storage-class macros).
 * checkcore.cmake must refuse it, next to the real src/ext.h, which it
 * allows.
 */
#include "blitz2.h"
#if BLITZ2_AB3
#include "ext_bb2.h"
#endif
