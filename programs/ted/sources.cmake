# The modules of TED (used by programs/ted and its host tests).
# Core modules: no AmigaOS calls (they also build natively on a host, for
# unit tests); everything else is the AmigaOS part.
set(TED_CORE_MODULES state loadsave lines services fileio tokit lineedit keymap literal)
set(TED_AMIGA_MODULES main edit mouse reqs screen input data filereq rawkey host
	compui/compui compui/compmenu compui/compopts compui/runopts compui/cliarg compui/verreq
	compui/create compui/calc compui/newtypes compui/buffers
	compui/stopreq compui/run)
