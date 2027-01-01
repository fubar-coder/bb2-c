# What the code does at the places that change

For the groups 3 and 4 of [tasks.md](tasks.md). Read from the sources, mostly without a run; the line numbers are those of commit
4cf048ccb. "The notes" and "the plan" are a first draft of the structure: where a point says that something has to be named or breaks,
[design.md](design.md) has the answer, and where it contradicts design.md, design.md holds. Worth reading are the evidence and the facts about
the code. "Supposed" marks what was concluded and not read directly.

## Labels and the statements that use them

Nothing in the label code breaks the structure outright, but six points only work if the plan names them; all findings are from reading the code, no emulator run or build was made.

1. BASIC references a label in exactly five places: Gosub and On..Gosub (call), Goto and On..Goto (jump), Restore (data), and `?label` (the address as a value, use unknown). Assembler operands and Dc go a separate way: their text is stored and evaluated only at the end of the pass.
2. The first pass can tell call, jump and data apart for the BASIC statements, because each has its own function. It cannot for `?label`, and it cannot for assembler: there the opcode is known at the instruction but the label is not looked up until `asmfixer`, which runs after `errscope_passend` and, with Make Smallest Code, not before the small pass. `constmode != 0` says "assembler" and is set only inside `asmfixer`; `asmtype` says the operand held a label.
3. BASIC references across procedure borders are refused in both directions ("Label reference out of context", which is the notes' "Bad Reference"); Gosub/Goto inside one procedure is allowed. Assembler operands have no such check, so assembler can BSR/JMP/LEA across procedures and main program unseen by errscope. Label names are one global list; local labels are expanded to `biglabel'name` and are reachable from BASIC only by the full name.
4. `struct label` has no free field and shares its layout with the residents' constants. A defined label has a 16-byte record with `errscope.blocks` only if it lies in a For, or in an open block in a later pass of a program with a Defer/SetErr; that record has three unused fields. A `gotoref` (Goto number and blocks) is made only for a forward Goto, in the first pass, inside a block. Nothing is recorded for labels and Gotos outside every block, for a backward Goto in the first pass, or for any On..Goto. All records are freed at the label, at the end of the pass, or at the start of the next pass.
5. The numbering is the same in every pass: constants, macros and labels are rebuilt from the source each pass, and a constant or CNIF cannot read a label address. `errscope_passend` compares only the four counts; only the test-run compiler also compares a checksum of the events. On..Goto is not counted at all.

The coordinator must have the plan name: On..Goto (no number, no errscope call); label records in the first pass for backward Gotos; Gotos and labels outside every block; the identity of blocks a forward Goto has left; assembler references (invisible in the first pass, no procedure check); and `?label`.

### The BASIC statements that reference a label (complete list of makealab/labfind callers)

> programs/blitz2/src/tokens2.c:197 (dogosub) `dogoto2(makealab(NULL), gosubcode[0]);`
> tokens2.c:209-210 (dogoto) `lab = makealab(NULL); d = errscope_goto(lab->pc != 0, lab->pc && lab->refs ? lab->refs->addr : 0);`
> tokens2.c:166-170 (doongo, both On..Goto and On..Gosub) `pc -= 2; lab = makealab(NULL); pc += 2; if (on) forgoto(lab, on);`
> tokens1.c:431 (Restore) `lab = makealab(NULL); ... pokel(lab->data); ... if (!lab->pc) lab->refs->addr += 1; /* make odd - flag for data reference */`
> eval.c:4966 (qmark, ?label) `lab = labfind(len, &ref);` and eval.c:4945 (labelemit) `pokewd((regat << 9) | 0x203c); /* create move.l #loc,dn */`
> A grep for makealab|makealab2|labfind over programs/blitz2/src finds no other caller.

Gosub: CALL (jsr.l). On..Gosub: CALL. Goto: JUMP (jmp.l). On..Goto: JUMP. Restore: data only (patched with the label's data2, not its pc). ?label: loads the address as a long value into a data register; what the program does with it (read data, hand it to a library or the system, call it) is not visible to the compiler.

### Assembler operands and Dc do not use labref; the label is looked up only in asmfixer at the end of the pass

> programs/blitz2/src/asmlibs.c:497-510 (insasm) `n->line = linenumat; ... n->addr = addr; n->mode = mode; n->flag = e->flag < 0 ? 0 : e->flag;` plus the operand TEXT copied into the node.
> asmlibs.c:359-381 (asmfixer) `constmode = -1; ... asmtype = 0; constfixat(node->defs); val = (LONG)evalconst3(&c);`
> eval.c:3105-3107 `if (constmode) { if (tstalpha(c) || c == '_') return fetchasm(type);`
> eval.c:5004-5016 (fetchasm) `l = findadd(len, NULL); ... if ((ULONG)l->refs != 1) { asmtype = ~asmtype; ... return (UWORD)fetchnum2(l->pc, type, FALSE);`
> compile.c:819 `if (!errscope_passend()) passdifferr();` ... compile.c:886 `asmfixer();`
> asmlibs.c:356 `if ((b2opts.smallest & B2OPT_ON) && !smallpass) return;`
> data.c:87-88 `WORD constmode = 0; /* 0 for norm, <>0 for assembler */ WORD asmtype = 0; /* 0=contains no prog reference */`
> tokens1.c:604 (Dc) `insasm(&dummyasm, pc, mode);`

At the instruction (asmit) the compiler has the opcode table entry e (e->flag == 2 is the Bcc family, asmlibs.c:281 `if (f == 2) { /* Bcc: label -> d(pc) */`) but not the label: the operand is kept as text, may be an expression (label+4, label-label2), and is evaluated in asmfixer. asmfixer runs after all source lines and after errscope_passend, so the first pass's block data are closed by then; with Make Smallest Code it does not run at all in the first pass and in the 'again' pass. So the first pass cannot tell for an assembler reference whether it is a call (BSR/JSR), a jump (BRA/JMP/Bcc/DBcc) or data (LEA/PEA/MOVE #/Dc.l), and not even which label is meant. The current spec already leaves assembler jumps open (openspec/specs/compiler/scope-cleanup/spec.md:75 'an assembler jump or RTS MAY leave the Defers waiting, drop them, or let them run later in another call'); the plan has to say that the exceptions 'backward Goto' and 'subroutines separated ... no Goto across' do not see assembler branches, BSR/JSR to a label, or a label address loaded by LEA/Dc.l.

### For the BASIC statements the kind of reference is known at the reference

> tokens2.c:189-198 dogosub, tokens2.c:202-219 dogoto, tokens2.c:133-137 (doongo) `c = bakeval(&t); if (c == TOK_GOTO) on = forongo(); else { if (c != TOK_GOSUB) syntaxerr();`, tokens1.c:420-443 Restore, eval.c:4954-4974 qmark.

Each kind has its own function (or, in doongo, the local `on` which is non-NULL for On..Goto and NULL for On..Gosub). makealab itself does not know the kind: labref() always sets `r->jump = 0` (eval.c:4881) and the caller fills it in afterwards (forgoto for Goto/On..Goto, addr+1 for Restore). ?label is the one BASIC reference whose use cannot be classified.

### On..Goto has no number and no errscope call

> grep errscope_goto in programs/blitz2/src: the only caller is tokens2.c:210 (dogoto).
> tokens2.c:169-170 (doongo) `if (on) forgoto(lab, on);`
> tokens2.c:1501-1503 (forgoto) `if (!lab->pc) { if (!on) here |= gotoref(lab); lab->refs->jump = on ? (ULONG)on : here;`
> errscope.c:374-375 `counts(); errscope.gotos++;` (only in errscope_goto)

An On..Goto is not counted in errscope.gotos, gets no gotoref for a forward target, is not judged against errscope.blocks for a backward target, and removes nothing. Its only record is struct ongo (For depth, structs.h:71-76). The notes list 'a backward Goto / On..Goto inside a block' as an exception the compiler knows from the first pass: for On..Goto nothing of that is collected today; doongo would have to do per target what dogoto does. On..Gosub likewise has no errscope call, same as Gosub.

### BASIC references across procedure borders are refused in both directions; inside one procedure they are allowed

> eval.c:4912-4916 (labfind, label already defined) `if ((ULONG)l->refs & 1) illlaberr(); if (procnum != l->procnum) referr();`
> compile.c:1401-1404 (handlelab2, label defined after the reference) `if (ref->procnum != l->procnum) { /* Bad Reference */ linenumat = ref->line; referr(); }`
> parse.c:859 `NORETURN void referr(void) { err("Label reference out of context"); }`
> tokens2.c:367-368 (dofunc2) `procnum2++; procnum = procnum2;` and tokens2.c:622 `procnum = 0;`

This holds for Goto, Gosub, On..Goto, On..Gosub, Restore and ?label, since all go through labfind/handlelab2. procnum is 0 in the main program and a fresh number per Statement/Function, so procedure to main, main to procedure and procedure to another procedure are all errors. Gosub/Goto to a label of the same procedure passes the check, which confirms 'a subroutine called by Gosub (main program or local to a procedure)'. The message text is 'Label reference out of context'; the notes' 'Bad Reference' is only the source comment.

### Assembler references are NOT checked against procnum

> eval.c:5004-5016 (fetchasm): `l = findadd(len, NULL); if (!l) { ... cnferr(); } if ((ULONG)l->refs != 1) { asmtype = ~asmtype; *type = saved; return (UWORD)fetchnum2(l->pc, type, FALSE); }` - no comparison with procnum, no referr. At that time (asmfixer, end of pass) procnum is 0 anyway (tokens2.c:622).

Inline assembler in a procedure can BSR/JSR/JMP/Bcc/LEA to a label of the main program or of another procedure, and the other way round, without an error. Such a call or jump crosses frames without the compiler's entry/exit code of the procedure. Supposed (not run): it compiles; I did not make an emulator run because the brief forbids building.

### Labels are one global name list; local labels are name-expanded; BASIC reaches a local label only by its full name

> compile.c:1380-1391 (handlelab2) `struct label *l = findadd(len, &last); ... if (l->pc) duplaberr();` (no procnum in the lookup)
> compile.c:1033-1049 (createlab) copies lastbiglab, then `dst[-1] = loclabch; len = makename4(dst, prelen, NULL);`
> asmlibs.c:128-136 (copyconst) `if ((UBYTE)c == loclabch) { const char *lab = lastbiglab; ... while (*lab) { len++; PUT(*lab++); } }`
> parse.c:1043 (makename4) `if (ch == '_' || tstalpha(ch)) {` and parse.c:1014 (tstlab) `return tstalpha(c) || tstnum2(c) || c == '_' || c == loclabch;`
> compile.c:1385/1393 `errscope_label((UWORD)procnum);` in handlelab2, which handlelocal also reaches (compile.c:1344-1345).

A name can be defined once in the whole program, whatever the procedure. A local label is stored as biglabel + loclabch + name; in assembler operands the prefix is inserted when the text is copied, so it is fixed at the instruction. A BASIC reference cannot begin with loclabch, but a name may contain it, so Goto/Gosub with the spelled-out full name finds a local label. Every label, local ones included, reports errscope_label. Supposed (not read in full): macros and includes are expanded as source text per pass, so a label in a macro body is an ordinary global label and a second expansion is 'Duplicate label' unless the name is built from a parameter; nothing in labfind/handlelab2 looks at macmask or numincs.

### What struct label, struct labref and struct gotoref hold, and when they are freed

> structs.h:44-56 struct labref {next; addr; procnum; line; jump} SIZE 16; structs.h:60-65 struct gotoref { struct labref r; ULONG number; ULONG blocks; } SIZE 24; structs.h:91-103 struct label {next; refs; pc; data; WORD procnum; UBYTE len; char name[]} with OFFS(name, 19).
> Undefined label: eval.c:4902-4907 `l->refs = 0; l->pc = 0; l->data = 0; l->procnum = linenumat; /* NB(orig): line, not procnum */`, each reference one labref (eval.c:4874-4881).
> Definition: compile.c:1397-1419 patches every ref, `if (ref->jump) forforward(ref); ... freelabref(ref);`, then compile.c:1421-1426 `l->refs = NULL; l->pc = pc; l->data = data2; l->procnum = procnum; forlabel(l);`
> Defined label's record: tokens2.c:1519-1529 (forlabel) `r->next = NULL; r->addr = errscope.blocks; r->jump = forplace(); l->refs = r;`
> Freed: compile.c:914-917 (errchx2, end of the pass's source) `if (l->refs) { FreeMem(l->refs, sizeof(struct labref)); l->refs = NULL; }`; parse.c:1219-1236 (freelabels, from freeemup at compile.c:290, called at the start of every pass, compile.c:771).

Undefined label: pc 0, procnum misused as the line of the first reference, refs = list of labref (addr to patch, procnum and line of the reference, jump = 0 / place of the Goto / pointer to struct ongo). Defined label: pc, data, procnum, and refs = NULL or ONE labref whose addr is errscope.blocks at the label and whose jump is the place among the For loops; in that record next is NULL and procnum and line are not set at all (three unused fields). struct label itself has no free field, and its layout (name at offset 19) is shared with the residents' constants (stmts.c:1716 'the constants of the residents (firstlabel, name at 19, value in pc)'); supposed: a new field in struct label would touch the resident format, I did not read loadres.

### When the records are NOT made today

> tokens2.c:1523 (forlabel) `if (!firstfor && !(errscope.open && errscope.any && errscope.pass == ERRSCOPE_LATER)) return;`
> tokens2.c:1473 (gotoref) `if (!errscope_judged() || !errscope.open) return 0;` with errscope.h:236 `#define errscope_judged() (errscope.pass == ERRSCOPE_FIRST)` (every pass only in the BLITZ2_SIZECHECK build)
> tokens2.c:1502 `if (!on) here |= gotoref(lab);`
> errscope.c:413-414 (errscope_forward) `if (errscope.any) wordmap_or(&errscope.left, number, stay);`
> errscope.c:376 (errscope_goto) `if (errscope.pass == ERRSCOPE_LATER && errscope.any && !errscope.gosubpopped) {`

(a) A defined label gets its record in the first pass only when a For is open; otherwise only in a later pass, inside an open block, in a program with errscope.any. So in the FIRST pass a backward Goto finds no errscope.blocks at its label (tokens2.c:210 then passes 0), and errscope_goto does nothing but count in the first pass. The notes' exception 'a backward Goto inside a block: the Defers between the label and the jump' must be found in the first pass (the Defers lie in front of the Goto); for that a record at the label is needed in the first pass too, and errscope.any is not final there, so it cannot be limited to programs with a Defer as today (errscope.h:53 'Memory: nothing for a program without a SetErr that counts and a Defer'). (b) Labels and Gotos outside every block (errscope.open == NULL) get no record in any pass, forward or backward. The notes' rule for 'Defers outside every block: subroutines separated ... and no Goto across' needs exactly these. (c) A gotoref exists only for a forward Goto, first pass, inside a block; its result is stored only if errscope.any is already set at the label. (d) No record for any On..Goto target. (e) Direct mode: errscope.pass is ERRSCOPE_OFF, nothing recorded.

### A place for 'the number of Defers in front of the label' exists in the same pattern as errscope.blocks

> errscope.h:119-123 `uint32_t blocks; uint32_t seterrs; uint32_t defers; uint32_t gotos;` counted per pass; errscope.c:298 `errscope.defers++;`
> tokens2.c:1477-1478 (gotoref) `g->number = errscope.gotos; g->blocks = errscope.blocks;`
> tokens2.c:1526-1527 (forlabel) `r->addr = errscope.blocks; r->jump = forplace();` (next, procnum, line unused)
> errscope.h:131-136 the wordmaps by number: `held` (a bit per block), `counted` (a bit per SetErr), `left` (a word per Goto), `proctests` (a bit per procedure).

errscope.defers is a running number exactly like errscope.blocks, so the value at a label or at a Goto can be stored next to blocks: in struct gotoref by a further field, in the defined label's labref in one of its unused fields (procnum+line are 4 bytes, next 4 bytes; next must stay NULL only if something walks it - errchx2 and freelabels do: parse.c:1227-1232 walks ref->next, so next is not free, procnum/line are). A result per Defer for the later passes fits the existing wordmap-by-number pattern. Limit: the records themselves are missing in the conditions of the previous finding.

### At the label of a forward Goto the blocks it has left are closed and their identities are not kept

> errscope.c:358-367 (openthen) `for (s = errscope.open; s; s = s->outer) if (s->number <= blocks) n++;`
> errscope.c:399-401 (errscope_forward) `uint16_t stay = openthen(blocks) + 1;`
> structs.h:60-64 gotoref holds only `number` and `blocks`.
> errscope.c:383-388 (errscope_goto, later pass) `for (s = errscope.open; s && depth > stay; s = s->outer, depth--) { if (s->kind == SCOPE_FOR && !s->popped) break; last = s; }`

For a forward Goto the first pass learns only HOW MANY of the blocks open at the Goto are still open at the label. Which For loops were open and not popped at the Goto is looked at only in the later pass, at the Goto, while they are still open. The notes' exception 'a For left by Goto without Pop For ... it and the blocks around it that the Goto leaves get places of their own' must be known before the Defers inside that For are compiled in the later pass, i.e. from the first pass, as a fact per block. The first pass has that information at two different moments (the open Fors at the Goto, the count of left blocks at the label) and joins them nowhere today; for a backward Goto it has neither (previous finding).

### Blocks, SetErr, Defer and Goto are counted by the same code in every pass, and the source of a pass cannot depend on code addresses

> errscope.c:127-130 (errscope_passstart) `errscope.blocks = errscope.seterrs = errscope.defers = errscope.gotos = 0;`; errscope.c:207 `s->number = ++errscope.blocks;`, :298 `errscope.defers++;`, :375 `errscope.gotos++;` - none of them behind a test of errscope.pass.
> compile.c:770-771 (dopass) `resetlibs(); freeemup();` and compile.c:288-291 (freeemup) `fralltypes(); freelabels(); freemacs();` - labels, constants and macros are rebuilt from the source in every pass; compile.c:216 `resconrestore(); /* Fixed (#1361): the residents' values */` and parse.c:1222 in freelabels.
> data.c:87 + asmlibs.c:359/453: constmode is non-zero only inside asmfixer; eval.c:3111-3112 `if (cfetchmode) badconerr(); /* we're trying to get a const here! */` - a constant expression (CNIF, #c=, Dim sizes) cannot read a label's address.
> compile.c:221-226 `dopass(); ... if (errscope.again) dopass();` then the small pass.

Conditional compilation depends on constants only, constants are recomputed from the same source lines in every pass, and a constant cannot contain a label address (the only values that differ between passes, because the later pass writes other code). Macros and includes are expanded again as text. So the sequence of blocks, Defers and Gotos is the same. A constant redefined in the source has the same value at the same line in every pass (values are per line, handleconst compile.c:1459-1468). Supposed: an include file changed on disk between the passes would differ; that is what passdifferr exists for.

### errscope_passend compares only four totals

> errscope.c:159-162 `return !errscope.any || (errscope.blocks == errscope.firstblocks && errscope.seterrs == errscope.firstseterrs && errscope.defers == errscope.firstdefers && errscope.gotos == errscope.firstgotos);`
> errscope.c:155-158 `#ifdef BLITZ2_SIZECHECK if (errscopecheck.sum != errscopecheck.firstsum) errscopecheck.bad = 1;`
> compile.c:819-820 `if (!errscope_passend()) passdifferr();` (parse.h:301 "Blocks differ between the passes")

The released compiler notices a difference only by the totals at the end of the pass; the order and nesting are compared (by checksum of the events) only in the compiler built for the test runs. On..Goto and labels are in no total (labels are in the checksum as event 'l'). If places of Defers become constants in the code, a pass that differed has already written wrong offsets when the end-of-pass check fires; that is the same exposure as today's depths, and the check still stops the compile with an error. Whatever new per-number data the plan adds (per Defer, per label) is covered by the totals only as far as its number is one of the four.

### A retry after 'out of memory' reuses the first pass's data without a new first pass

> compile.c:218-226 `errscope_start(); l_retry: dopass(); if (errscope.again) dopass();` and compile.c:243-247 `if (!alloxinc()) {...} goto l_retry;`
> errscope.c:143-150: only a pass with `errscope.pass == ERRSCOPE_FIRST` stores the totals and sets `again`; errscope.c:135 (passstart) `errscope.again = 0;`

After the buffers were enlarged the source is compiled again as a later pass with the maps of the first pass (errscope_start is not called again). The parse of the first pass runs to the end also when the code buffer is full (only the pokes are suppressed, e.g. compile.c:1406 `if (!nomemleft)`), so its data are complete. Confirms that data of the first pass must not depend on written code; any new first-pass data has to keep to that.

### Gosub targets are not recorded per label; 'a call can run a Defer' is one flag per procedure and one for the main program

> tokens2.c:189-198 (dogosub): no errscope call.
> errscope.c:343-346 (errscope_label) `if (proc) errscope.labelproc = proc; else errscope.label = 1;`
> errscope.c:302-303 (errscope_defer) `if (proc ? errscope.labelproc == proc : errscope.label) callruns(proc);`
> errscope.c:284-290 (callruns) `if (proc) bitset(&errscope.proctests, proc); else errscope.tests = 1;`

The compiler does not know which labels are Gosub targets. Today's test is: a label stood anywhere in front of the Defer in the same procedure / main program (or a held loop lies around a label). The notes' condition for the Gosub block ('only when a Defer or SetErr can be run by such a call') has this granularity at hand, not a per-subroutine one; and because of ?label and assembler BSR/JSR a label can be called without any Gosub in the source.

## The variable area at A5

Nothing I read in the code breaks the plan for the A5 area; five cases need to be named in the plan. (1) The area is one AllocMem(MEMF_PUBLIC|MEMF_CLEAR) block made by varslib's init on every run, so it is all zero at each start, also on a run without reload, with the port's varslib and with the original varslib source ($10001). varoff runs as a signed word from $8000 upward (64 KB at most); no comparison of varoff exists anywhere in the compiler, so an overflow wraps silently with no error. (2) Offsets are handed out in order of first use during a pass (library variables at uselib, globals at first mention, array and blitz-mode slots), all reset each pass; errscope_handlers()/errscope_defers() are already true at the start of the later pass, so a block of known size can be taken right behind `varoff = $8000`. Needs handling: the compiler must call usevars() itself when it takes the block, because seterrlib has no library variable and a program with no variable and no library variable gets no varslib and no A5. (3) Inits run downward by library number, varslib (65534) first, so A5 is valid for every other init including seterrlib's (64010); finits run upward, seterrlib before memlib (65530) and varslib last, so the area is still there in every finit. (4) A5 is right at statements, in deferred statements called from program code, and in a SetInt routine only after its `newint` call. It is not guaranteed at an error (seterrlib reloads its saved PROGA5 in `leave`; rundebuglib and debuglib reload theirs), in `choose` (supervisor mode, registers of the error place), during an amigalib call with a parameter in a4/a5, or after inline assembler changed it. Needs handling: the error path must keep getting A5 from one static long in seterrlib (today PROGA5), so that one static long remains. (5) The debugger reaches variables only by name through direct mode with the compiler's variable list; I found no listing or addressing of the area by offset, and calcstatic/calcmaxs walk variable and library lists, so bytes that belong to no variable are invisible. (6) seterrlib's static bytes (70 of data and sentinel plus 256 of records) lie in the code hunk: they count in the file and in memory and are not zero on a second run, which is why recinit sets everything; bytes in the A5 area cost nothing in the file (only the size constant of varslib's init) and are zero each run; data1 behind the program is initialised table data in the code hunk (file and memory), and the statics it describes come from memlib at init. Not checked: the CD's varslib binary itself (only the source in archive/aminet and a disassembly in docs/architecture.md), and no emulator run was made; everything is from reading. No result file was written; the whole result is in this report.

### the area is one cleared AllocMem block per run (port's varslib)

> libs/acidlibs/varslib.c:36-44: `UBYTE *mem = AllocMem(size, MEMF_PUBLIC | MEMF_CLEAR); ... blitz_globals = mem + 0x8000;` and :70-73 `FreeMem(blitz_globals - 0x8000, size);`. programs/blitz2/src/libcall.c:1027-1028 (makeinits): `if (n == allocvars) { makevsize();` and :1146-1149 (makefinits) the same size for the finit. libcall.c:889-896: `ULONG size = (UWORD)(varoff - 0x8000); if (size == 0) size = 8;`

The program's own start code (`jsr inits`) calls varslib's init with the size as an immediate; it allocates anew with MEMF_CLEAR on every run, so a run without reload gets a fresh zero block. Without memory the init drops 12 bytes of stack and the program ends before any other init (varslib.c:55-64). The finit frees a5-$8000 with the same size.

### the original varslib clears too

> archive/aminet/amibl2src/bblibsrc/varslib (tokenised source, strings): `.l #$10001,d1: ... _AllocMem(a6)` then `#$8000,a5`. docs/architecture.md:1340: `0132 ; varslib: 2F08 223C00010001 2C780004 4EAEFF3A ... 2A40 9AFC8000` (disassembly of a compiled example).

$10001 = MEMF_PUBLIC|MEMF_CLEAR. Supposed: the CD's acidlibs binary holds this same code; I did not disassemble the CD file itself, only read the source in archive/aminet and the disassembly in the docs.

### varoff range and limit: 64 KB, no check, no error

> programs/blitz2/src/main.c:291 `WORD varoff;`; compile.c:763 `varoff = (WORD)0x8000;`; parse.c:1524-1526 `v->offset = varoff; /* global */ varoff += size;`; libcall.c:891 `ULONG size = (UWORD)(varoff - 0x8000);`. A grep of `varoff` over programs/blitz2/src/*.c and *.h shows only assignments and additions, no comparison. Original: archive/aminet/amibl2src/bb2src/blitz2.s:8012-8013 `.pit2 move varoff,4(a3) ;global / add d1,varoff`.

varoff runs from -32768 upward as a signed word; the size is the unsigned difference. Past 32767 the word wraps and offsets collide; at exactly 65536 the size becomes 0 and then 8. There is no message for this, in the port or in the original. The planned block plus the store for 8 blocks reduce the room for variables by their size; a program near 64 KB of globals would wrap without an error. Supposed: no real program is near the limit (NewType variables and arrays take 4 bytes each here), but the plan should say that no check exists.

### offsets are given out by first use within a pass, all reset per pass

> compile.c:763-772: `varoff = (WORD)0x8000; ... resetlibs(); freeemup(); errscope_passstart();` (freeemup frees all variables, compile.c:284-289; resetlibs sets `l->varoff = -1`, asmlibs.c:898). asmlibs.c:1411-1429 (uselib): `varoff = (varoff + 1) & ~1; l->varoff = varoff; ... varoff += 2; if (l->varkind >= 0) varoff += 2; usevars();`. asmlibs.c:1312-1316 (max library): `W_(p - 6) = varoff; varoff += 4; if (L_(p - 14)) varoff += 4;`. parse.c:1578 fetchvar: `usevars();` then fvaradd. tokens2.c:2254-2255 (Dim): `putarr[1] = varoff; varoff += 4;`. libcall.c:1423-1425 (getbbase, the blitz-mode flag). libcall.c:1110 (makefinits): `varoff = (varoff + 1) & ~1;`.

One counter; every consumer takes the next even offset at its first use in the source order of the pass. The first consumers of a pass are the libraries used at pass start (compile.c:781-800: covlib in the coverage build, runerrlib, debuglib/dhandlerlib or rundebuglib). Nothing carries an offset from one pass to the next; the patched templates (movestdn, dataget ...) are set again at each uselib.

### no obstacle to taking a block at the start of the later pass

> compile.c:220-226: `dopass(); ... if (errscope.again) dopass();`. errscope.h:270,273: `#define errscope_handlers() (errscope.pass == ERRSCOPE_LATER && errscope.any)` / `#define errscope_defers() (errscope.pass == ERRSCOPE_LATER && errscope.anydefer)`. errscope.c:127-135 (errscope_passstart) resets blocks, seterrs, defers, again, but not `any`, `anydefer` or `pass`. makevsize is emitted in makeinits/makefinits at the end of the pass (compile.c:878-882), when varoff is final.

At the point `varoff = $8000` of the later pass the compiler already knows that the program has a Defer or a counting SetErr, so it can add a constant size there and the block has fixed offsets from -$8000(a5). The size reaches varslib through makevsize without further work. The same holds for the third pass of 'smallest' and for the retry after enlarged buffers (compile.c:228-247), since `pass` stays ERRSCOPE_LATER. Supposed: errscope.pass is reset to FIRST only by errscope_start (compile.c:218), which I did not read line by line.

### a program without any variable or library variable has no varslib and no A5

> usevars() is called only at asmlibs.c:1429 (a library that has a variable) and parse.c:1578 (fetchvar). seterrlib has none: libs/seterrlib/seterrlib.c:181 `BLITZ_SYSLIBHEADER7(64010, 0xd800, 0xd80d, init, BL_NORET, finit, 0);` and asmlibs.c:1408-1409 `if (l->varkind == 0) { l->varoff = 0;` (no usevars). makeinits emits varslib's init only for a used library: libcall.c:1016-1017 `if (!(bl->flags & LIBF_USED)) continue;`.

Today seterrlib keeps its data in its own object and needs no A5 area. With the block at A5 the compiler must call usevars() when it takes the block, otherwise a program whose Defer or SetErr uses no variable and no library with a variable (for example only inline assembler) has no area and A5 is whatever the caller left. Supposed: such programs are rare, since almost every command library has a variable.

### order of the inits; A5 valid from varslib's init on

> libcall.c:1009-1015: `UWORD libnum = 0xffff ... while (findhilib(&libnum, &bl))` (descending). main.h:45 `#define allocvars 65534`; main.h:153 `#define seterrlib 64010`; memlib 65530 (libs/variants/bb2-2.10/libnums.h:12); strings1lib 65235. libcall.c:1021-1025: `/* behind varslib's init, the highest: the others find the frame */ if (frame && n != allocvars) { rootframe();`. seterrlib.c:280 (recinit): `move.l a5,44(a3)` (PROGA5). docs/architecture.md:1330-1332 shows varslib, memlib, strings1lib in this order.

varslib's init is the first code of the init subroutine; A5 is valid for the root frame and for every other init. seterrlib's init runs after memlib's and strings1lib's (it gets their variables as arguments, libcall.c:983-995) and can write into the A5 area.

### finits run upward; the area is there in all of them

> libcall.c:1105-1111 makefinits: `UWORD libnum = 0 ... while (findlolib(&libnum, &bl))` (ascending). compile.c:833-881: `rundefers(); ... endop = pc; ... fixjsrs(); calcmaxs(); makefinits(); ... pokel(0x70004e75); makeinits();`. docs/architecture.md:1324-1328: finits 'ascending lib number', memlib 65530 then `varslib 65534: free globals` last. seterrlib.c:320-334 recfinit resets the head and frees its AllocMem blocks.

At End the open Defers run first (recall, in front of endop), then the finits from the lowest number up: all command libraries, seterrlib (64010), then the system libraries above it (for example exitslib, strings1lib, intlib, memlib 65530), varslib last. So the A5 area exists in seterrlib's finit and in memlib's finit. Libraries below 64010 have their finit before seterrlib's, as today.

### A5 is not trusted at an error; seterrlib reloads it from a static long

> seterrlib.c:921-924: `/* ... keeps d0 and a4. a5 may be any at the error */ "leave:" / movea.l data+44(pc),a5` (PROGA5, stored by recinit at :280). libs/acidlibs/rundebuglib.c:243 (printerr): `blitz_globals = olda5;` with :274 `olda5 = blitz_globals;` in its init. libs/acidlibs/debuglib.c:638,651,658: `blitz_globals = (UBYTE *)trapregs.a[5];`. seterrlib.c:873-876 choose: `movem.l a0-a1,-(sp) / move usp,a0 / movea.l data+4(pc),a1` (supervisor mode, finds its data pc-relative).

An error can be raised inside library code or assembler with another value in A5. So `choose` and the start of the unwinding cannot find the block of the main program, ptop or the store through A5: they need the program's A5 from a place found without A5. That is one static long in seterrlib's object (PROGA5 today), set by the init. With it the plan works; the plan must name that this long stays in the library.

### A5 in a SetInt routine is right only behind newint

> programs/blitz2/src/stmts.c:848-880 (setint2): `pokel(L_(intstart0)); if (chklayout) { suba.l a4,a4; link a4,#-8 ...; tokejsr(gosup); maketrap(2); ...} uselib(65235); tokejsr(newint);`. libs/acidlibs/intlib.c:133 (init) `inta5 = blitz_globals;` and :192-195 `newint_c: blitz_globals = inta5;`. stmts.c:808-811 dodefer: `if (intstring) defererr3();`.

The routine starts with the registers of the interrupted code; its code up to the call of newint (with runtime error checking the root frame, gosup and the TRAP #2) runs with a foreign A5. Code that keeps `ptop` on the stack around a SetInt routine must stand behind newint, or use the static long. Also read there: without runtime error checking the routine gets no frame of its own, so A4 is that of the interrupted code. A Defer in a SetInt routine is refused today.

### amigalib calls with a parameter in a4/a5

> stmts.c:892-909: `... does not save a4/a5: with a5 the ... For such a call: movem.l a4/a5,-(a7) before the parameters, libbase before the pops (a5 is still the base) and movem.l (a7)+,a4/a5 after the jsr` (Fixed #958); eval.c:3726,3773 the same for functions (`amigaa4a5`, `pokel(0x4cdf3000UL)`).

Only inside the OS call, between the pops of the parameters and the movem behind the jsr, A4/A5 hold parameters. No statement and no deferred statement of the program runs there; an interrupt routine reloads A5 itself (newint); an error raised there goes through the static long (finding above).

### A5 at statements, at deferred statements and at Ctrl-C

> libs/include/blitzlib.h:262-268: 'every unit that includes this header must be compiled with -ffixed-a3 -ffixed-a4 -ffixed-a5' / `register UBYTE *blitz_globals __asm("a5");`. seterrlib.c:410-421 unwind: `movea.l 20(a2),a4 / jsr (a0)` (A4 from the record, A5 untouched). seterrlib.c:864-868: `/* Ctrl-C, on the stack of the Print */ _recctrlc: bsr.s _recall`. inputoutputlib.c:426 `BLITZ_ALIBJSR(TOK_ctrlcend, r);`; main.h:66 `ctrlcend 0xc321 /* Ctrl-C, only in the port's (#43) */`.

Every statement addresses globals by d16(a5) and nothing in compiled code changes A5 except the amigalib case. Deferred statements called from the end of a block, a procedure, Return or End run with the A5 of the program code that called seterrlib. Ctrl-C comes only from the port's inputoutputlib (C with A5 fixed), so A5 is the program's there too; recall and unwind do not reload it today. Supposed: a user's inline assembler that changes A5 and does not restore it breaks every global access already, so it is no new case.

### library code that changes A5

> libs/acidlibs/medlib.c:1012 `#define PT ((struct track *)blitz_globals) /* a5: the track */` and :1853-1890 `blitz_globals = (UBYTE *)*tdp++;`; mouselib.c:313 `blitz_globals = inta5; /* MOVE.l inta5(pc),a5 - stays */`; crunchlib.c:500 `ST(a5) = (ULONG)blitz_globals;`.

medlib's player uses A5 as a pointer (interrupt code); mouselib's vertical blank server loads the program's A5; crunchlib saves A5 in its work area (supposed: because it uses A5 for something else in between; I read only the save). These are the places in the port's libraries where an error or interrupt could see another A5. Supposed: assembler libraries of the CD do the same more often; I did not survey them.

### the debugger reaches variables by name only

> docs/defaultdbug/README.md:32: `EVL | Asks in a window "Evaluate..." for an expression, which the program prints in direct mode ... ("Can't Create in Direct Mode" for a variable the pr...`. stmts.c:2270-2281 (direct mode): `dirmode = -1; ... firstglob = d->globals; firstlocal = d->locals; ... doline();`. parse.c:1087-1088 addhere: `if (dirmode) illdirerr();`. debuglib.c:650-652: `blitz_locals = trapregs.a[4]; blitz_globals = trapregs.a[5]; ... callhandler(evaluate_, &arg);`. A grep for variab/globals/a5 in programs/defaultdbug/src gives only main.c:12 (its own data addressing).

EVL and EXC compile a line against the compiler's variable list of the last pass and run it with the program's A4/A5; a new variable cannot be created there. I found no list of the variable area, no dump by offset and no table of offsets written for the debugger (debugstuff, compile.c:1087-1115, writes only the source position per statement). Bytes in the area that belong to no variable are neither shown nor disturbed. Supposed for TED: it has no run-time view of variables; I only grepped programs/ted for a5/globals and found nothing.

### compiler tables that walk the area go by variable and library lists

> parse.c:150-166 calcstatic2: `for (v = list; v; v = v->next) { ... pokedata1(v->offset); pokedata1(t->size);`. compile.c:968-984 calcmaxs: `for (bl = firstlib; bl; bl = bl->next) { ... pokedata1((UWORD)LIBMAX_VAROFF(bl));`. libs/acidlibs/staticslib.c:37-39: `r = { .d0 = size, .d1 = MEMF_PUBLIC | MEMF_CLEAR }; BLITZ_ALIBJSR(TOK_localloc, r); *(ULONG *)(base + off) = r.d0;`. libs/acidlibs/clrlib.c:5-7: clears 'from the caller's stack pointer up to a4' (locals only).

The inits that write into the area (alstat, setmaxs, the `move.l d0,x(a5)` of each library variable) write only at offsets of variables or libraries. Nothing clears or scans the global area as a whole after varslib's init. A block that is in no list is left alone.

### static bytes in seterrlib's object count in the file and are not zero on a second run

> seterrlib.c:263-270: `data: .long -1,0 / .word -1,0 / .long 0,0,0,0,0,0,0,0,0,0 / .word 0 / sentinel: .long -1 / .word 0,-1 / .long 0,0 / .space 256`. seterrlib.c:174-175: 'A program can run again without being loaded again, so it sets everything.' recinit :282-295 clears LASTMSG and BLOCKS and sets sentinel, head and the links of the eight records again. docs/architecture.md:1214-1216: 'There is no DATA or BSS hunk: variables and string buffers are allocated at runtime by varslib/strings1lib, the data areas lie in the code hunk.'

54 bytes of data, 16 of the sentinel and 256 of records are part of the library's code, copied into the code hunk of the program: 326 bytes in the executable and in memory, whether used or not. They keep their last values when the program is run again in memory, so the init must set them each run (it does, including a loop over the eight records). Bytes moved to the A5 area leave the file and need no init code.

### bytes in the A5 area cost memory only, and are zero

> libcall.c:869-873 makesize: `pokewd(0x203c); pokel(size);` (the size is an immediate of the init and of the finit). docs/architecture.md:1327,1330: `203C 00000020 4EB9 0000015C` / `203C 00000020 4EB9 00000132 2B40 8000`.

A larger area changes two immediates and no byte count of the executable; the memory is MEMF_PUBLIC, cleared, allocated once per run and freed by varslib's finit. The offsets are 16-bit displacements from A5, the cheapest addressing the program has.

### data behind the program (data1) is initialised table data in the code hunk

> parse.c:141-143: 'data1: .w=structsize,.w=offset'; libcall.c:1069-1077: `if (numstatic) { datastart(staticdata, (UWORD)numstatic); tokejsr2(alstat); } if (maxsused) { datastart(maxsat, (UWORD)maxsused); tokejsr2(setmaxs); }`; parse.c:176-183 datastart: `move.l #tab,a2` with a relocation (addoff). docs/architecture.md:1205-1217 (data1 and data2 are the last areas of the one code hunk).

calcstatic and calcmaxs write tables into data1; memlib's init code reads them through an absolute address and allocates the real memory with AllocMem. Bytes placed in data1 would count in the file and in memory like those in seterrlib's object, would need a relocation or pc-relative access, and would not be zero on a second run. The memory the tables describe (statics, arrays of objects) costs nothing in the file but is reached through a pointer in the A5 area, one indirection more than a byte of the area itself.

## The frame of a procedure

Nothing in the code breaks the planned place of the Defer block in a frame; five points work only if the plan names them, and one is a gap in the notes themselves. (1) No reader of the frame takes a fixed place for the first local: the only fixed offsets anywhere are -4(a4) and -8(a4) (the two heads); locals, statics tables, parameter stores and the debugger all go through v->offset, which comes from locvaroff, set once in dofunc2. (2) The 16 reserved bytes at the procedure start are fully used by LINK + jsr clrloc + jsr statics-sub, so the link-in code cannot stand there; it can stand directly behind them (in front of or behind TRAP #4), where a0/a1/a2/a3 are free and d0-d5 hold the parameters. "Out of Memory!" can be raised before that place (newmem, localstat) and after it (lastring of a string parameter); both find cleared places, the first a block that is not in the chain yet. (3) End Statement, Statement Return, Function Return and AsmExit all pass endstate's code (jmp through firstpend); a Goto cannot leave a procedure; End does not pass it (recall today), an assembler RTS does not, a debugger quit runs nothing (documented). At the end of a Function the result is in d0 or in the string work area with its length on the stack, so the code that runs the places must keep them. (4) The frame limit is the word of LINK (32768); the compiler has no check at all for locals beyond it (silent wrap of a WORD), so a few dozen bytes matter only for a procedure within that distance of 32 KB of locals. (5) LINK's size is patched at End Statement in the same pass, but the local offsets are poked as the source is read, so the block size must be known at dofunc2: the first pass keeps per procedure only one bit today (proctests), and passend compares only program totals. (6) Stack is checked only with runtime error checking in a run from the editor (stackchk, 1 KB reserve), never in an executable; default stack 4000 bytes; a call costs 4 bytes without a frame, 8 + locals with one, 16 + locals with runtime error checking; the block adds 4 + 4N per call. Gaps in the notes: with a head of 4 bytes (link only) the runtime has neither N of a frame's block nor its A4 when it runs "all blocks" at End or an error; A4 is recoverable only if the head lies at a fixed distance from A4 (that distance differs with and without runtime error checking: 12 or 4), N is not recoverable at all from what the notes list.

### the start of the locals is one assignment; no code takes -12(a4) or -4(a4) for a local

> programs/blitz2/src/tokens2.c:374 `locvaroff = chklayout ? -8 : 0;` | parse.c:1521-1523 `if (varmode) { varoff -= size; v->offset = varoff; /* loc offset */` (fvarlocal parse.c:1562-1566 swaps varoff/locvaroff) | tokens2.c:2251 `locvaroff -= 4; putarr[1] = locvaroff;` (Dim) | grep for -12/-16/-20(a4) in tests, tools, programs, libs: only libs/tests/systest.c (its own stub frame for clrloc)

Every local, array size cell and parameter store gets its offset by counting locvaroff down from the start value of dofunc2. Starting it lower by the block's size moves all of them; nothing else has to change for the locals. Tests (frames-procedures, for-list, frames-gosub, seterr-passes-next) read only -4(a4) and -8(a4).

### the libraries read only the two heads at fixed offsets, and only with the layout of runtime error checking

> libs/gosublib/gosublib.c:61-78 `cmpa.l -4(a4),a0` / `cmpa.l -8(a4),a2` | libs/seterrlib/seterrlib.c:515-518 `1: tst.b 1(a0) /* CHK */ beq.s 2f; move.l -4(a4),GOSUBS(a1); move.l -8(a4),FORS(a1)` and :964-965 | libs/acidlibs/debuglib.c:337-354 `move.l a4_(pc),a0 ... 3: subq.l #4,a0 /* the head at -8(a4) */` | libs/acidlibs/clrlib.c:38-43 `lea 4(sp),a0 ... 1: move.l a1,(a0)+; cmpa.l a4,a0; bcs.s 1b` | libs/acidlibs/staticslib.c:87-91 `move.w (a0)+,a1 /* the offset from a4 */ ... move.l d0,0(a4,a1.w)` | parse.c:165 `pokedata1(v->offset);` (calcstatic2)

gosublib, seterrlib and debuglib use -4(a4)/-8(a4) only; the block behind them does not touch that. clrloc clears everything from the stack pointer up to A4, so the places and the head are 0 after it without any change (the head is then written by the link-in). localstat takes the offsets of the NEWTYPE locals from the compiler's table (v->offset). memlib, runerrlib, rundebuglib, dhandlerlib have no A4-relative access (grep). programs/defaultdbug has none either; debuglib hands a4 to the compiler's evaluate (debuglib.c:650 `blitz_locals = (UBYTE *)trapregs.a[4];`), which again uses v->offset from the lists poked behind TRAP #4 (tokens2.c:660-662).

### without runtime error checking there are no heads, so the block's distance from A4 is not one constant

> tokens2.c:374 `locvaroff = chklayout ? -8 : 0;` | notes line 48-49: "at a fixed offset directly below A4 (behind the heads ... -4(a4), -8(a4))"

With the layout the block starts below -8(a4), without it directly below A4. The compiler knows chklayout, so its own code is fine. Whatever runtime code derives A4 from a block's address (see the finding on A4 at an error) must know which of the two holds; seterrlib already gets such a flag per call (CHK, seterrlib.c:515).

### the order at the start of a procedure; the 16 reserved bytes are full

> tokens2.c:388 `pokecode2(nops8, nopsf);` (main.h:251/255: objects[18]..[26] = 16 bytes) | tokens2.c:455-466 linkput: `pokel(tl(linka4)); tokejsr2(clrloc);` (4+6) | tokens2.c:493-501 `pokewd(0x4eb9); /* jsr */ ... L_(pc - 4) = save;` (6) | :503-519 the sub: `tokejsr2(newmem)`, `datastart(locdatast, statics); tokejsr2(localstat);`, `pokewd(0x4e75)` | :391-396 `maketrap(4); proclocals = pc; pokel(0x4e44); pokel(0x4e44);` | :420-423 `op |= npars; pokewd(op); pokewd(v->offset);` | :443-449 `funcst[1] = i * 4 + 8; pokel(tl(funcst)); pokewd(*st++ | movedna3[0]); least[1] = *st++; pokel(tl(least)); tokejsr(lastring);`

Run-time order: LINK a4,#n; jsr clrloc; jsr sub (newmem, localstat; the sub stands behind the procedure's RTS); TRAP #4 + 2 longs (runtime error checking); move dN,off(a4) per parameter; per string parameter move.l 8+4i(a4),-(a7), move.l dN,a3, lea off(a4),a2, jsr lastring. LINK(4)+jsr(6)+jsr(6) fill the 16 bytes when the procedure has statics, so the link-in (14 bytes as in the notes) cannot go there; it can be emitted in dofunc2 directly behind pokecode2(nops8, nopsf) or behind the TRAP #4 longs. dofunc2 must then know at that moment that the procedure has a block (today procdefer is set only when the Defer is met, tokens2.c:389 `procdefer = FALSE;`, stmts.c:817-818).

### registers at that place: a0, a1 free (a2, a3 too), d0-d5 are the parameters

> libs/acidlibs/clrlib.c:30-32 "Keeps d0-d7/a2-a6: the compiler calls it in the procedure prologue with the parameters in d0-d5 ...; a0 and a1 are free" | memlib.c:213-215 (newmem) the same | staticslib.c:77-79 (localstat) the same | parse.c:179 `pokewd(*numtoa2); /* move.l #tab,a2 */` (the statics sub loads a2) | tokens2.c:446-447 (a3, a2 loaded for a string parameter)

clrloc has already destroyed a0 and a1 in every procedure with a frame, and a procedure with a block always has one (linksize != 0, so procfixer always emits LINK + clrloc, tokens2.c:475-485). `move.l ptop,head(a4); lea ..(a4),a0; move.l a0,ptop` as in the notes uses a0 only. d0-d5 must stay (up to 6 parameters, tokens2.c:429 `if (npars >= 7) toovarerr();`), and d1-d5 still hold later string parameters across lastring (strings2lib.c:83-85).

### errors between LINK and the link-in, and behind it

> libs/acidlibs/memlib.c:243-248 newmem: `jsr -198(a6) /* AllocMem */; tst.l d0; beq.s 1f` ... `1: jsr _err1(pc)` and :202 `BLITZ_RUNERR(mess1);` ("Out of Memory!", :219-221) | staticslib.c:90 `jsr _blitz_tok+0x80000000+TOK_localloc` | strings2lib.c:54-56 "len + 9 bytes are allocated ('allocnews: JSR (a6) localloc"

With the link-in directly behind the 16 bytes: newmem (a new bucket fails) and localstat (localloc fails) can raise "Out of Memory!" before the block is in the chain. Such an error finds A4 = the new frame, the places already 0 (clrloc ran first), and the chain still ending at the caller's block: nothing of this call is lost, and a handler sets A7 and A4 back over the frame. lastring of a string parameter can raise it behind the link-in: the block is in the chain with all places 0. Supposed (not in code): nothing else in the prologue raises an error; TRAP #4 is the debugger's procedure count only (debuglib.c:201-223).

### End Statement/Function, Statement Return, Function Return and AsmExit all pass endstate's code

> tokens2.c:231-243 eos_: `forblockend(FALSE); pokewd(0x4ef9); ... n->next = firstpend; firstpend = n; n->addr = pc;` | tokens2.c:562-566 endstate: `for (pend = firstpend; pend; pend = pend->next) L_(pend->addr) = pc; if (procdefer) procends(); if (proctraps) maketrap(5);` | tokens2.h:50 "eos - Statement/Function Return (also atokens \"AsmExit\")" | tokens2.c:256-262 stateret -> eos_, :265-275 funcret -> eval, eos_

All four jump to the pc where endstate starts its code, in front of procends, TRAP #5, freelast, UNLK a4 and the RTS. So "run the places, unlink" in the place of procends is reached by all of them, with the locals and the procedure's memory list still there (freelast comes behind, tokens2.c:578-580). The stack may be unbalanced there (a Return inside a For or a subroutine of the procedure); the places are addressed by A4, so that does not matter; UNLK a4 balances it.

### at the end of a Function the result must survive the deferred statements

> tokens2.c:521-548 procends: "Its result is in d0 or, a string, in the work area up to a3 with its length on the stack; the string base goes behind it for the strings of the statements"; `pokewd(0x2f2d); /* move.l base,-(a7) */ ... pokewd(savesbase2[0]); /* move.l a3,base */ ... tokejsr(recproc); ... pokewd(0x2b5f); /* move.l (a7)+,base */` | docs/blitz2/call-frames.md:427-429 "An exit that runs a Defer keeps D0, A4 and A5, the end of a procedure also A3" | notes lines 83-87 (the end of a block uses d1/a0 and `jsr (a0)`)

The inline code of the notes keeps d0 itself, but the routine it calls is a Basic statement that may change every register (call-frames.md:426). Today recproc saves D0 and A3 around the routines. The end of a procedure with places therefore needs d0 saved around the calls (a Function) and the string base moved (a string Function); the notes' "end of it: the places" does not say so.

### a Goto cannot leave a procedure

> programs/blitz2/src/compile.c:1394 `l->procnum = procnum;` and :1401-1405 `if (ref->procnum != l->procnum) { /* Bad Reference */ linenumat = ref->line; referr(); }`

A label and its references must be in the same procedure (or all in the main program), so no Goto skips endstate's code or enters a procedure behind the link-in.

### End, the debugger's quit and an assembler RTS do not pass endstate's code

> tokens2.c:1088-1097 doend: `forblockend(FALSE); rundefers(); tokejsr(endjmp);` (compile.c:748-752 rundefers: `if (errscope_defers()) tokejsr(recall);`) | libs/acidlibs/debuglib.c:636-640 `if (flagclr(7)) { ... BLITZ_ALIBJSR(TOK_endjmp, r); /* does not return */` | docs/blitz2/extensions.md:222-225 (ending by the debugger runs none) | tests/blitz2/defer-procedures.test.bas:94-103 `Statement dp_rts{n.l} ; an end of its own: its Defers have no end ... UNLK a4 / RTS` | docs/blitz2/call-frames.md:489-491 "A procedure in assembler that ends with its own RTS removes its frame first: UNLK a4 in front of the RTS"

End inside a procedure calls recall and jumps to the end code: all blocks must be run from the chain, the frame's included (the notes have this). The debugger's quit jumps to endjmp without recall: nothing runs, as documented today. An assembler `UNLK a4 : RTS` leaves the frame without endstate's code; the notes' rule (UNLK a4 in a procedure with a Defer also unlinks) covers the documented form, and the test dp_rts has the UNLK behind a Defer and inside an If. Supposed: an assembler exit that removes the frame without the mnemonic UNLK a4 (for example move.l a4,a7 / move.l (a7)+,a4 / rts) leaves ptop pointing into the freed stack; the next call at the same depth would then link a block whose head holds its own address. Today such entries are recognised by P < A7 and dropped (seterrlib.c header: "P < A7 a call that has ended").

### an error taken by a handler leaves the procedure without endstate's code

> docs/blitz2/call-frames.md:431-442 "At an error the chain is taken off from the top down to the handler that takes it ... The Defers among the entries run, the newest first, with the stack pointer of the error, so the frames and variables they read are still there ... Only then is the local memory of the procedures freed and the handler started" | seterrlib.c:236 `#define FRAMEA4 "20" /* a Defer's */`, :496 and :603 `move.l a4,FRAMEA4(a1)` | call-frames.md:425 "The routine gets A4 as it was at the Defer"

A deferred statement of a procedure addresses its locals by A4, so when the runtime runs the places of a frame that is not the running one (an error taken further out, End, Ctrl-C) it must load that frame's A4. Today the entry carries it. The notes say "no A4 in an entry" and a head of 4 bytes (the link): A4 is then only recoverable from the block's address, which works only if the head lies at a fixed distance from A4 (4 without, 12 with runtime error checking) and not behind N places. The notes do not say which end of the block the head is at.

### The runtime has no N for a frame's block

> notes line 50 "Head = 4 bytes: link to the block of the procedure further out", line 66 "End, Ctrl-C, an error without a handler: all blocks", line 63-65 "then all Defer blocks further in are run from the inside out" | tokens2.c:584 `p->linksize = locvaroff & ~3;` (the size of a frame exists only in the compiler and in the LINK instruction)

Inline code at the end of a block or procedure knows its constant range of places. The walks from the chain (End, Ctrl-C, an error) do not: procedures have different N, and nothing at run time holds it (the frame has no size field, and the locals follow the places directly, so a 0 does not end the block). This is a gap of the notes, not a fact of today's code: where the count of a frame's block comes from at run time is not stated. (Supposed.)

### the limit is LINK's word; the compiler does not check it

> main.c:209 `0x4E54, 0x0000, /* +216 linka4 link a4,#0 */` | tokens2.c:476 `linka4[1] = p->linksize;` | structs.h:175 `UWORD linksize; /* 6 link size (locvaroff & ~3) */` | main.c:292 `WORD locvaroff;` | parse.c:1521-1523 `varoff -= size; v->offset = varoff;` (no test) | libs/acidlibs/clrlib.c:25-28 "the compiler inserts clrloc only with a link size of 4..32768"

The largest frame is 32768 bytes. Neither fvaradd nor dimwit nor endstate tests locvaroff: beyond -32768 the WORD wraps silently and the offsets become positive (no error message exists for it; grep of locvaroff shows all its uses). A local costs at most 4 bytes (a NEWTYPE or array is a pointer, parse.c:1517-1519 `size = 4; if (...t->u.code < 256) size = t->size;`), so the limit needs about 8190 locals in one procedure. Supposed: a block of a few dozen bytes changes the result only for a procedure whose locals are within that distance of 32768 bytes, and such a frame does not fit the default stack of 4000 bytes anyway.

### the local offsets are fixed while the source is read; LINK's size only at End Statement

> tokens2.c:420-423 `op |= npars; pokewd(op); pokewd(v->offset);` (the parameter stores, in dofunc2) | tokens2.c:584-588 `p->linksize = locvaroff & ~3; ... if (procdefer && !p->linksize) p->linksize = (UWORD)-4;` and :617 `procfixer();` (patches the LINK) | compile.c:221-226 `dopass(); ... if (errscope.again) dopass();` | errscope.c passend: `return !errscope.any || (errscope.blocks == errscope.firstblocks && errscope.seterrs == errscope.firstseterrs && errscope.defers == errscope.firstdefers && errscope.gotos == errscope.firstgotos);` | errscope.h:131 `struct wordmap proctests; /* a bit per procedure: tests for the calls in it */` | stmts.c:819 `errscope_defer((UWORD)procnum);` | compile.c:717-718 `procnum = 0; procnum2 = 0;`

LINK's operand could take the block in the same pass (it is patched at the end), but the offsets of parameters and locals are poked from the first line of the procedure on, so "in front of the locals" needs the block's size in dofunc2, that is from the first pass, as the notes say. What the first pass keeps per procedure today is one bit (proctests), keyed by procnum, which counts the procedures in source order in every pass alike; a size or a count of places per procedure is not kept. The check of the passes compares program totals only. In the first pass the frame is smaller than later (no block), so offsets and code differ between the passes; each pass is a whole compile with its own pc, so that is how today's first pass already differs (errscope.h:50-51 "In the first pass ... nothing is removed").

### the set of locals is the same in the passes

> parse.c:1496 `v = (struct var *)addhere(last, NAMEOFF_VAR, len); /* create var */` (fvaradd, the only place a local gets its offset besides dimwit tokens2.c:2251) | stmts.c:806-824 dodefer (creates no variable: `errscope_defer(...); at = recregister(recdef, errscope_depth()); deferred(); pokewd(0x4e75);`)

Locals come only from names met in the source (fetchvar) and from Dim; the code that differs between the first and the later passes (registrations, removals) creates none. So locvaroff at End Statement differs between the passes exactly by the block's size. Not run, concluded from the code read. (Supposed.)

### what checks the stack, and the stack a program gets

> libcall.c:1168-1172 `void chkstak(void) { if (DEBUGGA_B && !makeexec) tokejsr(stchk); }` | callers: eval.c:5270 (procedure call), compile.c:1493 (Statement call), tokens2.c:154, :192 (On..Gosub, Gosub), :1858 (For) | libs/acidlibs/runerrlib.c:189-193 `tst.w _supernest; bne.w 1f; cmp.l _maxstack(pc),a7; bcs nostackerr` and :667 `maxstack = sp - stack + 1024;` | programs/blitz2/src/climain.c:42 `stack = cli ? (ULONG)cli->cli_DefaultStack * 4 : 4000;` | progmain.c:59 `stack = L_(progfile + 0x4a); /* do_StackSize */`, :69 `stack = 4000;`

The stack is checked only with runtime error checking switched on at that place and only in a run from the editor (not in an executable): in front of every procedure call, Gosub and For, A7 is compared with the lower end of the stack plus 1 KB; below it the error is "Out of Stack Space". The check stands in front of the call, so the frame of the called procedure (LINK, now larger by the block) goes into the 1 KB reserve unchecked. An executable has no check: a recursion that is deeper than the stack overwrites memory, with or without the block. The stack is the Shell's (cli_DefaultStack * 4, 4000 bytes by default) or the icon's do_StackSize.

### the bytes of a call today and with the block

> tokens2.c:374 `locvaroff = chklayout ? -8 : 0;` | tokens2.c:475-489 procfixer: LINK only `if (p->linksize)`, else `p->pc = at + 16;` (no frame) | tokens2.c:586-588 `if (procdefer && !p->linksize) p->linksize = (UWORD)-4;` | docs/blitz2/call-frames.md:27-34 (the table: 4(a4) return address, (a4) caller's A4, -4, -8 the heads) | tokens2.c:597-612 (4 bytes per string parameter removed at the end) | tests/perf/budgets.txt:1366 `bmath.plocal 331 391.5 plocal{a} (a Statement with two Long locals: link, clrloc)`

Computed from the code, not measured: a call takes 4 bytes (return address) for a procedure without parameters and locals and without runtime error checking; 8 + the locals rounded up to 4 with a frame; 16 + the locals with runtime error checking (the two heads); plus 4 per string parameter and whatever registers the caller saves (movem). A procedure with a Defer and no locals has a frame of 4 unused bytes today (linksize -4), and its Defer entries lie in seterrlib's store, not on the stack. With the block a call of a procedure with a Defer takes 4 + 4N bytes more on the stack (the 4 unused bytes of today go), in every recursion level, and clrloc clears 1 + N longs more (28 cycles per long, clrlib.c:34-36). Procedures without a Defer, and so bmath.plocal, are not touched.

## SetInt routines and the chain

All findings are read from the code; nothing was run in the emulator. Q1: with runtime error checking an error in a SetInt routine, or in a procedure it calls, goes on at the routine's `jsr gouse` with A7 as at its TRAP #2, A4 and A5 as at the error; the rest of the routine and the procedure's whole end (Defers, TRAP #5, freelast, UNLK, unlink) are skipped, and the debugger can go on afterwards. That end also runs when debuglib's TRAP #2 skips the routine before `newint` has loaded A5, so the save/restore of ptop works only if the plan names this: the restore must stand behind that label, the saved value above gosup's 24 bytes, and `ptop(a5)` is not addressable on the skip path. Without runtime error checking there is no error path (no gosup; the trap ends in exec), so the end always runs. Q2: the program runs on to its next TRAP #1 in user mode, then rundebuglib shows the requester and calls endjmp: only the finits run, neither recall nor final; under the debugger the program can continue. Q3: a procedure that ends normally writes back the ptop it read, and interrupts nest, so the interrupted chain is the same at every instruction of link, Defer, block end and unlink; the exceptions are a Gosub block from the store and End/Ctrl-C in the routine, where today's seterrlib does nothing on the system stack. Q4: the debugger has no jump and no leave-procedure, only SKP, which goes to the next statement record in code order. At a Defer that is harmless; at Next (tested in loops.drv) or End Statement it passes the block end or the unlink, and constant shared places then have no equivalent of today's depth check. debuglib's `direrr` resets A7 after an error in an EXC/EVL line without knowing ptop, so ptop can point into a dead frame; this breaks the link code as noted. A direct line knows only the line, the variable lists and the mode, and learns of seterrlib through its LIBF_USED flag: its ClrErr and its Gosub to a subroutine with a Defer would need places it does not have. Q5: choose runs in supervisor mode with the registers of the error (d1 lost), final/start/release in user mode, live in the mode of memlib's caller; none can rely on the A5 register (libraries change it), only on seterrlib's PROGA5. Q6: rithreadlib's CreateThread runs Basic code in a second process with the program's A5, and deflibs expose AddIntServer_, SetIntVector_, AddTask_, CreateNewProc_ and AddICRVector; dhandlerlib's process and server run no Basic code. The coordinator must decide how the plan names: the SetInt skip path, direrr, SKP over a block end, Gosub/End in a SetInt routine, direct-mode ClrErr/Gosub, and second tasks.

### code of a SetInt routine, both layouts

> programs/blitz2/src/stmts.c:852-879: `pokel(L_(intstart0));` (movem.l d2-d7/a2-a4,-(a7)), `if (chklayout) { suba.l a4,a4 ; link a4,#-8 ; clr.l -4(a4) ; clr.l -8(a4) }`, `tokejsr(gosup); maketrap(2); ... intcleanat = pc; pokel(0x4e42); pokewd(intlevel);`, then `tokejsr(newint);`. programs/blitz2/src/tokens2.c:1159-1179: `maketrap(3); L_(intcleanat) = pc; tokejsr(gouse);` ... `tokejsr(oldint)` ... `pokel(0x4fef000cUL); /* lea 12(a7),a7 */ pokel(tl(intfin)); pokel(0x70004e75);`. libs/acidlibs/intlib.c:145,222: `AddIntServer(...)` in both the Amiga and the Blitz mode lists.

Without runtime error checking: movem, newint, body, oldint, movem back, moveq #0,d0, rts. With it (chklayout, also behind RunErrsOff): movem, root frame (12 bytes), gosup (24 bytes of vectors on the stack), TRAP #2 + long (address of the end) + word (level), newint, body, TRAP #3, [end label] gouse, oldint, lea 12(a7),a7, movem back, rts. Blitz mode and Amiga mode differ only inside intlib; the compiler's code is the same and both are interrupt servers.

### after a runtime error the program goes on at the routine's end label, with A7 of its TRAP #2

> libs/acidlibs/rundebuglib.c:204-215 (more2): `move.l _intsp,a1 / move.l -(a1),a0 / st 4(a0) / move.l -(a1),a7 / move.l a1,_intsp / move.l (a0),a0 / jmp (a0)`. libs/acidlibs/debuglib.c:389-399 (mytrap0, supervisor): the same six instructions. libs/acidlibs/errtraplib.c:212-213: `btst #5,(sp)` / `bne.s insuper` (the hook `choose` is not asked in supervisor mode). docs/blitz2/call-frames.md:185-188: the frame is removed by size because "A4 is still that procedure's frame".

An error in the routine or in a procedure it calls: the message is kept, the routine is marked "never again", A7 becomes the stack pointer stored at TRAP #2 (gosup's 24 bytes on top, then the 12 bytes of the root frame, then the movem) and the program jumps to `jsr gouse`. A4 and A5 are those of the error (A4 can be the procedure's frame); the movem at the end restores A4. Skipped: the rest of the routine, TRAP #3, and of the procedure its Defers (procends), TRAP #5, freelast, UNLK a4 and the rts - so the planned unlink is skipped too and ptop points into the system stack until the routine's end puts it back. The end (gouse, oldint, lea 12(a7),a7, movem, rts) runs in every such case.

### the end of the routine also runs when nothing of the routine ran, before newint has loaded A5

> libs/acidlibs/debuglib.c:254-262 (mytrap2): `tst.w 4(a0) / bmi.w 1f / move.w _intsoff(pc),d0 / beq.w 2f / 1: move.l (a0),2(a7) / rte`. libs/acidlibs/rundebuglib.c:147-159: `tst.w 4(a0) / bmi.s 2f` ... `2: move.l (a0),2(sp) / rte`. stmts.c:871-879: gosup, TRAP #2, then `tokejsr(newint)`. libs/acidlibs/intlib.c:192-195: `blitz_globals = inta5;` (newint is what makes A5 the program's). libs/acidlibs/runerrlib.c:568 (gouser): `lea 12(sp),a1` reads the six vectors directly at the top of the stack. stmts.c:52: the movem saves d2-d7/a2-a4, not a5.

Three ways reach the end label: the normal one, the error (A7 of TRAP #2, A5 as at the error), and the skip by TRAP #2 (debugger has interrupts off, or the routine is marked never again) - there newint has not run and A5 is not the program's. So "keeps ptop on the stack at the start and puts it back at its end" holds only if (a) the restore stands behind the end label, (b) the saved value lies above gosup's 24 bytes (pushed before `jsr gosup`, or in the root frame), since gouse expects the vectors on top, and (c) ptop is reachable on the skip path: `ptop(a5)` is not, before newint. A save written only behind newint is not there on the skip path, and the restore would then write an unset value through a foreign A5. (Supposed: exec calls a server with A5 = is_Code.) Today's code reaches rectop by absolute address (tokens2.c:417-419 `cmpa.l top,a4`).

### without runtime error checking there is no error path out of the routine

> stmts.c:860-877: gosup and TRAP #2 only `if (chklayout)`. libs/acidlibs/runerrlib.c:507-508: "exec passes only a trap of user mode to tc_TrapCode; one in supervisor mode (an interrupt) is a dead end". openspec/changes/defer-in-setint/design.md section 4: "Without checking such an error ends in exec, as today."

In that layout the routine's end is passed by only when the machine stops, so a procedure called by the routine always reaches its own unlink and ptop is balanced even without the save. The save around the routine matters only with runtime error checking.

### after an error in a SetInt routine the program runs to its next TRAP #1 in user mode, then only the finits

> libs/acidlibs/rundebuglib.c:171-181: `tst.w _errpend / bne.s doerr` ... `btst #5,(sp) / bne.s 1f / move.l _errmsg,d0 / move.l #_printerr,2(sp) / rte`; :252-254: `AutoRequest(...); BLITZ_ALIBJSR(TOK_endjmp, r);`. libs/acidlibs/exitslib.c:55-59: `move.l stack(pc),sp / addq.w #8,sp / move.l cleanup(pc),a0 / jmp (a0)`. programs/blitz2/src/tokens2.c:1094-1096: `rundefers(); tokejsr(endjmp);` stands only at End. libs/seterrlib/seterrlib.c:308-311 (recfinit): `lea sentinel(pc),a1 / bsr.s settop` - nothing runs. libs/acidlibs/debuglib.c:644-647: `if (flagclr(6)) { arg = (ULONG)supertext; callhandler(superhandler, &arg); }`. openspec/specs/compiler/scope-cleanup/spec.md:247-250: the open Defers MAY be left without running.

Executable: the interrupt returns, the interrupted statement and everything up to the next statement record in user mode still run (in a section behind RunErrsOff there is no TRAP #1, so more); then the requester, endjmp, the finits. Neither recall nor final runs; seterrlib's finit only empties the chain. Debugger: flag 6 is served at the next TRAP #1 in user mode (superhandler) and the program can be continued there, the routine never running again - so ptop must already be right at the routine's end; the Defers of the procedure that was left are dropped.

### a procedure with a Defer called by a SetInt routine leaves the chain of the interrupted program as it was, at every instruction

> design-notes.md:90-91: `move.l ptop(a5),head(a4) ; lea ..(a4),a0 ; move.l a0,ptop(a5)` and `move.l head(a4),ptop(a5)`. libs/acidlibs/clrlib.c:38-44: `lea 4(sp),a0 / suba.l a1,a1 / 1: move.l a1,(a0)+ / cmpa.l a4,a0 / bcs.s 1b` (the whole frame is 0 before anything leads to it); tokens2.c:463-464: `pokel(tl(linka4)); tokejsr2(clrloc);` always together. errtraplib.c:212-213: no `choose` in supervisor mode.

Concluded from the planned code, not measured. The called procedure reads ptop, works only in its own frame, and its unlink writes back exactly the value it read; an interrupt completes before the interrupted code goes on, nested ones in reverse order. Between the two moves of the program's link the interrupt sees the old ptop and restores the old ptop; a Defer is one move into a place the interrupt does not touch; at the end of a block the routine's address is in d1 and the place is private to the frame; unlink is one instruction. No error walks the chain from supervisor mode. The case that is not covered by this is the error in the routine (Q1). (Supposed.)

### a Gosub block from the store, End and Ctrl-C reached in a SetInt routine

> libs/seterrlib/seterrlib.c:240-245 (UNLESS_SYSTEM): `movea.l 4.w,reg / cmpa.l 58(reg),sp / bcs.s on / cmpa.l 54(reg),sp / bhi.s on`; :844-846 (recall): UNLESS_SYSTEM then `rts`; :770-772 (callends) the same. programs/blitz2/src/tokens2.c:1090-1096: End has no test for a SetInt routine (`forblockend(FALSE); rundefers(); tokejsr(endjmp);`). docs/blitz2/call-frames.md:306-309: on the system stack "no routine of seterrlib changes the chain". design-notes.md:53-56 (the store, P = A7+K, compare with the newest).

The notes cover the procedure called by a routine, not these. A subroutine with a Defer reached by Gosub from a routine would take a block from the shared store while the program may be in the middle of its own change of the store (several instructions, not one), and its P is a system stack address next to the program's P values. End or Ctrl-C (recctrlc) in a routine would run "all blocks" of the interrupted program in supervisor mode. Today each of these does nothing on the system stack; the plan has to say that this stays so, or what happens instead. Also: a Defer outside every block in such a subroutine is one move into the main program's block at A5 if it got no store block.

### the debugger has no jump and no leave-procedure; SKP goes to the next statement record in code order

> programs/defaultdbug/src/core/dbgcore.c:306: `"BRK", "STP", "OVR", "SKP", "TRC", "RUN", "<<", ">>", "EXC", "EVL"`. libs/acidlibs/debuglib.c:664-669: `WORD dist = *(WORD *)(trappc + 6); if (dist) { trappc = trappc + dist - 10; break; }`. programs/blitz2/src/compile.c:1109-1110: `W_(prev + 6) = (UWORD)((prev == skiprec ? skipat + 2 : here) - prev);`. debuglib.c:637-640: flag 7 calls endjmp directly.

Ways past code: SKP (all code between this statement's TRAP #1 and the next record in the code is not executed), the end by the debugger (endjmp, only finits; docs/blitz2/extensions.md:224-225 says none runs), and the error of a direct line (direrr, next finding). Label lines, line ends and some assembler lines have no record (undodebug); End Statement, Next, End If, Return have one.

### SKP at a Defer is harmless

> programs/blitz2/src/compile.c:1698-1703: "Its record is no part of the chain of records: its Skip goes behind it, where the caller puts the end of the routine, and that of the Defer to the next statement"; :1727-1731: `W_(cont_pc + 6) = (UWORD)(pc + 2 - cont_pc); cont_pc = rec;`. tests/debugger/scripts/defer.drv:127: "SKP goes on behind it, RUN: the older one runs".

SKP at the Defer statement skips its whole code (today the recdef call, planned the one move and the bra): the Defer is not entered, its place keeps what it had. SKP at the deferred statement while it runs at a block end goes to the routine's rts; its place is already cleared.

### SKP at Next or another block end passes by the code of the block end

> tests/debugger/scripts/loops.drv: `log "SKP on the body and on Next, then behind the loop"` / `wgad 4` / `wgad 4` / `dbgtext "For k=1 To 5"` (a tested behaviour, #1440). debuglib.c:664-669 (skip by distance). libs/seterrlib/seterrlib.c:58-59: "recset, recdef, recclh, recend what lies deeper than d, left by a For without Pop For or an On..Goto" (the runtime check that tidies up today). design-notes.md:31-36: blocks beside one another share places; no comparison at run time.

SKP at Next (likewise End If, Wend, Until, End Select, Return) goes on behind the block without running the Defers of the pass or block. Today the entries stay with their depth and the next statement of a smaller depth takes them off and runs them. With constant shared places nothing notices: a stale routine stays in its place, and then (supposed, from the notes) a Defer of a block beside it overwrites it without running it, or the end of that other block, or of the procedure, runs it. The compiler cannot know it as it knows a Goto out of a For: SKP happens at run time. The frame is still valid in these cases, so it is a question of which Defer runs when, not of memory.

### SKP at End Statement passes by the end of the procedure

> programs/blitz2/src/tokens2.c:546-551 and 571-574: endstate emits `procends()`, `maketrap(5)`, freelast, `pokewd(unlinka4[0])`, then `normret()` - all inside the code of the End Statement statement. compile.c:1106-1110: the skip distance of a record is set by the next `debugstuff`, whatever statement that is; cont_pc is reset only at compile.c:726.

Concluded from the record chain, not run: the record of End Statement is linked to the next record in the code, the first statement behind the procedure's text. SKP there goes on in that code with the frame still on the stack and A4 the procedure's; Defers, TRAP #5, freelast, UNLK and the planned unlink are skipped, so ptop keeps pointing at the block in that frame. The frame is not released, so the block stays readable until the stack is cut above it. (Supposed.)

### an error in a line of EXC/EVL resets A7 without knowing ptop

> libs/acidlibs/debuglib.c:336-360 (direrr): `move.l a4_(pc),a0` ... `1: move.l -4(a0),d0 / cmp.l a7,d0 / bcs.s 3f / cmp.l dira7(pc),d0 / bcc.s 3f` ... `move.l (a1),-4(a0)` ... `2: move.l dira7(pc),a7 / move.l dirproc(pc),a0 / move.l a0,_procsp / move.w dirnest(pc),4(a0) / bra.w dirdone`; its comment :327-335: "The lists ... exist only in a program with the port's call frames, which is not known here". libs/seterrlib/seterrlib.c:49-50: "P < A7  a call that has ended" and :60-61: "Entries of calls that have ended, by an RTS of the program, go first and without running". design-notes.md:90: the link has no test of ptop.

EVL of a Function, or EXC of a Statement or Gosub, that raises an error inside: direrr takes the Gosubs and For loops of the line out of the lists of the stopped frame, sets A7 back to its value before the line and ends the line. The procedure's end never runs. Today that costs nothing: the entries have P < A7 and are dropped at the next operation. In the noted structure ptop stays pointing at a block in the released part of the stack; the next procedure links its block to it (`move.l ptop(a5),head(a4)`), new frames overwrite it, and End, Ctrl-C or an error follow a link through overwritten memory. debuglib knows -4(a4)/-8(a4) of the stopped frame but not ptop (at A5 of a program whose layout it does not know). The same for a block of the store left by a Gosub of the line (P < A7). The plan needs a named place where a ptop below A7 is noticed or put back.

### what a direct line compiles for ClrErr, Return, Goto and a block, and how it knows seterrlib

> programs/blitz2/src/stmts.c:219-227 (hasrecords): `if (!dirmode) return errscope_handlers(); bl = findlibnoerr(seterrlib); return bl && (bl->flags & LIBF_USED);`; :234-237: `return dirmode ? hasrecords() : errscope_tests((UWORD)procnum);`; :670-678 (doclrerr): `if (hasrecords()) clearhandler(); else tokejsr(clrerr);`. programs/blitz2/src/errscope.h:51-52: "outside a compile (a line of direct mode) nothing is removed; outside a compile depth and bytes are 0". programs/blitz2/src/b2api.h:509-522: struct b2direct has line, locals, globals, blitzmode, ret, code, error. asmlibs.c:1302-1305: `if (dirmode) { l->flags &= ~LIBF_USED; dirliberr(); }`. stmts.c:778, 810; tokens2.c:1092, 1778, 1845: SetErr, Defer, End, Next, For are refused. docs/blitz2/call-frames.md:322-327. tests/debugger/scripts/*.drv: `wstr 1 "Gosub twice"` (4 times), `"Gosub bad"` (2).

The line is compiled with no data of the program's compile: only the variable lists and the mode; the one fact it has is that seterrlib is in the program (LIBF_USED), and it can call only libraries the program has. Today: ClrErr calls recclr/recclh with d = 0, K = 0 and removes none of the program's handlers; a block in the line and a Goto remove nothing; Return takes recret/recdrop ("Return without Gosub" with checking). Against the notes: (1) a block in the line needs no place, since Defer and SetErr are refused there - confirms. (2) ClrErr "of its own block" would need the place of the handler of the block the program is stopped in - not known; it works only if the plan says that a direct ClrErr keeps removing none. (3) Return and Pop Gosub compare A7 with P at run time and need no place, but whether the program has the store is not errscope_tests here, only the library flag; a store kept in inline code or at A5 is invisible to the line. (4) A Gosub from the line to a subroutine with a Defer is tested: whether that subroutine has a block from the store was decided by the program's compile from its own Gosubs; the line cannot supply places or a block.

### newtrap and the hook (choose): supervisor mode, registers of the error, A5 not to be trusted

> libs/acidlibs/errtraplib.c:209-223: `cmp.l #32,(sp) / bne.s chain / addq.l #4,sp / btst #5,(sp) / bne.s insuper / move.w d1,_ernum / move.l _erhook(pc),d1 / beq.s nohook / pea hooked(pc) / move.l d1,-(sp) / rts`; :184-187: "in supervisor mode: d0 = the message, usp = the stack of the error; result d1 ... It keeps everything else". libs/seterrlib/seterrlib.c:863-866 (choose): `movem.l a0-a1,-(sp) / move usp,a0 / movea.l data+TOP(pc),a1`; :885: `move.l 14(sp),d1` (the PC of the frame). :280: `move.l a5,PROGA5(a3)` (init); :922-924: "a5 may be any at the error" / `movea.l data+PROGA5(pc),a5`. libs/acidlibs/2dlib.c:772 `move.l d1,a5`, scrolllib.c:735 `lea 142(a5),a5`.

choose is called by newtrap as the task's trap handler: supervisor mode, on the supervisor stack, return address then SR and PC of the TRAP #0; d0 = message, d1 free, every other register as at the error, the program's stack pointer in usp; interrupts are not masked. It is called only for a TRAP #0 of user mode. Libraries use A5 (and A4) as work registers, so a block "at a fixed offset from A5" and `ptop(a5)` can be read there only through the A5 that seterrlib's init stored (PROGA5), never through the register; today choose reads only pc-relative data.

### final and start: user mode, stack pointer of the error; start does not always load A5

> libs/seterrlib/seterrlib.c:935-938 (final): `bsr.s leave / move.l data+AGAIN(pc),-(sp) / rts`; :949-957 (start): `lea data(pc),a1 / movea.l TAKER(a1),a0 / cmpa.l TOP(a1),a0 / beq.s took / bsr.s leave`; :958-979 (took): `move.l (a0),sp / move.l d0,MSG(a0) / move.l d0,LASTMSG(a1) / move.l ROOT(a1),a4` ... `jsr 16(a1)` (release) ... `jmp (a0)`. errtraplib.c:229-231: `move.l d0,_ertext / move.l d1,2(sp) / rte`.

newtrap returns (RTE) to start or final: user mode, A7 of the error, registers of the error except d1. final goes through leave, which loads A5 from PROGA5. start skips leave when the taker is already the newest entry and then reaches the handler with A5 as at the error; A4 is always loaded from ROOT. Code that unwinds blocks at A5 from start must load A5 itself on every path.

### live and release of memlib

> libs/acidlibs/memlib.c:179-183 (err1): `move.l _memlive(pc),d0 / beq.s 1f / move.l d0,a0 / jsr (a0)`; :537-539 (setlive): `move.l a0,_memlive / rts`; :512-524 (release): `move.l a2,-(sp) / movea.l a0,a2 / 1: move.l _firstdata(pc),d1` ... `bsr.w _freelast`; :499-509: "in user mode on the handler's stack ... Keeps d0 and d2-d7/a2-a6". libs/seterrlib/seterrlib.c:904-918 (live): UNLESS_SYSTEM then `lea 12(sp),a0 / tst.w MODE(a1) / ... / bsr.w find`; :966-971: `suba.l a0,a0 / jsr 16(a1)`.

live is called from inside memlib's err1, in the mode and with the registers of whoever asked for memory (a library, with its own A5 possibly; supervisor mode in a SetInt routine, where it answers 0); it may change d0 only and today reads only seterrlib's data and the stack pointer. release is called by took in user mode, on the handler's stack, A4 = ROOT, a0 = 0; it uses only memlib's own data. setlive and sethook are called once from seterrlib's init in user mode. None of them reads at A5 today.

### rithreadlib runs Basic code of the program in a second process with the program's A5

> libs/userlibs/rwe/rithreadlib.c:5-8: "CreateThread name$,address   a new DOS process (CreateNewProc) that runs the Blitz code at `address`"; :26-32: "a4 = a3+4096, a0 = address, and jumps to the address ... The thread shares the program's globals (a5)." tests/bug-orig/rwe/rithreadlib-shared-start-state.test.bas:14-15: `CreateThread "bugorig-one",?codea` / `CreateThread "bugorig-two",?codeb`. docs/blitz2/extensions.md: no limit on threads is listed (grep for thread, task: only line 383, the debugger).

The only library that starts a task for Basic code. Such code runs preemptively beside the program, not nested like an interrupt: two tasks that link and unlink through the one ptop can leave a block out of the chain or a link to a frame that is gone; a Defer in main-program code run by the thread is a move into the program's block at A5. Today's seterrlib is not safe there either (its P/A7 comparisons take the thread's stack for the program's, and the system stack test does not apply), so it is an existing, unwritten limit whose failure changes shape.

### interrupt servers and tasks a program can set up itself; the debugger's own

> libs/deflibs/execlib.c:44-45,64: `SetIntVector_`, `AddIntServer_`, `AddTask_`; libs/deflibs/doslib.c:46,103: `CreateProc_`, `CreateNewProc_`; libs/deflibs/ciaalib.c:32, ciablib.c:32: `AddICRVector_a/_b`. libs/acidlibs/dhandlerlib.c:15,23-26: starts the process "Blitz ][ Debug Proc" and "installs check_c as vertical blank server (intlib SetInt, $8035: level 5)". programs/defaultdbug/src/main.c:10-13: "the handlers run in the program's task with its a4/a5". openspec/changes/defer-in-setint/design.md, decision 3: "an interrupt server of the program's own, which is not from SetInt".

A program can install Basic code as a server or task through the OS calls; no test or site example does (grep of tests/ and site/ for these names in .bas files: only the rithreadlib test). A server of the program's own has no root frame, no gosup and no save of ptop: a procedure with a Defer called from it is balanced when it ends normally, and an error there ends in exec. dhandlerlib's process and its server run library and debugger code, no Basic; EXC/EVL lines run in the program's task (debuglib.c:648-661).

## The tests that read the structure of today

Nothing was built or run; everything is from reading the sources (no file written; scratch dir unused). Only ONE test reads the records or calls a seterrlib token directly: defer-setint-steps (TokeJsr $d807 and offsets 0/4/6/8/16 of a record); it must be rewritten whole. Four tests hard-code the 260-byte AllocMem of a block of eight records and the counts that follow from it (defer-memory, defer-memory-handler, defer-memory-reported, seterr-records); their numbers, and for defer-memory-handler the whole scenario (a Statement recursion that runs out of entries), do not survive a structure in which a procedure or main-program Defer never allocates. seterr-setint-calls, seterr-calls-check, seterr-rerun, seterr-release, memlib-free-seterr and memlib-err1-null-list-deep read no record and call no token: they are behaviour only and stay valid as they are. Three existing expectations contradict the notes as written and need a named rule: (1) defer-blocks `in_handler` expects "h.AB/", i.e. a Defer in a handler body runs BEFORE one that stands behind End SetErr in the source - order of execution, not of source position, and the handler body is not in the notes' list of exceptions; (2) defer-calls `registers_block`/`registers` expect that an end of a block or a Return with nothing to run changes NO register and that D0 survives a Defer that runs - the notes' inline code uses d1 and a0 and saves no d0; (3) defer-setint expects that the Defers of a Statement called from a SetInt routine do not run (ri = 0), and the site documents that - with the block in the frame they would run. Every test case of the BASIC test model is a Gosub subroutine, so nearly all Defer tests exercise the 'store of 8 blocks' path, not the fixed block at A5; the A5 path is covered only by the separately compiled data sources (defer-source-end, defer-errors children, seterr-records/handler.bas, seterr-rerun/child.bas, tests/debugger/defer.bas, the site examples). No test, budget or tool checks cycles of Defer/SetErr (tests/perf has neither); cycles exist only as text (site internals page table, archived design.md). Sizes: no test asserts an absolute executable size; seterr-records `empty` compares two sizes and searches an executable for two instructions of seterrlib (runtime_found), which depends on that code staying. memory_a500 (tests/memory/budgets.txt) depends on the size of blitz2/TED, which embeds compilerlib.big with seterrlib.obj (1780 bytes today). Prev comparison: the last two changes listed 335 and 209 intended entries (libs/seterrlib/seterrlib.obj, every blitz2_defer_*/blitz2_seterr_* source, 25 CD sources with SetErr, 39 site examples, examples_a1200:errhandler); the same set changes again. Lost/twice/collision: well covered for blocks, calls, procedures, errors, End and interrupts by exact order strings and counts; NOT covered are a collision between a For left by Goto and a later sibling block with a Defer, the order of such a left Defer against a later Defer of the block around it (defer-for-left `later_seterr` accepts both orders), and (as far as read) a procedure whose only Defers stand in a local Gosub subroutine. Coordinator must decide: the three contradictions above, when a Gosub call takes its block (at the Gosub or at the first Defer/SetErr - decides seterr-records `no_memory` at=8 and defer-memory n8=0), and the size/granularity of the AllocMem beyond the store (the tests filter on one constant size).

### defer-setint-steps reads rectop and the record layout directly; the only test that does

> tests/blitz2/defer-setint-steps.test.bas:41-42 `.st_top / TokeJsr $d807`; :70-76 `MOVEA.l st_top+2,a0 / MOVEA.l 4(a0),a1 / MOVE.l (a1),d0 / CMP.l (a0),d0 / MOVE.w 6(a1),d0 / CMP.w 8(a0),d0` (rectop: P at 0, newest entry at 4, d at 8; record: P at 0, d at 6); :87-107 walk: `CMPI.l #-1,d0` (sentinel P), `CMP.w 6(a1),d2`, `CMPI.w #1,4(a1)` (kind), `TST.l 16(a1)` (routine), `MOVEA.l 8(a1),a1` (entry before); :116-139 saves and compares (a0),4(a0),8(a0),4(a1),8(a1),16(a1) around `JSR st_int`; :225-227 `!Check{k>1000,"steps"}`, `!Check{x>0,"head_being_written"}`, `!Check{z>8,"more_than_eight"}`. Only hit of a seterrlib token in all tests: grep `tokejsr` + `$d8` gives this one line.

The trace handler walks the chain at every instruction: sentinel, P never falls, d never grows in a call, kind <= 1, a handler has an address, at most 30 entries; then runs a subroutine with Defer/SetErr/ClrErr/Gosub/Pop Gosub in supervisor mode and checks that six values of head and newest record are unchanged. With no records, no rectop, no d, no kind and no next/prev every line of st_step is void. What the test proves (structure complete at every instruction; nothing changed on the system stack; n = plain) needs a new walker over the new structure (chain of frames, store blocks, block at A5); `x>0` (head being written) and `z>8` (more than eight entries) are defined on the old head and the old store.

### Four tests filter AllocMem on 260 bytes and assert counts of blocks of eight records

> tests/blitz2/defer-memory.test.bas:51 `CMPI.l #260,d0 ; a block of eight records`, :91-92 `!CheckEq{n8,0,"blocks_for_eight"}` `!CheckEq{n20,2,"blocks_for_twenty"}`, :119 `!CheckEq{n,1,"blocks"}` (case below_handler: 11 Defers + 1 handler in one call), :145-146 `!CheckStrEq{t$,"8h.7654321","order"}` + "Out of Memory!" (case no_memory: handler + 8 Defers in one If). tests/blitz2/defer-memory-handler.test.bas:57 `CMPI.l #260,d0`. tests/blitz2/defer-memory-reported.test.bas:36 `CMPI.l #260,d0`, :10 `!CheckEq{l,9,"at_once"}`. tests/blitz2/seterr-records.test.bas:78 `CMPI.l #260,d0`, :134-135 n8=0/n20=2, :171 `!CheckEq{at,8,"level"} ; 1 of the case and 7 of the calls`, :200 `!CheckEq{n,0,"blocks"}`. Today's source of the number: libs/seterrlib/seterrlib.c header `The first eight are part of the library, further blocks of eight come from AllocMem, with a link of their own in front` (8*32+4 = 260).

The patched AllocMem recognises the library's allocation only by its size 260. In the notes the size of a Gosub block is 'known to the compiler', so it differs per program, and how many AllocMem calls 12 further Gosub calls make (one each, or groups) is not said: n20=2 cannot be kept or replaced without that. defer-memory `below_handler` (12 entries in ONE call -> 1 AllocMem today) and `no_memory` (9 entries in ONE call -> Out of Memory at the 8th Defer) lose their basis: in the notes one call has one block whose N 'is always enough', so one call never allocates for its own entries. What survives in substance: 8 Gosub calls need no memory (holds only if the case's own call takes no block, see next finding), a call beyond the store needs AllocMem, and a Defer that gets none runs at once and raises Out of Memory.

### defer-memory-handler: the scenario is a Statement recursion that runs out of entries

> tests/blitz2/defer-memory-handler.test.bas:17-26 `Statement dy_open{n.l} ... Defer dy_shut{n} / dy_open{n+1} / End Statement`; :72-79 three `Defer dy_none{}` and a SetErr `; the fourth of the eight without a block`; :94-98 `!CheckEq{ok,5,"opened"}` `!CheckStrEq{h$,"43210","closed"}` `"Out of Memory!"`. Spec: openspec/specs/compiler/scope-cleanup/spec.md:304-310 `Requirement: No memory for a Defer ... Scenario: An allocation fails in a recursion - WHEN each call of a recursion opens a file and executes a Defer that closes it, until an allocation for a Defer fails`. Notes: `Statement/Function: in the frame of the call ... No allocation ever; recursion and interrupts get their own.`

The recursion ends today because the 9th entry (3 Defers + handler + 5 dy_shut) gets no memory; that is the only thing that stops it (ok=5). With the block in the frame no Defer of a Statement ever fails for memory, so dy_open recurses until WriteFile fails or the stack ends. The test has to move to a Gosub recursion to keep the spec scenario; the spec scenario text itself ('each call of a recursion') still fits a Gosub recursion.

### When a Gosub call takes its block decides seterr-records no_memory and the 'eight need no memory' checks

> shared/basictest/macros.bas:17-21 `Macro TestCase / Dc.l tc_end_`@ / .tc_`1 / If TLCase("`1")=0 Then Return`; tests/README.md:973 `A case is a subroutine the driver calls (Gosub)`. tests/blitz2/seterr-records.test.bas:141-175: case with its own SetErr, then `.nm_sub ... SetErr ... If lvl<40 Then Gosub nm_sub`, checks `at=8 ; 1 of the case and 7 of the calls`, `sv=sq(7)`. tests/blitz2/defer-memory.test.bas:77-80 `For k=1 To 8 ; eight need no memory / lvl=20-8 / Gosub bl_sub` with n8=0; the case `blocks` itself executes no Defer.

Every case is itself a Gosub call. If a call takes its store block when its first Defer/SetErr executes, the counts stay: case (1) + 7 calls = 8 in no_memory, and 8 calls of bl_sub with none for the case in defer-memory `blocks`. If the block were taken at the Gosub (for any call that 'can' run a Defer), the case call takes one too: n8 would be 1 allocation instead of 0, and in no_memory the error would be raised at the Gosub one level earlier (at=7). The notes do not say which; the spec wording ('When a Defer cannot get memory for its entry, it SHALL run its statement at once') fits only the first. Read: the tests; concluded: the effect. (Supposed.)

### A Defer in a handler body must run before a Defer that stands behind End SetErr

> tests/blitz2/defer-blocks.test.bas:309-325 `If 1 / SetErr / Defer db_run{"A"} / t$=t$+"h" / Goto ih_on / End SetErr / Defer db_run{"B"} / MOVEQ #0,d0:TRAP #0 ... .ih_on / t$=t$+"." / EndIf ... !CheckStrEq{t$,"h.AB/","order"}`. docs/blitz2/extensions.md:176,190 `A Defer in a handler belongs to the block of its SetErr.` / `The Defer executed last runs first.` Spec scope-cleanup/spec.md:23-25 scenario `A Defer in a handler`. Notes: `the Defers directly in a block have consecutive places ... run what is in them from the top down`; exceptions listed: backward Goto/On..Goto, For left by Goto, Defers outside every block.

B executes first, then the error enters the handler, which executes A; at the EndIf A runs, then B. In the source A stands before B, so with consecutive places in source order A has the lower place and 'from the top down' gives B then A: "h.BA/". A handler body always executes after code that follows it in the source, without any backward Goto, so it is a fourth case in which source order is not execution order; the notes do not name it. It works if the plan names it (e.g. the Defers of a handler body get the places behind the other direct Defers of the block, or are entered by the search).

### Ends of blocks and Return must change no register when nothing runs, and keep D0 when a Defer runs

> tests/blitz2/defer-calls.test.bas:278-285 `If 1 / Defer dl_run{"A"} / MOVE.l #$12345678,d0 / EndIf / MOVE.l d0,dl_regs / !CheckEq{Peek.l(?dl_regs),$12345678,"d0"}`; :286-298 block with `If n / Defer dl_run{"wrong"} / EndIf / SetErr ... End SetErr / MOVEM.l dl_in,d0-d7/a0-a3/a6 / EndIf / MOVEM.l d0-d7/a0-a3/a6,dl_regs` and `!CheckEq{dl_bad{?dl_regs,?dl_in},0,"handler_only"}`; :250-262 the same for Return (`no_defer`, `handler_only`); :34-40 dl_bad compares all 13 longs (d0-d7, a0-a3, a6). docs/blitz2/call-frames.md:426-429 `An exit that runs a Defer keeps D0, A4 and A5, the end of a procedure also A3; a Return or Pop Gosub keeps no more, and without a Defer to run changes none.` seterrlib.c:78-81 the same. Notes, expected code: `move.l place(a4),d1 / beq.s 1f / clr.l place(a4) / movea.l d1,a0 / jsr (a0)`.

The noted code for the end of a block loads d1 even when the place is empty (handler_only and no_defer compare d1 and would count 1 difference), uses a0 when a Defer runs, and nothing saves d0 around the routine, which 'may change every other register' (dl_run builds a string). Today the library saves them. Either the code keeps d0/d1/a0 (costs cycles that the 16+8 path does not show) or the documented rule and these four checks change; the notes name neither.

### defer-setint: Defers of a Statement called from a SetInt routine must not run

> tests/blitz2/defer-setint.test.bas:20-28 `Statement ds_proc{l.l} / Shared px / Defer ds_int{} / If l / Defer ds_int{} / px+1 / Statement Return`; :46-47 called in `.ic_sub`, which the SetInt routine calls (:80-84 `SetInt 5 / ic+1 / Gosub ic_sub`); :103-104 `!CheckEq{px,ic,"routine_statement"}` `!CheckEq{ri,0,"routine_defers"}`. site/src/content/docs/docs/language/defer.md:560-564 `an interrupt can call a subroutine or a Statement that has a Defer ... Such a Defer does nothing, and its statement never runs.` seterrlib.c:82-83 `On the system stack (a SetInt routine) nothing is changed and no Defer registered`. Notes: `Statement/Function: ... recursion and interrupts get their own` and `SetInt: a program with procedures that have a Defer keeps ptop on the stack around a SetInt routine`.

Today recdef tests for the system stack and does nothing, so ds_int never runs (ri = 0). With the block in the frame and inline moves, ds_proc called in the interrupt enters its Defers and runs them at its end: ri becomes 2 or 3 per interrupt. The notes seem to intend exactly that (ptop kept around the routine), but then this check, the header line 'no statement of the routine runs', the site paragraph and the spec scenario 'A subroutine called from an interrupt routine' (spec.md:300-302, worded for a subroutine) change on purpose. The Gosub part (ic_sub, ic_inner, ic_pop with Defers and a handler, on the system stack) must still do nothing: lines 32-57, and the count `n=rounds*40` (:98,108) detects any lost or doubled Defer of the main program; machines a500 and a1200 cover the system stack above and below the program's (toml:8).

### Code in subroutines that is reached on the system stack needs the system-stack test somewhere

> libs/seterrlib/seterrlib.c:468-469 `movea.l 4.w,a1 /* UNLESS_SYSTEM, the short way first */ / cmpa.l 58(a1),sp`; tests/blitz2/defer-setint-steps.test.bas:145-163 `.st_int / Defer st_int2{} / If r=0 / Defer ... SetErr ... ClrErr ... EndIf / Gosub st_int1 / Return / .st_int1 / Defer st_int2{} / Pop Gosub / Return`, run by `JSR st_int` from the trace exception (:125), checks `!CheckEq{r,0,"subroutine"}` and unchanged head; tests/blitz2/seterr-setint-calls.test.bas:1-10 (handlers, same idea; toml machines a500, a1200); defer-setint-steps toml: machines a500, a600.

Read: every routine of today's library tests for the system stack first; the tests run a subroutine with Defers, handlers, an If with Defers, Pop Gosub and Return in supervisor mode and require that nothing of the interrupted program's entries changes and no statement runs, with the system stack above (1.3) and below (3.1) the program's. Concluded: in the notes the end of a block is inline code on constant places and a Gosub block is found by P = A7+K; on the system stack A7 is the SSP, so a comparison with P alone can hit or miss by the position of the two stacks. Each of these places (Defer, end of a block, Return, Pop Gosub in code that a Gosub can reach) needs the test or a routine that makes it; the notes give cycle counts only for the path without it. (Supposed.)

### seterr-records: what stays and what the `empty` case searches for

> tests/blitz2/seterr-records.test.bas:33-48 `Function sr_look{n$} ; two instructions of seterrlib in the file n$ ... If Peek.l(p)=$22780004 ; MOVEA.l 4.w,a1 / If Peek.l(p+4)=$bfe9003a Then f=-1 ; CMPA.l 58(a1),a7`; :273-277 `!CheckEq{Exists("@TESTDIR@/empty"),Exists("@TESTDIR@/none"),"same_size"}` `!CheckEq{sr_look{"@TESTDIR@/empty"},0,"no_runtime"}` `!Check{sr_look{"@TESTDIR@/handler"}<>0,"runtime_found"}`; :245-265 case registers: `ClrErr keeps them, SetErr all but d0, a0 and a1`; :177-201 case again: the same SetErr in 1000 passes, `n=0` allocations.

No record is read and no token called. `runtime_found` finds the runtime by the byte pattern of the system-stack test; it fails if that instruction pair is no longer in an executable with a handler (handler.bas is a main program with one SetErr). `same_size`/`no_runtime` (a program with only empty SetErr gets nothing) stay true if the new structure adds nothing to such a program - including no block at A5 and no store. `registers`: SetErr may change only d0, a0, a1, ClrErr none; 'SetErr = three moves; the end of its block = one clr.l' fits if the moves use only a0/a1/d0. Cases recursion/no_memory: see the 260 finding.

### The six tests that read no record and call no token

> grep over the six sources for `tokejsr|$d8|rectop|(a0)|(a1)|260|AllocMem` finds nothing in seterr-setint-calls (121 lines), seterr-calls-check (69), seterr-rerun (25 + child.bas 25), memlib-free-seterr (41), memlib-err1-null-list-deep (64); seterr-release only patches FreeMem (`MOVEA.w #-210,a0` SetFunction) and counts `!CheckEq{n,33,"blocks_freed"}` / `n,32` (:100,:128). seterr-rerun.test/child.bas:9-25: twelve Gosub calls each with a handler, `End` in the handler; test checks 12 both runs. seterr-calls-check.test.bas:1-6 `with anything left on the stack since the Gosub both raise "Return without Gosub" (libs/seterrlib recret, recpop)`. memlib-free-seterr.test.toml asserts `inject: track: 0 allocations left, 0 bytes`.

All six are behaviour: handlers in ten nested calls under interrupts; the check of Return/Pop Gosub when a call can register a handler; a second run from the editor without reload starts clean (the store and the AllocMem blocks of 11 open Gosub calls must be reset/freed: 'A program can run again without being loaded again, so it sets everything', seterrlib.c:176-177); the release of local memory before a handler (33 FreeMem calls, an error inside the release); nothing left allocated. They stay as they are and are the checks that the new runtime still frees its AllocMem blocks at the end (track) and still calls memlib's release and answers `live` (seterrlib.c:902-918: `d0 = 0, when no handler will take an error its caller raises and no Defer waits` - with places spread over frames, store and A5 this query has to look at all of them).

### An error with foreign A4/A5: the routine's A4 is not in an entry any more

> tests/blitz2/defer-place.test.bas:53-59 `Macro trapit ; every register known, a4, a5 not the program's ... MOVEM.l sp_in,d0-d7/a0-a6 / TRAP #0`; :96-104 `Statement inproc{k} ; its own Defer and the older ones run / a$="local "+Str$(k) / Defer hit{k} / !trapit{pr}`; :139-150 case in_a_procedure. seterrlib.c record layout `20 ... a4 at the Defer`, data `ROOT "12" /* a4 of the main program */`, `PROGA5 "44" /* a5 of the program */`. tests/blitz2/defer-calls.test.bas:41-61 `Statement dl_inside ... Defer dl_run{"S"} / Gosub di_sub ... .di_sub / Defer dl_run{Str$(n)}` (a Gosub subroutine local to a procedure reading the local n); tests/blitz2/defer-end.test.bas:26-39 de_inner with `.di_sub / Defer de_run{"g"} / End`.

Read: at an error the registers A4 and A5 can be anything, today each Defer record carries its A4 and the library keeps A5 and the root A4. Concluded: in the notes a frame block gives its own A4 (fixed offset), the block at A5 the root - but `ptop(a5)` and the block at A5 must be reached through the kept A5, not the register, and a store block of a Gosub call LOCAL to a procedure has in its head only 'P and the block before it': its routines need that procedure's A4. It can be derived only if that procedure's frame is in the chain, which the notes promise only for 'a procedure with a Defer'. In the tests read, every procedure with a Defer in a local subroutine also has a Defer of its own (dl_inside 'S', de_inner l$, dp_nested '1'), so no existing test shows the case of a procedure whose only Defers are in a local subroutine. (Supposed.)

### Procedure left by its own UNLK a4 / RTS: the test that would show a stale chain

> tests/blitz2/defer-procedures.test.bas:94-103 `Statement dp_rts{n.l} ; an end of its own: its Defers have no end / Shared z / v=n / Defer dp_stale{} / If v / Defer dp_stale{} / UNLK a4 / RTS / EndIf / End Statement`; :214-233 case own_rts: four `dp_rts{1}` between `dp_locals`, `dp_down{7}` (recursion with Defers), `dp_num{2}`, `Gosub or_sub`; checks `".x-local1-2-1.5/.987/M,R/"`, `v-s=0`, `g-f=0`, `!Check{z<=8,"each_once_at_most"}`. docs/blitz2/extensions.md:258-259 `On..Goto out of a block and an assembler jump or RTS can leave Defers waiting, remove them without running, or let them run later in another call.` Notes: `Assembler: UNLK a4 in a procedure with a Defer also takes the block of the call out of the chain (one move).`

The test leaves a procedure with two entered Defers by hand and then runs procedures, a recursion and a Gosub with their own Defers over the same stack; it requires the right order for those, stack and frame unchanged, and that the stale statement runs at most 8 times. With the block in the frame the places of dp_rts are overwritten by the next frames; what matters is that the chain head does not keep pointing into the dead frame (a later End or error would walk it). The notes' rule for `UNLK a4` covers exactly this case; the test does not end with an error or End that walks the chain while it could be stale (the cases after it and the driver's End do, at that time the chain must be empty), so a stale head would show only indirectly.

### Which tests detect a lost Defer, one run twice, or two places colliding

> Exact order strings with one letter per Defer (a missing letter = lost, a doubled = twice): tests/blitz2/defer-blocks.test.bas (20 cases; e.g. :235 `".CBA"`, :261 `".BA/321"` reached again by backward Goto, :288 `"...DCBA/"`, :306 `".1A.2A"`, :369-370 `".jikhgfedcba"` and `Len(t$),109,"each_once"` - direct Defers before and after an inner block, 11 per pass, 10 passes); defer-calls (:75 `".BA/,A/"`, :95-97 recursion 20 deep with `bad` = a file closed that is not open, i.e. twice, :175 `".DC.B,A"`, :214 `"3I2I1.P,S"`, :316); defer-leave (:43 `".1.2/"`, Pop For/While/If/Select); defer-procedures (:212 `"B.P2.P341A"`, own_rts); defer-handled (18 cases, :201 20 calls `"TSRQPONMLKJIHGFEDCBAh"`, :476 `"987654321h"` all fail, :514 `"opnh/Frqnh"`, :522 `"Fh.A/"`); defer-end/defer-ctrlc/defer-reported/defer-unchecked (a first Defer checks the whole string last); defer-memory-handler :95-96 `"43210"` closed / each_once; counts: defer-setint :98,:108 `n=rounds*40`, defer-setint-steps :223 `n=plain`. Sibling blocks sharing places: defer-blocks :43-57 branches, :84-148 select bodies/front, :149-214 passes.

Lost and twice are caught for every end (block, pass, branch, Goto out, Pop, Return, Pop Gosub, procedure end, error to a handler, End, Ctrl-C, error without handler) because the strings are compared exactly. A collision shows as a lost letter wherever two Defers that can wait at the same time get one place: nested blocks with Defers before and after the inner block (defer-blocks many), a procedure with blocks and a local subroutine (dp_nested, dl_inside), recursion (own block per call). Because every case is a Gosub call, these run on the store path; collisions in the block at A5 are exercised only by the separately compiled sources (defer-source-end.test/ends.bas, takes.bas; defer-errors.test/*.bas are compile-error sources; tests/debugger/defer.bas; site examples).

### Not covered by any test read: collisions and order around a For left by Goto, and shared places of subroutines

> tests/blitz2/defer-for-left.test.bas:12-27 at_return (one For, one Defer, nothing behind it), :29-47 while_around `".BA/"` (While and For left, nothing behind), :49-68 later_seterr `!Check{t$=".A,/" OR t$=".,A/","order"}` (both orders accepted; only a SetErr follows, no block with a Defer), :70-88 pop_gosub_goto `".A/"`. Notes: `a For left by Goto without Pop For "counts as still open": it and the blocks around it that the Goto leaves get places of their own, not shared with the blocks beside them` and `Defers outside every block: subroutines separated from one another ... share places.`

None of the four cases has, behind the loop left by Goto, a sibling block with a Defer of its own, so a wrong sharing of places between the left For and a later block would overwrite silently without a failing check. None pins the order between the Defer that still waits from the left For and a later Defer directly in the block around it (today: the later one runs first, 'executed last runs first'; by places: the left For's, which lies further in, runs first). No test has two subroutines at depth 0 that share places and reach one another by a Goto the compiler must notice (defer-calls pop_gosub :178-188 and without_defer :159-161 use Pop Gosub + Goto back into the caller, but the Defers there lie in different calls). These are gaps of the tests, not faults of the notes.

### Documents that state the layout, the tokens, the numbers and the cycles

> libs/seterrlib/seterrlib.c:1-178 (header = the description; tokens :8-40, record :99-113, init arguments :169-177); programs/blitz2/src/main.h:154-166 (`#define recset 0xd800` ... `recctrlc 0xd80c`, `rectop 0xd807 /* data: P of the newest entry, a long; its d, a word at 8 */`); docs/blitz2/call-frames.md:200-207 (`a record of 32 bytes per registered handler`), :227-234 and :406-410 (tables of the code per statement with `$D800`..`$D80C`, `cmpi.w #d,rectop+8`, `cmpa.l rectop,a4`), :236-247, :377 (`eight or more entries in the chain`), :412-447; docs/blitz2/extensions.md:200-202 (`more than eight handlers and Defers at a time need memory`); docs/blitz2/deviations.md:215-216 (rows naming `$D800`-`$D807`, `$D803`, `$D808`-`$D80C`); docs/libs/bb2-readme.md:365-367; site/src/content/docs/docs/blitz2-internals/seterr-handlers/index.mdx:35-200 (records, P, d, K), :246-258 (token table), :359-426 (tests on top/topdepth), :490-526 (`A record has 32 bytes`, `Eight records are part of the program ... another block of eight with AllocMem`), :653-690 (cycle table: Defer 325, end of a block with one Defer 471, Return 634, `about 3 KB larger`), :700-722, :746-755, and its figures defer-order.svg, two-stacks.svg, zones.svg; site/.../blitz2-internals/gosub-and-loop-lists.md:647-648; site/.../language/defer.md:560-571 (interrupts, `Eight Defers and error handlers can wait at the same time without further memory`); site/.../language/inline-assembler.md:131; openspec/specs/compiler/scope-cleanup/spec.md:304-310, :312-314.

These are all places that describe the runtime as it is; each is wrong after the change in the part quoted. The cycle figures exist only as text (site table; openspec/changes/archive/2027-01-01-scope-cleanup/design.md:518-519 `a Defer | 326 | 325`, `the end of its block; two, five | 479; 1069, 2070 | 471; 1025, 1990`; defer-error-continues/design.md:68): no test or budget checks them - tests/perf/bench/*.bas and tests/perf/budgets.txt contain neither SetErr nor Defer (grep), so `ctest --preset perf` neither protects nor blocks the change.

### Sizes, free memory on the A500 and the prev lists

> tests/memory/budgets.txt:17-27 `Measured with the statement Defer ... TED with the compiler is 2800 bytes longer, seterrlib in it about 1100.` / `tolerance 256` / `memsrc loaded 224864`, `memsrc compiled 142520`, `zombies loaded 216208`, `zombies compiled 179056`; tests/memory/memsrc.bas has no SetErr/Defer (grep count 0). libs/compilerlib/CMakeLists.txt:17-20 `biglib_join(compilerlib_big ... compilerlib.obj ${GOSUBLIB_OBJ} ${SETERRLIB_OBJ} ... CHECK ${BLITZ2_DIR}/acidlibs ${BLITZ2_DIR}/deflibs)`; build/amiga/libs/seterrlib/seterrlib.obj is 1780 bytes, compilerlib.big 6204. Lists: openspec/changes/archive/2027-01-01-scope-cleanup/prev-intended.txt (335 lines: 126 blitz2_defer_errors_prev, 39 site_examples_run, 25 corpus_cd_prev, libs/seterrlib/seterrlib.obj, examples_a1200:errhandler, all blitz2_defer_*/blitz2_seterr_*/bug_orig_compiler_seterr_* sources), .../2027-01-01-defer-error-continues/prev-intended.txt (209 lines, the same without the compile-error sources); scope-cleanup/tasks.md:51 `every program with a SetErr (976 bytes more than before the change) or a Defer`. cmake/prev.cmake:16-17 `a ;-list of entries, each of which must really differ (a stale entry fails like a difference)`; :141-147 size gate PREV_NOTLARGER, default OFF.

memory_a500 measures the compiler with a source that has no Defer: it moves only by the size of blitz2/TED, i.e. by compiler code plus the embedded seterrlib.obj; a smaller library raises the values (to be raised in the same commit by the file's rule), more compiler code lowers them; tolerance 256 bytes. No test asserts an absolute size of an executable or of seterrlib.obj. The prev comparison will differ for the same set as the 209-entry list (every executable with a counting SetErr or a Defer, and seterrlib.obj); entries must be exact, so a program whose bytes happen not to change must not be listed. The number/token check of biglib_join only matters if the range $D800-$D80C grows or the library number changes.

### Tools, host tests and other infrastructure that know of the runtime

> programs/blitz2/tests/host/test_errscope.cpp:1-14 (`the depth and the bytes on the stack at each, which ends of blocks, Pops and Gotos remove handlers and from which depth, which programs get the tests of design D3 ... a Defer in the main program and in procedures`); tests/blitz2/errscope/errscope.inc.src (event format `WHAT NUMBER,D,K,VALUE`, `.` the end of the pass: `NUMBER 2: a SetErr counts or a Defer is there, 1 more: and a call in the main program can run it, 4 more: a Defer is there`) with 17 asserted log lines in errscope.test.toml (e.g. `"\tB1,1,0,2 B2,2,0,4 S1,2,0,1 e2,2,0,2 ..."`); tests/corpus/amiga/tedstub.c:146-147 (writes that log); libs/tests/systest_runtime.c:69-100, :344-368 and libs/tests/expected/systest_runtime.txt:92-99 (errtraplib's sethook $D206: the hook contract that `choose` uses); tests/blitz2/defer-place.test.bas:90-92 `TokeJsr $d206` (spy in place of the trap handler); tests/debugger/defer.bas + scripts/defer.drv:61-148 (`STP over the Next: stopped at the newer Defer`, `OVR over it: at the older one`, `STP into it`, `an error that a handler takes: STP stops at the statement of the Defer`); tools/lib/testpp/testform.c:15-16, :293-315 (knows SetErr only as a block word); tools/lib/exprmatrix (uses SetErr in generated sources, behaviour only).

No tool reads a record or a token number. Dependent on the compiler side of the structure: test_errscope.cpp and the errscope log assert d, K and 'the depth from which handlers are removed' per event - they change only if errscope's data change (places in addition to or in place of d). systest_runtime fixes the interface between errtraplib and the chooser; it stays if `choose` keeps being asked through sethook. The debugger script checks that a step stops at each deferred statement at the end of a block, at an error and at End; it does not look at the runtime's data, but seterrlib.c:41-42 notes `a debugger may run a library call through with a replaced return address` - with the routine called inline by `jsr (a0)` instead of through a library routine, whether STP/OVR behave as lines 61-110 of defer.drv expect cannot be told from reading (supposed: needs a run).

## The ends of a procedure and of a call

Nothing found breaks the structure outright, but eight exits need a named rule in the plan. All conclusions about the new structure are "supposed": nothing was built or run, only code, tests and docs were read.

1. Tests: only `defer-procedures` `own_rts` (UNLK a4 : RTS with two waiting Defers) and `seterr-calls` `ended_by_rts` (assembler RTS out of a Gosub subroutine with a SetErr) cover an assembler exit. Both pass with the structure as noted. `ways_out` way 4 and `seterr-passes` `on_goto_left` each demand something the notes do not say.
2. UNLK: there is one place, `asmit()` in `asmlibs.c`, and a label in front of the UNLK would cover the added move. The compiler has no per-procedure "has a Defer" fact from the first pass today: `procdefer` is only set from the first Defer downwards. The move changes the condition codes, which UNLK does not. No source in archive/ or on the CD can be affected (about 200 `UNLK a4` in procedures, none with a Defer); the only affected source is `defer-procedures.test.bas`.
3. Dangling link: today every walk drops records with P < A7, and the records lie in library memory, so a stale one is never garbage. A frame block left unnoticed is overwritten stack; at the same call depth the next procedure's block links to itself. The unnoticed exits found: a hand-made frame removal, `direrr` of the debugger's direct mode, an error with the CD's errtraplib, and a Defer executed after `UNLK a4`.
4. Goto out of a subroutine without Pop Gosub: today each pass leaks 4 or 8 bytes of stack and, if the subroutine registered something, one more record with a lower P; all run at End. The structure behaves the same as long as a block is opened per distinct P. No test or spec scenario covers this case.
5. Library exits: `End` and Ctrl-C (`recctrlc`) go through the runtime. `printerr`, the debugger's End and an error in a SetInt routine end or leave without a walk, as documented. `direrr` and the CD errtraplib's `ercont` set A7 back with blocks linked. memlib's `live` and `recall` on the system stack need an equivalent.

For the coordinator to decide: whether frame-block walks get a dead test by address (block < A7, link strictly upward), or the unnoticed exits are documented as not allowed. Also how `live` answers "a Defer waits" without P.

### own_rts (UNLK a4 : RTS in a procedure with waiting Defers) - what it demands

> tests/blitz2/defer-procedures.test.bas:94-103 `Statement dp_rts{n.l} ... Defer dp_stale{} / If v / Defer dp_stale{} / UNLK a4 / RTS / EndIf`; :214-236 `!TestCase{own_rts}` with `dp_rts{1}` four times between dp_locals, dp_down, dp_num and a Gosub; checks `!CheckStrEq{t$,".x-local1-2-1.5/.987/M,R/","order"}`, `!CheckEq{v-s,0,"stack"}`, `!CheckEq{g-f,0,"frame"}`, `!Check{z<=8,"each_once_at_most"}`. Matrix: port/orig210 x cd/clib x runtime-errors off/on (defer-procedures.test.toml).

The test demands: the calls behind the own RTS have their own Defers and frames in the right order, stack and A4 unchanged, and each stale Defer runs at most once (z<=8, so 0 is allowed). It does not demand that they run. With the unlink in front of UNLK a4 the two places are simply gone with the frame (z=0) and the next procedure links to a valid ptop (supposed). The two Defers are both executed before the UNLK; a Defer after an UNLK is not tested.

### ended_by_rts (assembler RTS out of a Gosub subroutine with a SetErr)

> tests/blitz2/seterr-calls.test.bas:363-385 `.er_sub / !inner{er_on} / RTS`, then `Gosub er_sub / If k / If k=2 / SetErr ... / EndIf / EndIf / !boom`, checks `!CheckEq{a,1,"outer_handler"}`, `!CheckEq{b,0,"handler_of_the_call"}`. Today: libs/seterrlib/seterrlib.c:873-881 choose `cmpa.l (a1),a0 / bhi.s 1b` skips P < A7; :808-831 callends `4: cmpa.l data(pc),a0 / beq.s 5f / bsr.w find / bsr.w settop` drops dead records before it handles P = A7; :780-782 recdrop `cmpa.l data(pc),sp / bcc.s 1f`.

The test demands that the handler of a call ended by RTS does not take a later error. The notes' `choose` ("innermost block with P >= A7 that has a handler") gives that. What the notes do not say: the dead store block stays the newest. "Return and Pop Gosub compare A7 with P of the newest" must be "newest P <= A7: drop the dead ones without running, then treat P = A7", as callends does today. With a test for equality only, a live Gosub call under a dead block would never run its Defers at Return (supposed; no test has this combination). The same holds for the dynamic lookup of Defer/SetErr/end-of-block code that a call can run.

### Statement Return out of a Gosub subroutine of a procedure (ways_out way 4, dp_nested)

> tests/blitz2/defer-procedures.test.bas:16-37 `Defer dp_run{"A"+Str$(way)} ... For i=1 To way / Defer dp_run{"F"} ... If way=4 Then Gosub dw_sub ... .dw_sub / Defer dp_run{"G"} / Statement Return`; :144 expected `a$=".A1/.FA2/.FA3/.GFA4/.FA5/.FFFFFFA6/"`. Today: seterrlib.c:836-850 recproc `movea.l a4,a0 / bsr.w find / ... bsr.w unwind` ("its entries, P < a4, its subroutines included", header :56).

Way 4 demands G (Defer of the procedure's own Gosub call), then F (the For), then A, at the one end of the procedure. In the notes G lies in a store block (Gosub local to a procedure) and F and A in the frame. The notes' "end of the procedure: run what is in the places, unlink" does not name the store blocks of the procedure's still open Gosub calls (P < A4). They have to be run first; the compiler knows the case per procedure (`proctests`, errscope.h:133). The same applies to AsmExit (way 3 out of the For: fine, frame only) and to `UNLK a4` inside such a subroutine, where the store block stays dead with P < A7.

### on_goto_left (On..Goto out of an If inside a While with handlers)

> tests/blitz2/seterr-passes.test.bas:412-430 `While c<3 / c+1 / If c=2 Then !boom / !inner{..} / If k / !inner{..} / On k Goto ongotoleft_next / EndIf / .ongotoleft_next / Wend`, checks `a,1,"outer_handler"`, `b,0,"loop_handler"`, `c,2,"pass"`. Today: seterrlib.c header :53 `recclr, at the end of a block, the entries of the running call from the depth d on`.

The handler of the If is left in its place by the On..Goto. The error at the start of pass 2 must go to the outer handler (b=0). So the end of a pass of the While has to clear not only the While's own handler place but also the places of the blocks inside it (the If's). The notes' "the end of its block = one clr.l" is not enough when the block contains an On..Goto or assembler (the compiler sees both). Supposed for the new structure; the demand is read. The same goes for Defer places: spec scope-cleanup:75 allows "waiting, drop, or run later in another call", so a stale Defer place that a sibling block overwrites or runs at its end is within the spec.

### documents on assembler exits and Defer

> docs/blitz2/call-frames.md:489-494 `A procedure in assembler that ends with its own RTS removes its frame first: UNLK a4 in front of the RTS (or AsmExit ...). A procedure with parameters, locals or a Defer needs this always`; docs/blitz2/extensions.md:258-259 `On..Goto out of a block and an assembler jump or RTS can leave Defers waiting, remove them without running, or let them run later in another call`; openspec/specs/compiler/scope-cleanup/spec.md:75-76 (the same as MAY); site/src/content/docs/docs/language/inline-assembler.md:136-138 `a jump out of a block and an RTS of your own do not run them ... In a procedure, use AsmExit`; openspec/specs/compiler/call-frames/spec.md:33-35 scenario `a procedure with parameters begins with UNLK a4 and ends with its own RTS - runs as before`; tests/blitz2/frames-procedures.test.bas:96-131, 293-315, 367-379 (own_rts, own_rts_two, own_rts_noparams: no Defer; D0/D1 must survive the UNLK: `UNLK a4 / PutReg d0,v`).

The documented exits are `UNLK a4 : RTS` and AsmExit. The spec permits waiting, dropping or running later for assembler exits, but not a crash. AsmExit is a jmp to the one epilogue (tokens2.h:50-53 `emits jmp abs.l to the proc epilogue (firstpend list)`), so it runs the places and the unlink like Statement Return. The frames-procedures cases have no Defer, so they get no added instruction and stay byte-identical (supposed).

### one place for the instruction in front of UNLK a4 exists: asmit()

> programs/blitz2/src/toklist.h:318-319 `TA(opunlk, endasm, fnum+117, UNLK, "UNLK", 0x4e58, an_, 0, ...NULL, (WORD)0)` (table entry only, no chk routine); programs/blitz2/src/compile.c:1503-1508 `if (c >= 0x8000 + fnum && c < 0x8000 + tnum) { ... asmit(c); return; }`; programs/blitz2/src/asmlibs.c:154-170 asmit: `alignpc(); idx = ...; e = asmpnts[idx >> 2];`, operands :199-216 (`srcreg = r; srcmode = m;`), emission :219-221 `at = pc; opat = at; at += 2; opcode = e->opcode;`.

Every assembler mnemonic goes through asmit. Behind the operand parse (srcmode 1 = An, srcreg 4) and in front of `at = pc` the compiler can emit the move when c is TOK_ASM_UNLK and procmode != 0. A label in front of the UNLK is a statement of its own that is handled before asmit, so it gets the address of the added move and a branch to it takes the unlink too (supposed). An UNLK in a macro expanded in the procedure passes asmit as well (supposed). Not seen by the compiler: `Dc.w $4E5C`, and `MOVEA.l a4,a7 : MOVEA.l (a7)+,a4 : RTS`.

### "procedure has a Defer" is not known from the first pass today

> programs/blitz2/src/tokens2.c:32 `BOOL procdefer; /* ... a Defer stood in the open proc */`, :389 `procdefer = FALSE;` (dofunc2), stmts.c:817-818 `if (procmode) procdefer = TRUE;` (dodefer); errscope.h:133-136 per procedure only `struct wordmap proctests; /* a bit per procedure: tests for the calls in it */`, program-wide `uint8_t anydefer;`; errscope.c:290-296 callruns `bitset(&errscope.proctests, proc)`.

`procdefer` is true only from the first Defer of the procedure downwards, in the running pass. An `UNLK a4` in front of the first Defer (the usual idiom puts it on the first line) is assembled without the knowledge. The plan needs a bit per procedure from the first pass, in the form `proctests` already has (indexed by procnum). A program with a Defer is compiled again (errscope.c:149 `errscope.again = errscope.any`), so the later pass can use it.

### the added move changes the condition codes and the code length

> notes: `end of it: ... move.l head(a4),ptop(a5)` (MOVE sets N and Z, clears V and C; UNLK changes no flag: 68000 instruction set, not from the repository). Registers: tests/blitz2/frames-procedures.test.bas:98-100 `UNLK a4 / PutReg d0,v / RTS` and :105-108 need D0/D1 unchanged behind UNLK; the idiom in archive sources is `UNLK a4 / MOVE.l d0,a0` (111 of 121 lines behind an UNLK a4 in the AmiBlitz includes are MOVE.l of a parameter register).

A memory-to-memory move keeps all registers, so parameters in D0-D6 survive. It destroys the flags: `CMP.. : UNLK a4 : RTS` or `TST d0 : UNLK a4 : BEQ` in a procedure with a Defer would behave differently than written. It adds 6 bytes, so a `.s` branch across it can go out of range. Both can only hit sources that have a Defer, that is new code; the docs have to say so (inline-assembler.md). (Supposed.)

### sources with UNLK a4 in a procedure

> Scan (a throw-away script; tokenised `$80B1 a4` and text `UNLK a4`, in a procedure judged by Statement/Function ... End lines, approximate): archive/cd: BUZZBAR.SRC 2 (+ its LISTING 2), RAWREAD.BB.BAK 2, STARFIELD1.BB2 2, STARFIELD2.BB2 4, EXAMPLES/AMIGAMODE/GREP.BB 1 = 13 in 6 files, plus prose in two guides; archive/aminet ab2.42-distri: convert_audio.include.bb2 31, mpega.include.bb2 2; archive/bernd (AmiBlitz 2.43/3 includes): 133 in 13 files; archive/sources and aminet blitz2.s: 1 each, the end code, not in a procedure; examples/: 0; tests/: frames-procedures.test.bas 3 in procedures, defer-procedures.test.bas 1. Sample: BUZZBAR.SRC:27-28 `Function.w distance{x1.w,y1.w,x2.w,y2.w} / UNLK a4 ;unlink (no recursion)`; GREP.BB:7-8 `Function.l gline{start.l} / UNLK a4`.

About 200 occurrences in procedures in archive/, nearly all on the first line of the procedure. None of these sources has a Defer (the keyword is the port's), so none gets the added instruction and all stay byte-identical. The only source with `UNLK a4` in a procedure with a Defer is tests/blitz2/defer-procedures.test.bas:100. Packed archives inside archive/ were not unpacked.

### a Defer executed after UNLK a4 in the same procedure writes into the caller's frame

> notes: `move.l a0,place(a4)` for a Defer in a procedure. The idiom `UNLK a4` on the first line: archive/cd/.../STARFIELD2.BB2:63-64 `Statement init_star_data {spr.l} / UNLK a4`. Today: seterrlib.c:488-492 cleanup `move.l a0,ROUTINE(a1) / move.l a4,FRAMEA4(a1)` writes only into the record.

After `UNLK a4` A4 is the caller's. A later Defer of the procedure would write its routine at the callee's place offset into the caller's frame (its locals, or its Defer block if it has one), or below the root frame of the main program. Today such a Defer only makes a record with the caller's A4, which is dropped as dead (P < A7) or runs later. No test has a Defer behind an UNLK (defer-procedures.test.bas:97-101 has both Defers in front). The plan has to name the case: refuse it at compile time or document it. (Supposed.)

### what today's runtime does with P < A7, and what a dangling ptop would do

> Today, libs/seterrlib/seterrlib.c: header :61-63 `Entries of calls that have ended, by an RTS of the program, go first and without running: their frame is gone`; trim :438-444 `cmpa.l data(pc),a0 / bls.s 1f / ... bsr.w find / bsr.w settop`; recclr :672-677; recproc :842-843; recall :857-859; leave :925-927; choose :880-881 `cmpa.l (a1),a0 / bhi.s 1b`. The records lie in the library and in AllocMem blocks (:132-134). Earlier analysis: openspec/changes/archive/2027-01-01-scope-cleanup/analysis.md:268-277 `An entry in a frame that an assembler UNLK a4 : RTS has left lies below the stack pointer; the next call or a task switch overwrites it, and the chain's next link is then read from it`.

Today every routine that walks first drops the records with P < A7 without running them; a stale record is never garbage. If the stack has grown below a stale P again, the record counts as one of a call around and its Defer runs later with the dead A4 (allowed by spec scope-cleanup:75).

With a block in the frame and no P (all supposed): (a) the next procedure with a Defer does `move.l ptop(a5),head(a4)` with the dangling ptop; called from the same depth its block has the same address, so its head points to itself and a walk by an error or End does not terminate. (b) The dead block is overwritten stack, so a walk can jsr to garbage, which the spec does not allow. (c) The normal end of that next procedure writes the dangling value back to ptop.

A dead frame block is recognisable without P: its own address is below A7, and a valid link always goes to a higher address. The notes name no such test for the ptop chain. `UNLK a4` is covered by the added move; the exits that are not covered are the next findings.

### exits that leave a procedure frame without the compiler or the runtime noticing

> (1) libs/acidlibs/debuglib.c:336-360 direrr: `2: move.l dira7(pc),a7 / move.l dirproc(pc),a0 / ... bra.w dirdone` (a runtime error in a line of direct mode; comment :326-334; the Gosub and For lists are repaired, seterrlib is not called). seterrlib.c header :142-144 `No handler: with the debugger the error goes to the trap handler before, and the chain stays`. (2) libs/acidlibs/errtraplib.c:232-235 `ercont: move.l _ercode(pc),a0 / move.l _erstack(pc),sp / jmp (a0)` (no hook: the CD's errtraplib); today's answer seterrlib.c:940-946 `direct: movea.l data+TOP(pc),a1 / bsr.w handler / bsr.w settop ...` and header :155-158 `the Defers above it go without running`. (3) hand-made frame removal (`MOVEA.l a4,a7 : MOVEA.l (a7)+,a4 : RTS`, `Dc.w $4E5C`): no place in the compiler sees it (asmlibs.c:154 handles only the mnemonic).

(1) An EVL/EXC line that calls a procedure with a Defer which fails without a handler: direrr sets A7 back, and the procedure's block stays linked in ptop (dangling). Today its records are dead by P < A7. No test has this case; the direct-mode tests cover only the refusal of Defer/SetErr and ClrErr/Return/Goto lines (tests/blitz2/defer-directmode.*, seterr-directmode*.dbgscript.src).

(2) With the CD's errtraplib the handler starts with the stack of its SetErr, and the procedures the error left are gone. The notes' call "behind each SetErr and each removal" does not cover ptop. `direct` is the place where today's chain is cut and where ptop can be set back, since a handler stands in the main program only and every procedure frame is further in.

(3) Is outside what can be noticed; only a dead test in the walks or the documentation helps.

### Goto out of a subroutine without Pop Gosub, repeated

> docs/blitz2/call-frames.md:58-60 Gosub with checking `move.l -4(a4),-(a7) / move.l a7,-4(a4) / jsr label`; seterrlib.c header :46-50 `P < A7 a call that has ended, A7 <= P <= A7+K the running call, A7+K < P a call around it`; NEWENTRY :465-467 `cmpa.l data(pc),a1 / bcc.w inside` (a lower P takes a new record); `inside` :552-556 replaces the handler of the same P and d; recall :854-862 runs all at End; further records from AllocMem in blocks of eight (:132-134, grow :385-405).

Today each Gosub left by Goto keeps its return address (4 bytes, 8 with runtime error checking) on the stack, and the code behind the label runs on at that lower A7. A Defer or SetErr executed there gets P = that A7: it belongs to the call that never ended. Each further pass has a lower P, so each pass that registers something adds a record (32 bytes; from the ninth on AllocMem blocks). None is dead, since P > A7; all Defers run at End, and a later Return returns to the newest of these calls and runs that call's Defers. A SetErr at depth 0 behind the Goto replaces the subroutine's handler of the same P.

The notes' Gosub block is found "by the stack pointer of the call: P = A7+K, as the records of today", with more blocks from AllocMem, so the structure behaves the same (supposed): one store block per pass that registers, all run at End. Code that such a Goto can reach stands behind a label, so the compiler already treats it as code a call can run (errscope.c:309 `if (proc ? errscope.labelproc == proc : errscope.label) callruns(proc)`; :351-353 a loop around a label), not as "main program outside subroutines".

### no test covers Goto out of a subroutine without Pop Gosub

> Searched tests/blitz2, tests/bug-orig/compiler and tests/debugger with a throw-away script (a label that is a Gosub target and reaches a Goto before Return/Pop Gosub) and by phrase grep in the specs and docs. The 16 hits are other cases, e.g. tests/blitz2/defer-for-left.test.bas:18-25 (`For .. Defer .. Goto ar_out / Next / .ar_out ... Return`: a For left without Pop For inside the subroutine, which returns) and Gotos inside SetErr handlers (seterr-calls.test.bas:102-110). Nearest: spec error-handlers:123-125 `leaves with two Pop Gosub and Goto`; seterr-goto.test.bas:430 `pop_gosub`; defer-for-left.test.bas:70 `pop_gosub_goto`; tests/bug-orig/compiler/compiler-seterr-gosub-loop.test/child.bas (a Gosub into a loop behind its SetErr, with Return).

Neither the single case nor the repeated one (the stack and the chain growing by one call per pass) is demanded by a test or a spec scenario. Today's behaviour in the finding above is read from the runtime's code, not measured.

### End and Ctrl-C go through the runtime

> programs/blitz2/src/tokens2.c:1090-1096 doend `forblockend(FALSE); rundefers(); tokejsr(endjmp);`; libs/acidlibs/exitslib.c:53-57 quit `move.l stack(pc),sp / addq.w #8,sp / move.l cleanup(pc),a0 / jmp (a0)`; libs/acidlibs/inputoutputlib.c:415-426 ctrlc_c `BLITZ_ALIBJSR(TOK_ctrlcend, r); /* does not return */`; programs/blitz2/src/asmlibs.c:1452 `UWORD tok = node->token == ctrlcend && errscope_defers() ? recctrlc : node->token;`; seterrlib.c:865-868 `_recctrlc: bsr.s _recall / move.l data+CTRLC(pc),-(sp) / rts`; libs/acidlibs/runerrlib.c:627-638 ctrlcend ends with `jmp _blitz_tok+0x8000c800`.

`End` in Basic runs the Defers in front of endjmp, from any procedure. Ctrl-C at a console input or output can come in any procedure with a linked block (every Print); in a program with a Defer it goes to recctrlc, which runs everything on the stack of the Print and then ends. Both fit the notes' "End, Ctrl-C: all blocks". exitslib's quit itself walks nothing and only sets A7.

### library ends that walk nothing

> libs/acidlibs/rundebuglib.c:238-256 printerr `AutoRequest(...); BLITZ_ALIBJSR(TOK_endjmp, r); /* end! */`; libs/acidlibs/debuglib.c:635-640 handleflags `if (flagclr(7)) { ... BLITZ_ALIBJSR(TOK_endjmp, r); /* does not return */ }`; seterrlib.c:934-937 `final: bsr.s leave / move.l data+AGAIN(pc),-(sp) / rts` (the Defers run before the error is raised again and reaches printerr); :252-267 recfinit only resets the top and frees the AllocMem blocks; docs/blitz2/extensions.md:222-226 `Ending the program there, or at any other place, by the debugger runs none`.

An error without a handler reaches printerr after `final` has run all Defers (with the CD's errtraplib none run, documented at extensions.md:269-271). The debugger's End runs none, documented. After both only the finits run; a block still linked in a frame is not read again, and the finit frees only what came from AllocMem. Nothing here needs more than the notes say (supposed for the new structure).

### error in a SetInt routine, and End on the system stack

> libs/acidlibs/rundebuglib.c:207-215 more2 `move.l _intsp,a1 / move.l -(a1),a0 / st 4(a0) / move.l -(a1),a7 /* the stack at TRAP #2 */ / ... move.l (a0),a0 /* the end of the routine */ / jmp (a0)`; debuglib.c:392-398 the same; programs/blitz2/src/tokens2.c:1158-1164 End SetInt `L_(intcleanat) = pc; tokejsr(gouse);` and :1173-1177 `lea 12(a7),a7` with the comment `a4 can be that of a procedure when the debugger skips the rest of the routine`; stmts.c:872-877 `tokejsr(gosup); maketrap(2); addoff(); intcleanat = pc;`. seterrlib.c:854-856 `_recall: UNLESS_SYSTEM("a0", "1f") / rts`; header :86-88 `On the system stack (a SetInt routine) nothing is changed and no Defer registered`. Defer itself is refused in a SetInt routine: stmts.c:811-812 `if (intstring) defererr3();`.

A runtime error in a SetInt routine, also inside a procedure it called that has a Defer block linked, sets A7 back to its value at TRAP #2 and jumps to the routine's end code at intcleanat. "Keeps ptop on the stack around a SetInt routine" holds on this path only if the save lies in front of the TRAP #2 and the restore behind intcleanat, and only with runtime error checking (the TRAP #2 exists only with chklayout).

Today `End` and the other routines do nothing on the system stack. The notes' "End: all blocks" needs the same limit, otherwise an End in a SetInt routine would run the blocks of the interrupted program from the interrupt (supposed).

### memlib's question "does a Defer wait" (live) has no equivalent in the notes

> seterrlib.c header :172-175 `Fixed (#1472): memlib frees all memory of the program before it raises "Out of Memory!". The init gives it the address of live ..., and it frees nothing when that finds a handler for the error or a Defer, whose statement can still need its strings`; live :905-920 `2: bsr.w find / move.l (a1),d0 / addq.l #1,d0 /* 0: the sentinel */`.

Today `live` is one `find`: any record with P >= A7, handler or Defer, keeps the memory. Without records and without P, "a Defer waits" means a non-empty place in the main block, in a frame block linked in ptop or in a store block. The plan has to say how `live` answers: by a walk over the places, or conservatively. It is called from memlib's err1, inside any library command that allocates, so also while blocks are linked.

### library commands that change A4

> docs/blitz2/call-frames.md:505-520: the original riapplib's `AddAppIcon` `leaves A4 at 0 afterwards (fixed in the port's riapplib, #516)`; rishapezlib's `CludgeAcid 1` loads A4 with a value an earlier `CludgeAcid 0` saved, else 0; the compiler saves A4 around Window with a BitMap# (`makelsub3`, #1443) and AmigaOS calls with a parameter in A4/A5 (#958). Today: seterrlib.c:490 `move.l a4,FRAMEA4(a1)` (recdef), tokens2.c:534 `cmpa.l top,a4` (procends).

In a procedure a wrong A4 already breaks the locals and the UNLK at the end, today and with the structure; the Defer places at place(a4) add no new kind of exposure there. In the main program the notes use A5 for the places, so a changed A4 affects only the Gosub and For lists with runtime error checking, as today. No library routine other than the listed ends sets A7 non-locally: grep of libs/acidlibs for writes to sp finds exitslib quit, errtraplib ercont and doputsp (`$D204`, `commented out in blitz2.s`, errtraplib.c:107-118), debuglib direrr and the SetInt exits.
