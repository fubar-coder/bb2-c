"""python3 -I perf.py BUILD WORK - the cycles of the prototype on the cycle-exact A500 (prototype.md).

BUILD: build/amiga, built (the compiler, the emulator, the test tools); WORK: a directory for the
results.  Assembles runtime.s, puts it with the code the compiler would write into perf.bas and runs
it.  Method as in scope-cleanup: 2000 passes each, CIA-B timer A, less the pass without the code."""
import os, re, struct, subprocess, sys
if len(sys.argv) < 3:
    sys.exit(__doc__)
here = os.path.dirname(os.path.abspath(__file__))
R = os.path.abspath(here + '/../../../..')
B, W = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
os.makedirs(W, exist_ok=True)
os.chdir(W)
subprocess.run(['m68k-amigaos-gcc', '-m68000', '-c', '-x', 'assembler', here + '/runtime.s', '-o', 'rt.o'], check=True)
subprocess.run(['m68k-amigaos-objcopy', '-O', 'binary', 'rt.o', 'rt.bin'], check=True)
blob = open('rt.bin', 'rb').read()
print('bytes: %d, without the table of the entries %d' % (len(blob), len(blob) - 88))
blob += b'\0' * (-len(blob) % 4)
longs = ['$%08x' % x for x in struct.unpack('>%dL' % (len(blob) // 4), blob)]
dc = '\n'.join('  Dc.l ' + ','.join(longs[i:i + 6]) for i in range(0, len(longs), 6))
old = open(R + '/openspec/changes/archive/2027-01-01-scope-cleanup/prototype/perf.bas.in').read()   # its timer
head = old[:old.index('.s_ret\n')]
head = head.replace('.h_top\n  TokeJsr $d807                       ; its operand: the head of the chain\n', '')
head = head.replace('.l_`1\nEnd Macro', '  MOVE.l a5,keepfive\n  LEA stb+32768,a5\n.l_`1\nEnd Macro', 1)
head = head.replace('  BPL l_`1\n', '  BPL l_`1\n  MOVEA.l keepfive,a5\n')
tail = old[old.index('  MOVE.w #$c000,$dff09a'):]
ADD, FIND, SET, ONE, BLK, CLH, OUT, END, DROP, RUN, SRCH = 8, 12, 16, 20, 24, 28, 32, 36, 40, 60, 64
data = '''
.h_hook
  TokeJsr $d206                       ; its operand: sethook
.keepfive
  Dc.l 0
.stb                                  ; the start of the variable area: 4 longs, five places, mb
  Dc.l 0,0,0,0,0,0,0,0,0
.mb
  Dc.l 0,0,0,0,0,0,0,0,0,0,0,0,0,0
.sto
''' + '  Dc.l ' + '\n  Dc.l '.join([','.join(['0'] * 10)] * 12) + '''
.rt
''' + dc + '''
.spare
  Dc.l 0
Macro init                            ; places, hend and hsize, a name
  MOVE.l a5,keepfive
  LEA stb,a0
  MOVE.w #142,d0
.ic_`3
  CLR.l (a0)+
  DBF d0,ic_`3
  LEA stb+32768,a5
  MOVE.l a7,spare
  MOVE.l #`2,-(a7)
  MOVE.l #`1*$40004,-(a7)
  PEA sto
  PEA mb
  MOVE.l spare,-(a7)
  CLR.l -(a7)
  CLR.l -(a7)
  CLR.l -(a7)
  MOVE.l h_hook+2,-(a7)
  CLR.l -(a7)
  JSR rt
  LEA 40(a7),a7
  MOVEA.l keepfive,a5
End Macro
Macro setplace                           ; name, place, register: the place is known
  LEA r_`1(pc),a0
  MOVE.l a0,`2(`3)
  BRA.w x_`1
.r_`1
  RTS
.x_`1
End Macro
Macro endone                          ; name, place, register: the end of a block with one Defer
  TST.l `2(`3)
  BEQ.s y_`1
  MOVE.l d0,-(a7)
  MOVEA.l `2(`3),a0
  CLR.l `2(`3)
  JSR (a0)
  MOVE.l (a7)+,d0
.y_`1
End Macro
Macro endmany                         ; the place furthest in, number, register
  PEA `1(`3)
  MOVE.w #`2,-(a7)
  JSR rt+%(RUN)d
  ADDQ.l #6,a7
End Macro
Macro subdefer                        ; name, place: in text a Gosub can run, K = 0
  MOVEA.l a7,a1
  LEA r_`1(pc),a0
  MOVEQ #`2,d0
  JSR rt+%(ADD)d
  BRA.w x_`1
.r_`1
  RTS
.x_`1
End Macro
Macro subend                          ; name, place: the end of a block with one Defer there, K = 0
  CMPA.l -32768(a5),a7
  BCS.s y_`1
  MOVE.l #`2&$ffff,-(a7)
  JSR rt+%(ONE)d
  ADDQ.l #4,a7
.y_`1
End Macro
Macro testret                         ; name: a Return at which something can wait
  CMPA.l -32768(a5),a7
  BCC.s y_`1
  RTS
.y_`1
  JMP rt+%(DROP)d
End Macro
.e_rts
  RTS
.s_rts
  JSR tb
  RTS
.s_none
  JSR tb
  !testret{rnone}
.s_one
  !subdefer{oned,-4}
  JSR tb
  !testret{rone}
.s_two
  !subdefer{twoa,-4}
  !subdefer{twob,-8}
  JSR tb
  !testret{rtwo}
.s_first
  JSR tb
  !subdefer{firstd,-4}
  JSR te
  !testret{rfirst}
.s_second
  !subdefer{secda,-4}
  JSR tb
  !subdefer{secdb,-8}
  JSR te
  !testret{rsecond}
.s_end1
  !subdefer{enda,-4}
  !subdefer{endb,-8}
  JSR tb
  !subend{endb,-8}
  JSR te
  !testret{rend}
.s_end0                               ; the call has no block
  JSR tb
  !subend{endc,-8}
  JSR te
  !testret{rendn}
.s_hand                               ; a handler outside every block, then the Return
  MOVEA.l a7,a1
  LEA e_rts(pc),a0
  MOVEQ #12,d0
  JSR rt+%(SET)d
  JSR tb
  !testret{rhand}
.s_set
  JSR tb
  MOVEA.l a7,a1
  LEA e_rts(pc),a0
  MOVEQ #12,d0
  JSR rt+%(SET)d
  BRA.w s_setx
.s_setx
  JSR te
  !testret{rset}
.s_err1
  !subdefer{errone,-4}
  JSR tb
  !boom
.s_err5
  !subdefer{errfivea,-4}
  !subdefer{errfiveb,-8}
  !subdefer{errfivec,-12}
  !subdefer{errfived,-16}
  !subdefer{errfivee,-20}
  JSR tb
  !boom
.p_plain
  RTS
.p_frame
  LINK a4,#-4
  TokeJsr $cc00
  UNLK a4
  RTS
Macro plink
  MOVE.l -32760(a5),-4(a4)
  LEA -7(a4),a0
  MOVE.l a0,-32760(a5)
End Macro
.p_one
  LINK a4,#-12
  TokeJsr $cc00
  !plink
  !setplace{pdone,-8,a4}
  !endone{pdone,-8,a4}
  MOVE.l -4(a4),-32760(a5)
  UNLK a4
  RTS
.p_skip
  LINK a4,#-12
  TokeJsr $cc00
  !plink
  !endone{pdtwo,-8,a4}
  MOVE.l -4(a4),-32760(a5)
  UNLK a4
  RTS
.p_own
  LINK a4,#-8
  CLR.l -8(a4)
  !plink
  JSR tb
  LEA 8(a7),a1
  CMPA.l a4,a1
  BNE.s w_own
  LEA r_own(pc),a0
  MOVE.l a0,-8(a4)
  BRA.w x_own
.w_own
  BRA.w x_own
.r_own
  RTS
.x_own
  JSR te
  MOVE.l -4(a4),-32760(a5)
  UNLK a4
  RTS
.p_err
  LINK a4,#-8
  TokeJsr $cc00
  !plink
  !setplace{peone,-8,a4}
  JSR tb
  !boom
''' % globals()
P0, P1, P2, P3, P4 = [-32768 + 36 - 4 * (i + 1) for i in range(5)]
H = -32768 + 36 + 12
body = '''
.start
  yes=1:x=0
  VWait 5
  BLITZ
  MOVE.w #$4000,$dff09a
  MOVE.b #$ff,$bfd400:MOVE.b #$ff,$bfd500
  !init{1,$18000c,na}
  !mloop{q_empty}
    JSR tb
    JSR te
  !endloop{q_empty,0,0,1}
  !mloop{a_defer}
    JSR tb
    !setplace{aaone,%(P0)d,a5}
    JSR te
    CLR.l %(P0)d(a5)
  !endloop{a_defer,1,0,1}
  !mloop{a_end_one}
    MOVE.l #e_rts,%(P0)d(a5)
    JSR tb
    !endone{aetwo,%(P0)d,a5}
    JSR te
  !endloop{a_end_one,2,0,1}
  !mloop{a_end_none}
    JSR tb
    !endone{aethree,%(P0)d,a5}
    JSR te
  !endloop{a_end_none,3,0,1}
  !mloop{a_end_two}
    MOVE.l #e_rts,%(P0)d(a5)
    MOVE.l #e_rts,%(P1)d(a5)
    JSR tb
    !endmany{%(P1)d,2,a5}
    JSR te
  !endloop{a_end_two,4,0,1}
  !mloop{a_end_two_none}
    JSR tb
    !endmany{%(P1)d,2,a5}
    JSR te
  !endloop{a_end_two_none,5,0,1}
  !mloop{a_end_five}
    MOVE.l #e_rts,%(P0)d(a5)
    MOVE.l #e_rts,%(P1)d(a5)
    MOVE.l #e_rts,%(P2)d(a5)
    MOVE.l #e_rts,%(P3)d(a5)
    MOVE.l #e_rts,%(P4)d(a5)
    JSR tb
    !endmany{%(P4)d,5,a5}
    JSR te
  !endloop{a_end_five,6,0,1}
  !mloop{a_search}
    JSR tb
    LEA e_rts(pc),a0
    LEA %(MB)d(a5),a1
    MOVEQ #4,d1
    JSR rt+%(SRCH)d
    BRA.w as_x
.as_x
    JSR te
    CLR.l %(P0)d(a5)
  !endloop{a_search,7,0,1}
  !mloop{a_seterr}
    JSR tb
    LEA hd_x(pc),a0
    MOVE.l a0,%(H)d(a5)
    CLR.l %(H4)d(a5)
    MOVE.l a7,%(H8)d(a5)
    BRA.w sx_x
    Dc.w 0
.hd_x
    RTS
.sx_x
    JSR te
    CLR.l %(H)d(a5)
  !endloop{a_seterr,8,0,1}
  !mloop{a_seterr_end}
    JSR tb
    CLR.l %(H)d(a5)
    JSR te
  !endloop{a_seterr_end,9,0,1}
  !mloop{proc_plain}
    JSR tb
    JSR p_plain
    JSR te
  !endloop{proc_plain,10,0,1}
  !mloop{proc_frame}
    JSR tb
    JSR p_frame
    JSR te
  !endloop{proc_frame,11,0,1}
  !mloop{proc_defer}
    JSR tb
    JSR p_one
    JSR te
  !endloop{proc_defer,12,0,1}
  !mloop{proc_defer_not_reached}
    JSR tb
    JSR p_skip
    JSR te
  !endloop{proc_defer_not_reached,13,0,1}
  !mloop{proc_own_level}
    JSR p_own
  !endloop{proc_own_level,31,0,1}
  !mloop{return_rts}
    JSR s_rts
    JSR te
  !endloop{return_rts,14,0,1}
  !mloop{return_test_nothing}
    JSR s_none
    JSR te
  !endloop{return_test_nothing,15,0,1}
  !init{1,$c000c,nb}
  !mloop{return_one_defer}
    JSR s_one
    JSR te
  !endloop{return_one_defer,16,0,1}
  !init{2,$c000c,nc}
  !mloop{return_two_defers}
    JSR s_two
    JSR te
  !endloop{return_two_defers,17,0,1}
  !init{1,$18000c,nd}
  !mloop{return_one_handler}
    JSR s_hand
    JSR te
  !endloop{return_one_handler,18,0,1}
  !mloop{return_one_defer_seterr}        ; in a program that has a SetErr too
    JSR s_one
    JSR te
  !endloop{return_one_defer_seterr,19,0,1}
  !mloop{sub_defer_first}
    JSR s_first
  !endloop{sub_defer_first,20,0,1}
  !mloop{sub_seterr}
    JSR s_set
  !endloop{sub_seterr,21,0,1}
  !mloop{sub_end_nothing}
    JSR s_end0
  !endloop{sub_end_nothing,22,0,1}
  !mloop{main_end_nothing}
    JSR tb
    !subend{bmone,-4}
    JSR te
  !endloop{main_end_nothing,23,0,1}
  !init{2,$18000c,ne}
  !mloop{sub_defer_second}
    JSR s_second
  !endloop{sub_defer_second,24,0,1}
  !mloop{sub_end_one}
    JSR s_end1
  !endloop{sub_end_one,25,0,1}
  !init{1,$18000c,nf}
Macro takes                           ; the label of the handler
    MOVE.l #`1,%(H)d(a5)
    CLR.l %(H4)d(a5)
    MOVE.l a7,%(H8)d(a5)
End Macro
  !mloop{error_none}
    !takes{erha}
    JSR tb
    !boom
    Dc.w 0
.erha
    JSR te
    CLR.l %(H)d(a5)
  !endloop{error_none,26,0,1}
  !mloop{error_one}
    !takes{erhb}
    JSR s_err1
    Dc.w 0
.erhb
    JSR te
    CLR.l %(H)d(a5)
  !endloop{error_one,27,0,1}
  !mloop{error_proc}
    !takes{erhc}
    JSR p_err
    Dc.w 0
.erhc
    JSR te
    CLR.l %(H)d(a5)
  !endloop{error_proc,28,0,1}
  !init{5,$18000c,ng}
  !mloop{error_five}
    !takes{erhd}
    JSR s_err5
    Dc.w 0
.erhd
    JSR te
    CLR.l %(H)d(a5)
  !endloop{error_five,29,0,1}
  !init{0,$18000c,nz}
  !mloop{return_handler_only}            ; in a program without a Defer
    JSR s_hand
    JSR te
  !endloop{return_handler_only,30,0,1}
  last=31
''' % dict(globals(), H4=H + 4, H8=H + 8, MB=-32768 + 36)
open('perf.bas', 'w').write(head + data + body + tail)
subprocess.run([B + '/host/ted-tools/tedsrc/tedsrc', 'tok', B + '/tests/model-tokens.txt', 'perf.bas', 'perf.bb2'], check=True)
p = re.sub(r'(?m)^(file|source|config|test|work|report)=.*\n', '', open(B + '/tests/perf/perf_bproc.pass').read())
p = re.sub(r'runtime_errors=.*', 'runtime_errors=off', p)
c = '%s/blitz2/blitz2|%s/blitz2/deflibs|%s/blitz2/acidlibs\n' % (B, B, B)
open('perf.pass', 'w').write('test=perf\nwork=%s/perf.run\nreport=%s/perf.report\nconfig=clib|ref|%sconfig=none|output|%s%ssource=%s/perf.bb2\n'
                             % (W, W, c, c, p, W))
subprocess.run(['rm', '-rf', 'perf.obs', 'perf.run'])
r = subprocess.run([B + '/host/corpus-runner/corpusrun', 'pass', '--observe', 'clib', '--to', W + '/perf.obs', W + '/perf.pass'],
                   capture_output=True, text=True, timeout=100)
log = r.stdout + r.stderr
open('perf.log', 'w').write(log)
for l in log.splitlines():
    if re.search('does not compile|crash', l):
        print(l)
v = {}
for d, _, fs in os.walk('perf.obs'):
    for f in fs:
        for l in open(os.path.join(d, f), encoding='latin-1'):
            if l.startswith('CYCLES '):
                v[l.split()[1]] = float(l.split()[2])
# each call of the runtime goes through the table of the prototype: 10 cycles that a library has not
CALLS = {n: 1 for n in """return_handler_only a_end_two a_end_two_none a_end_five a_search return_one_defer return_two_defers
return_one_handler return_one_defer_seterr sub_defer_first sub_seterr main_end_nothing sub_defer_second
sub_end_one""".split()}
for n in v:
    if n != 'q_empty':
        print('%-26s %6.0f' % (n, v[n] - 10 * CALLS.get(n, 0)))
