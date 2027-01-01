"""Small programs by hand: the scenarios of the spec that the model can express, with the
trace the spec demands (so chain and reference cannot be wrong in the same way), and the
cases that are left out of the random comparison, with what the chain does there."""
from program import Body, Program, FOR, WHILE, REPEAT, IF, HEAD, CASE, ROOT

ids = iter(range(1000, 100000))


def B(kind, *stmts):
    return Body(next(ids), kind, list(stmts))


def s(i): return ['stmt', i]
def D(i, what=None): return ['defer', i, what]
def H(i, *b): return ['seterr', i, B('handler', *b)]
def If(*b): return ['if', next(ids), B(IF, *b), None]
def For(i, *b, cells=0): return ['for', i, B(FOR, *b), cells]
def While(i, *b): return ['while', i, B(WHILE, *b)]
def Repeat(i, *b): return ['repeat', i, B(REPEAT, *b), False]
def L(i): return ['label', i]
def goto(l): return ['goto', next(ids), l]
def gosub(n): return ['gosub', next(ids), n]
def call(n): return ['call', next(ids), n]
def popgosub(l): return ['popgosub', next(ids), l]
def on(i, l): return ['ongoto', i, l, l]
def pop(b): return ['pop', next(ids), b[2].id, b[2].kind]


CLR, RET, END, PRET = ['clrerr', 1], ['return', 1], ['end', 1], ['pret', 1]


def popfor(i, *front):
    """A For left with Pop For and Goto L90."""
    f = For(i, *front)
    f[2].stmts += [pop(f), goto(90)]
    return f


def FAILS(*ids):                        # the deferred command fails
    return {('e:lib', i): True for i in ids}


def ERR(*ids):                          # the statement fails, the first time
    return {('e:stmt', i): {1} for i in ids}


def P(main, subs=(), procs=(), script=None, checked=False, inside=False):
    p = Program()
    p.inside = inside
    p.main = B(ROOT, *main)
    p.subs = {n: (B(ROOT, *b), None) for n, b in dict(subs).items()}
    p.procs = {n: B(ROOT, *b) for n, b in dict(procs).items()}
    p.checked, p.script = checked, script or {}
    return p


def twice(*loops):                      # two passes
    return {('loop', i): {1} for i in loops}


SPEC = [
    ('A block', P([If(D(1), s(2)), s(3)]), 's2 D1 s3 end'),
    ('ClrErr and SetErr in the same block',
     P([If(D(1), H(2, END), CLR, H(3, END), H(4), s(5)), s(6)]), 's5 D1 s6 end'),
    ('A Defer in a handler',
     P([If(H(2, D(1), goto(9)), s(5), L(9), s(6)), s(7)], script=ERR(5)), 's5 H2 s6 D1 s7 end'),
    ('A procedure', P([call('P'), s(3)], procs={'P': [D(1), s(2), PRET]}), 's2 D1 s3 end'),
    ('Each pass of a loop', P([For(5, D(1), s(2)), s(3)], script=twice(5)),
     's2 D1 s2 D1 s3 end'),
    ('Goto out of two blocks',
     P([While(5, D(1), If(D(2), goto(9))), L(9), s(3)], script=twice(5)), 'D2 D1 s3 end'),
    ('Pop For and Goto', P([popfor(5, D(1)), L(90), s(3)]), 'D1 s3 end'),
    ('Return out of a block',
     P([gosub('u'), s(3)], {'u': [D(1), If(D(2), RET)]}), 'D2 D1 s3 end'),
    ('A For left without Pop For',
     P([gosub('u'), s(3)], {'u': [For(5, D(1), goto(9)), L(9), s(2)]}), 's2 D1 s3 end'),
    ('The reverse order', P([If(D(1), D(2), D(3))]), 'D3 D2 D1 end'),
    ('Reached again',
     P([If(L(9), D(1), s(4), D(2), ['if', 77, B(IF, goto(9)), None])], script={('branch', 77): {1}}),
     's4 s4 D2 D1 end'),
    ('A second SetErr', P([If(D(1), H(2, END), H(3, END), s(4)), s(5)]), 's4 D1 s5 end'),
    ('A subroutine inside a procedure',
     P([call('P')], {'u': [D(2), RET]}, {'P': [D(1), gosub('u'), s(3)]}), 'D2 s3 D1 end'),
    ('A subroutine without a Defer',
     P([If(D(1), gosub('u'), s(3))], {'u': [s(2)]}), 's2 s3 D1 end'),
    ('Out of nested calls',
     P([H(1, END), call('P')], procs={'P': [D(2), call('Q')], 'Q': [D(3), s(4)]}, script=ERR(4)),
     's4 D3 D2 H1 end'),
    ('The same block',
     P([For(5, H(2, goto(9)), D(1), s(3), L(9), s(4))], script=ERR(3)), 's3 H2 s4 D1 end'),
    ('End SetErr',
     P([H(1, END), If(H(2, s(3)), D(4), s(5))], script=ERR(5)), 's5 H2 s3 D4 H1 end'),
    ('The handler leaves the block',
     P([While(5, H(2, goto(9)), D(1), s(3)), L(9), s(4)], script={**ERR(3), **twice(5)}),
     's3 H2 D1 s4 end'),
    ('An error at a Return, the handler returns',
     P([gosub('u'), s(3), gosub('v'), s(4)],
       {'u': [H(1, RET), If(D(2), RET)], 'v': [s(5)]}, script=FAILS(2)), 'D2 H1 s3 s5 s4 end'),
    ('The other Defers of the exit',
     P([gosub('u'), s(3)], {'u': [H(1, RET), If(D(4), D(5), D(6), RET)]}, script=FAILS(5)),
     'D6 D5 D4 H1 s3 end'),
    ('The other Defers of the block drop, that of the outer block with the handler stays',
     P([gosub('u'), s(3)], {'u': [H(1, RET), D(4), If(D(5), D(6), RET)]}, script=FAILS(5)),
     'D6 D5 H1 D4 s3 end'),
    ('The same at Pop Gosub',
     P([gosub('u'), s(3), L(9), s(8)], {'u': [H(1, RET), D(4), If(D(5), popgosub(9))]},
       script=FAILS(5)), 'D5 H1 D4 s3 s8 end'),
    ('The error does not come from a Defer',
     P([gosub('u'), s(3)], {'u': [H(1, RET), D(4), s(5)]}, script=ERR(5)), 's5 H1 D4 s3 end'),
    ('A Defer of the caller',
     P([If(D(7), gosub('u'), s(3)), s(8)], {'u': [H(1, RET), If(D(5), RET)]}, script=FAILS(5)),
     'D5 H1 s3 D7 s8 end'),
    ('An error at the end of a block',
     P([H(1, END), If(D(2))], script=FAILS(2)), 'D2 H1 end'),
    ('An error at the end of a pass and at a Pop',
     P([H(1, goto(9)), For(5, D(2)), L(9), popfor(6, D(3)), L(90), s(4)],
       script={**twice(5), ('e:lib', 2): True}), 'D2 H1 D3 s4 end'),
    ('End in a procedure', P([D(1), call('P')], procs={'P': [D(2), END]}), 'D2 D1 end'),
    ('End in a deferred statement',
     P([If(D(1), D(2, 'P')), s(3)], procs={'P': [END]}), 'D2 D1 end'),
    ('An error without a handler', P([D(1), s(2)], script=ERR(2)), 's2 D1 report'),
    ('Ctrl-C', P([D(1), s(2), s(3)], script={('break', 2): True}), 's2 D1 break'),
    ('An allocation fails',
     P([H(1, END), gosub('u')], {'u': [D(2), gosub('u')]},
       script={('e:nomem-defer', 2): {4}}), 'D2 D2 D2 D2 H1 end'),
    ('A handler still registered at End takes the error, and the program goes on',
     P([H(1, goto(9)), D(4), If(D(2), END), L(9), s(3)], script=FAILS(2)), 'D2 H1 s3 D4 end'),
    ('End: the block that failed drops, that of the handler and further out wait',
     P([If(D(7), gosub('u'), s(3)), s(8)], {'u': [H(1, RET), D(4), If(D(5), D(6), END)]},
       script=FAILS(6)), 'D6 D5 H1 D4 s3 D7 s8 end'),
    ('End without a handler: the outer block runs its Defers',
     P([D(4), If(D(2), END)], script=FAILS(2)), 'D2 D4 report'),
    ('End without a handler: the others of the same block drop',
     P([D(4), D(2), END], script=FAILS(2)), 'D2 D4 report'),
    ('A Goto out of two blocks: the inner one drops, the outer one runs',
     P([H(1, END), If(D(4), If(D(5), D(6), goto(9))), L(9)], script=FAILS(6)), 'D6 D5 D4 H1 end'),
    ('The end of the source: the handler of its block has gone, one inside a call as well',
     P([H(1, END), D(4), D(5)], script=FAILS(5)), 'D5 D4 report'),
    ('Ctrl-C, and a Defer fails',
     P([H(1, goto(9)), D(4), If(D(5), D(2), s(6)), L(9), s(3)],
       script={**FAILS(2), ('break', 6): True}), 's6 D2 D5 H1 s3 D4 end'),
    ('Exits inside one another: both blocks drop',
     P([H(1, goto(9)), D(4), If(D(5), D(6, 'P')), L(9), s(3)],
       procs={'P': [If(D(7), D(8))]}, script=FAILS(8)), 'D6 D8 D7 D5 H1 s3 D4 end'),
    ('End inside the end of a block',
     P([H(1, goto(9)), D(4), If(D(5), D(6, 'P')), L(9), s(3)],
       procs={'P': [If(D(7), D(8), END)]}, script=FAILS(8)), 'D6 D8 D7 D5 H1 s3 D4 end'),
    ('End inside a Return, in front of the handler',
     P([gosub('u'), s(3)], {'u': [H(1, RET), D(4), If(D(5), D(6, 'P'), RET)]},
       {'P': [D(8), END]}, script=FAILS(8)), 'D6 D8 D5 H1 D4 s3 end'),
    ('At End with a handler (the scenario of the spec)',
     P([D(1), H(2, goto(9)), If(D(3), D(4), END), L(9), s(5)], script=FAILS(4)), 'D4 D3 H2 s5 D1 end'),
    ('The Return runs a Statement with an End, which runs the rest of the Return',
     P([gosub('u'), s(3)], {'u': [H(1, RET), D(4), If(D(5), D(6, 'P'), RET)]}, {'P': [END]},
       script=FAILS(5)), 'D6 D5 H1 D4 s3 end'),
    ('A Defer fails in the unwinding to a handler in a block, with a greater d',
     P([If(H(1, goto(9)), gosub('u'), L(9), s(3))], {'u': [D(4), D(5), s(6)]},
       script={**ERR(6), **FAILS(5)}), 's6 D5 D4 H1 s3 end'),
    ('End inside the unwinding to a handler, which the End removes',
     P([D(1), gosub('u'), s(9)],
       {'u': [H(2, RET), If(H(3, END), If(D(5, 'P'), s(6)), s(7))]},
       {'P': [D(8), END]}, script={**ERR(6), **FAILS(8)}), 's6 D5 D8 H3 D1 end'),
    ('The same, a handler further out takes the error',
     P([D(1), gosub('u'), s(9)],
       {'u': [H(2, RET), If(D(4), H(3, END), If(D(5, 'P'), s(6)), s(7))]},
       {'P': [END]}, script={**ERR(6), **FAILS(4)}), 's6 D5 D4 H2 s9 D1 end'),
    ('Two handlers in the range of a Return',
     P([gosub('u'), s(3)], {'u': [H(1, RET), If(H(2, s(8)), If(D(5), RET))]}, script=FAILS(5)),
     'D5 H2 s8 H1 s3 end'),
    ('End inside the unwinding, which leaves a Defer behind the error',
     P([D(1), D(2, 'P')], procs={'P': [D(3, 'Q'), s(4)], 'Q': [END]}, script=ERR(4)),
     'D2 s4 D3 D1 end'),
    ('A Defer of the Statement that failed, which no exit had to run',
     P([H(1, goto(9)), D(4), If(D(5), D(6, 'P')), L(9), s(3)],
       procs={'P': [D(9), If(D(7), D(8))]}, script=FAILS(8)), 'D6 D8 D7 D9 D5 H1 s3 D4 end'),
    ('A Defer that waits is reached again behind the handler',
     P([gosub('u'), s(3)], {'u': [L(9), H(1, goto(9)), D(4), If(D(5), RET)]},
       script={('e:lib', 5): {1}}), 'D5 H1 D5 D4 s3 end'),
]


def entered_again():
    a, b = If(goto(7)), If(goto(9))
    return P([gosub('u'), s(3)], {'u': [L(9), For(5, a, D(1), L(7), D(2), b), s(4)]},
             script={('branch', a[1]): {1}, ('branch', b[1]): {1}})


SPEC += [
    ('Two Defers fail: the last error arrives',
     P([H(1, END), If(D(2), D(3), D(4))], script=FAILS(3, 4)), 'D4 D3 D2 H1 end'),
    ('Two Defers fail without a handler',
     P([If(D(2), D(3), D(4))], script=FAILS(3, 4)), 'D4 D3 D2 report'),
    ('A Defer in a handler, executed behind one that stands further down',
     P([If(H(2, D(1), goto(9)), D(3), s(5), L(9), s(6)), s(7)], script=ERR(5)),
     's5 H2 s6 D1 D3 s7 end'),
    ('A Goto back: the second Defer is executed first',
     P([If(goto(8), L(9), D(1), goto(7), L(8), D(2), goto(9), L(7), s(3))]), 's3 D1 D2 end'),
    ('A Defer in front of the label stays below those behind it',
     P([If(D(1), L(9), D(2), ['if', 77, B(IF, goto(9)), None], s(3))], script={('branch', 77): {1}}),
     's3 D2 D1 end'),
    ('A recursion by Gosub',
     P([gosub('u'), s(3)], {'u': [D(1), ['if', 77, B(IF, gosub('u')), None], s(2)]},
       script={('branch', 77): {1, 2}}), 's2 D1 s2 D1 s2 D1 s3 end'),
    ('A For left open, then a block beside it',
     P([gosub('u'), s(3)], {'u': [For(5, D(1), goto(9)), L(9), If(D(2), s(4)), s(2)]}),
     's4 D2 s2 D1 s3 end'),
    ('A For left open and entered again, while its second Defer still waits', entered_again(),
     'D1 D2 s4 s3 end'),
    ('A Return in front of the Defer in the source, reached behind it',
     P([gosub('u'), s(3)], {'u': [goto(8), L(7), RET, L(8), D(1), goto(7)]}), 'D1 s3 end'),
    ('A Return in front of the Defer',
     P([gosub('u'), s(3)], {'u': [If(RET), D(1)]}), 's3 end'),
    ('A subroutine whose Return has no test leaves its empty block behind',
     P([gosub('u'), s(9)], {'u': [If(D(1), gosub('w'), s(3)), s(4)], 'w': [If(D(2))]}),
     'D2 s3 D1 s4 s9 end'),
    ('Two subroutines with a Defer, one calls the other',
     P([gosub('u'), s(3)], {'u': [D(1), gosub('v'), s(4)], 'v': [D(2), s(5)]}), 's5 D2 s4 D1 s3 end'),
    ('An If in a procedure, one Defer in front of the first label and one behind it, and a Gosub',
     P([call('P')], {'u': [s(4)]}, {'P': [If(D(1), L(9), D(2)), s(3), gosub('u')]}), 'D2 D1 s3 s4 end'),
    ('On..Goto out of an If in a While: its Defer runs at the end of the pass',
     P([While(5, D(1), If(D(2), on(7, 9)), s(4), L(9), s(3)), s(6)], script={**twice(5), ('on', 7): {1}}),
     's3 D2 D1 s6 end'),
    ('On..Goto out of an If, then one beside it with a Goto back',
     P([If(D(1), on(7, 9)), L(9), If(L(8), D(2), s(3), ['if', 77, B(IF, goto(8)), None]), s(4)],
       script={('on', 7): {1}, ('branch', 77): {1}}), 's3 s3 D2 s4 D1 end'),
]

# what the reference cannot follow: code behind a Pop Gosub that is not in the block of the Gosub
DIRECT = [
    ('The Return behind a Pop Gosub ends the call of the caller',
     P([gosub('u'), s(9)], {'u': [D(1), gosub('v')], 'v': [popgosub(8), L(8), s(3), RET]}),
     's3 D1 s9 end'),
    ('The same, the subroutine with the Pop Gosub stands in front',
     P([gosub('u'), s(9)], {'v': [popgosub(8), L(8), s(3), RET], 'u': [D(1), gosub('v')]}),
     's3 D1 s9 end'),
    ('A Defer behind a Pop Gosub, in the call of the caller',
     P([gosub('u'), s(9)], {'u': [D(1), gosub('v')], 'v': [popgosub(8), L(8), D(2), RET]}),
     'D2 D1 s9 end'),
    ('A block left behind a Pop Gosub, and the block beside it',
     P([gosub('u'), s(9)], {'u': [While(5, D(1), gosub('v')), L(8), If(D(2), s(4)), RET],
                            'v': [popgosub(8)]}, script=twice(5)), 's4 D2 D1 s9 end'),
    ('A Defer behind a Pop Gosub, its subroutine stands in front of the caller',
     P([gosub('u'), s(9)], {'v': [popgosub(8), L(8), D(2), RET], 'u': [D(1), gosub('v')]}), 'D2 D1 s9 end'),
    ('The same, the Goto leads to the front of the caller',
     P([gosub('u'), s(9)], {'v': [popgosub(8)], 'u': [goto(7), L(8), D(2), RET, L(7), D(1), gosub('v')]}),
     'D2 D1 s9 end'),
    ('Three subroutines with a Defer, one with a Pop Gosub',
     P([gosub('a'), gosub('b'), gosub('c'), L(8), s(9)], {'a': [D(1)], 'b': [D(2)], 'c': [D(3), popgosub(8)]}),
     'D1 D2 D3 s9 end'),
    ('A Goto into another subroutine, which returns',
     P([gosub('a'), s(9)], {'a': [D(1), goto(8)], 'b': [L(8), RET]}), 'D1 s9 end'),
    ('A label in a handler behind a jump: the text behind the handler is the same subroutine',
     P([D(1), H(2, END, L(8), s(3)), D(4), s(5)]), 's5 D4 D1 end'),
    ('The same, a Return behind it',
     P([gosub('u'), s(9)], {'u': [D(1), H(2, RET, L(8), s(3)), s(5)]}), 's5 D1 s9 end'),
    ('A handler in a For left open ends with the While around it',
     P([H(1, END), While(5, For(6, H(2, END), goto(9)), L(9), s(3)), s(4)], script={**twice(5), **ERR(4)}),
     's3 s4 H1 end'),
    ('A subroutine in the text of the For that calls it',
     P([For(5, gosub(('L', 7)), goto(8), L(7), D(1), s(2), RET, L(8), D(4), s(3), cells=2), s(6)],
       script=twice(5), inside=True), 's2 D1 s3 D4 s2 D1 s3 D4 s6 end'),
]

LIMITS = [
    ('A block around a For left by Goto without Pop For: it waits too, as the spec says',
     P([While(5, D(1), For(6, goto(9))), L(9), s(3)], script=twice(5)), 's3 D1 end'),
    ('A For with values on the stack left without Pop For: the Defers of the block around it',
     P([If(D(1), For(6, goto(9), cells=2), L(9)), s(3)]), 'D1 s3 end'),
    ('The same, a Defer in the block of a handler, behind the loop, and an error',
     P([H(1, s(4), END), For(6, goto(9), cells=2), L(9), D(2), s(3)], script=ERR(3)),
     's3 H1 s4 D2 end'),
    ('The same, the subroutine returns',
     P([gosub('u'), s(3)], {'u': [For(5, D(1), goto(9), cells=2), L(9), s(2)]}), 's2 D1 s3 end'),
    ('With runtime error checking every For has a value on the stack',
     P([gosub('u'), s(3)], {'u': [For(5, D(1), goto(9), cells=1), L(9), s(2)]}, checked=True),
     's2 D1 s3 end'),
    ('A Select left by Goto in front of its first Case without Pop Select',
     P([If(D(1), ['select', 6, B(HEAD, goto(9)), []], L(9)), s(3)]), 'D1 s3 end'),
    ('Pop Gosub and Goto out of the block of the Gosub',
     P([If(D(1), gosub('u')), L(9), s(3)], {'u': [popgosub(9)]}), 'D1 s3 end'),
    ('A subroutine in the text of a For with values on the stack leaves it in front of its Return',
     P([For(5, gosub(('L', 7)), goto(8), L(7), D(1), goto(9), L(8), s(3), cells=2), END, L(9), s(4), RET],
       inside=True), 's4 D1 s3 end'),
    ('A Gosub into the text of such a For from outside',
     P([gosub('u'), END, For(5, L(7), D(2), RET, cells=2)], {'u': [D(1), gosub(('L', 7)), s(3)]}, inside=True),
     'D2 s3 D1 end'),
]


def short(trace):
    return ' '.join(e[0] + (str(e[1]) if e[0] in 'DHs' else '') for e in trace
                    if e[0] in ('D', 'H', 's', 'end', 'break', 'report'))


def direct(which, broken=None):
    """The DIRECT programs one structure gets wrong."""
    from chain import Crash
    bad = []
    for name, p, want in DIRECT:
        x = which(p, broken)
        try:
            x.go()
        except (Crash, RecursionError, IndexError, KeyError, AttributeError) as e:
            x.emit('crash')
        if short(x.trace) != want:
            bad.append('%s: %s, wanted %s' % (name, short(x.trace), want))
    return bad


def wrong(compare, which, broken):
    """How many scenarios a rule broken on purpose changes."""
    for _, p, _ in SPEC:
        own(p)
    return sum(compare(p, broken)[0] is not None
               or short(compare(p, broken)[1].trace) != want for _, p, want in SPEC) \
        + len(direct(which, broken))


def own(p):
    """A subroutine called from a procedure is its own."""
    from program import all_bodies, bodies_of
    def called(b):
        for x in b.stmts:
            if x[0] == 'gosub':
                yield x[2]
            for c in bodies_of(x):
                yield from called(c)
    for n, b in p.procs.items():
        for name in called(b):
            p.subs[name] = (p.subs[name][0], n)


def scenarios(compare, which):
    from chain import Crash
    bad = 0
    print('Scenarios of the spec')
    for name, p, want in SPEC:
        own(p)
        for checked in (False, True):
            if checked and name.startswith('A For left'):
                continue                # see below: the For has a value on the stack then
            p.checked = checked
            for f in [x for b in [p.main] + [b for b, _ in p.subs.values()] for x in b.stmts]:
                if f[0] == 'for':
                    f[3] = int(checked)
            res, c, r = compare(p)
            have = short(c.trace)
            if res or have != want:
                bad += 1
                print('  WRONG %s: %s, wanted %s, %s' % (name, have, want, res))
    for text in direct(which):
        bad += 1
        print('  WRONG ' + text)
    print('  %d scenarios, %d wrong' % (len(SPEC) + len(DIRECT), bad))
    print('\nLeft out of the comparison: what this structure does')
    for name, p, want in LIMITS:
        c = which(p)
        try:
            c.go()
            end = ''
        except Crash as x:
            end = ' ' + str(x).upper()
        print('  %s\n    in order: %s\n    here:     %s%s' % (name, want, short(c.trace), end))
    return bad
