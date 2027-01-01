"""Programs the reference cannot follow, compared with chain.py, the runtime of today.

wild: Gotos to any label of the same text, across subroutines and into program blocks, Pop Gosub with
any target, Gotos out of a subroutine without Pop Gosub, a subroutine in the text of the program block
that calls it.
flat: short texts with no Defer inside a program block, full of Gotos between subroutines and of Pop
Gosubs.  Here nothing is left open, so both have to do the same.

A For and a Select in front of its first Case are left with their Pop and not entered from outside:
behind that the stack is not what the compiler takes it for."""
import random

import chain
import places
import program
from program import Gen, Jumps, Sparse, Body, Program, IF, FOR, HEAD, ROOT, WHILE, Invalid, bodies_of


def units(p):
    """(proc, [root bodies]) of each text."""
    out = {None: [p.main]}
    for n, b in p.procs.items():
        out[n] = [b]
    for n, (b, q) in p.subs.items():
        out[q].append(b)
    return out


def heavy(roots):
    """ids of the blocks with values on the stack."""
    out = set()

    def walk(b):
        for s in b.stmts:
            if s[0] == 'for' and s[3]:
                out.add(s[2].id)
            if s[0] == 'select':
                out.add(s[2].id)
            for c in bodies_of(s):
                walk(c)
    for r in roots:
        walk(r)
    return out


def paths(roots):
    """label -> ids of the blocks around it, without the root; bodies with their blocks around."""
    where, bodies = {}, []

    def walk(b, around, handler):
        bodies.append((b, around, handler))
        for s in b.stmts:
            if s[0] == 'label':
                where[s[1]] = [x.id for x in around]
            for c in bodies_of(s):
                if s[0] == 'seterr':
                    walk(c, around, True)
                else:
                    walk(c, around + [c], handler)
    for r in roots:
        walk(r, [], False)
    return where, bodies


def wild(seed):
    r = random.Random(seed * 7919 + 13)
    p = r.choice((Jumps, Gen, Sparse))(seed).program()
    p.inside = True
    ids = iter(range(900000, 1000000))
    for proc, roots in units(p).items():
        where, bodies = paths(roots)
        labels = list(where)
        if not labels:
            continue
        full = heavy(roots)
        sites = [full & {x.id for x in around} for b, around, _ in bodies for s in b.stmts
                 if s[0] == 'gosub']
        free = [l for l in labels if not full & set(where[l])]
        calm = [l for l in free if all(x <= set(where[l]) for x in sites)]
        if not free:
            continue
        for s in [s for b, _, _ in bodies for s in b.stmts if s[0] == 'popgosub']:
            if s[2] not in calm or r.random() < 0.7:
                if not calm:
                    raise Invalid('no target for a Pop Gosub')
                s[2] = r.choice(calm)
        for _ in range(r.randint(1, 4)):
            b, around, handler = r.choice(bodies)
            l = r.choice([l for l in labels
                          if not (full & set(where[l])) - {x.id for x in around}] or free)
            out = [x for x in around if x.id not in where[l]]
            g = Body(next(ids), IF)
            g.stmts = [['pop', next(ids), x.id, x.kind] for x in reversed(out) if x.kind in (FOR, HEAD)]
            g.stmts.append(['goto', next(ids), l])
            b.stmts.insert(r.randint(0, len(b.stmts)), ['if', next(ids), g, None])
        # a Pop Gosub that only goes on behind it
        if calm and len(roots) > 1 and r.random() < 0.4:
            b = r.choice(roots[1:])
            b.stmts.insert(r.randint(0, len(b.stmts)), ['if', next(ids),
                           Body(next(ids), IF, [['popgosub', next(ids), r.choice(calm)]]), None])
        # a subroutine in the text of the program block that calls it
        inside = [b for b, around, handler in bodies if around and not handler]
        if inside and r.random() < 0.5:
            b = r.choice([x for x in inside if x.kind in (FOR, HEAD)] or inside)
            l, on = next(ids), next(ids)

            def defer():
                return ['defer', next(ids), None]

            def one():
                return r.choice((defer(), ['stmt', next(ids)], ['return', next(ids)]))
            piece = [defer() if r.random() < 0.6 else ['stmt', next(ids)]]
            for _ in range(r.randint(0, 2)):
                piece.append(r.choice((
                    ['if', next(ids), Body(next(ids), IF, [defer(), one()]), None],
                    ['while', next(ids), Body(next(ids), WHILE, [defer(), one()])],
                    defer())))
            b.stmts[0:0] = [['gosub', next(ids), ('L', l)], ['goto', next(ids), on], ['label', l]] \
                + piece + [['return', next(ids)], ['label', on]]
    return p


def flat(seed):
    r = random.Random(seed * 104729 + 7)
    p = Program()
    p.seed, p.checked = r.getrandbits(32), r.random() < 0.3
    ids = iter(range(1, 100000))
    procs = ['P0'] if r.random() < 0.3 else []
    for proc in [None] + procs:
        names = ['%ss%d' % (proc or '', i) for i in range(r.randint(1, 3))]
        labels = [next(ids) for _ in range(r.randint(1, 4))]
        texts = [None] + names

        def jump(text):
            x = r.random()
            if text and x < 0.45:
                return ['popgosub', next(ids), r.choice(labels)]
            if text and x < 0.65:
                return ['return', next(ids)]
            if x < 0.68:
                return ['end', next(ids)]
            return ['goto', next(ids), r.choice(labels)]

        made = {}
        for text in texts:
            b = made[text] = Body(next(ids), ROOT)
            for _ in range(r.randint(1, 4)):
                x = r.random()
                if x < 0.35:
                    b.stmts.append(['defer', next(ids), procs[0] if procs and not proc and r.random() < 0.3 else None])
                elif x < 0.6:
                    b.stmts.append(['gosub', next(ids), r.choice(names)])
                elif x < 0.8:
                    b.stmts.append(['if', next(ids), Body(next(ids), IF, [jump(text)]), None])
                elif x < 0.87 and not proc:
                    b.stmts.append(['seterr', next(ids), Body(next(ids), 'handler', [jump(text)])])
                elif x < 0.92 and procs and not proc:
                    b.stmts.append(['call', next(ids), procs[0]])
                else:
                    b.stmts.append(['stmt', next(ids)])
            if r.random() < 0.6:
                b.stmts.append(jump(text))
        for l in labels:
            b = made[r.choice(texts)]
            b.stmts.insert(r.randint(0, len(b.stmts)), ['label', l])
        if proc:
            p.procs[proc] = made[None]
        else:
            p.main = made[None]
        p.subs.update({n: (made[n], proc) for n in names})
    return p


def strict(base, name, kind, popped):
    """The compiler for these programs: no For is left without Pop For."""
    class C(base):
        def x_goto(self, id, l):
            ids = self.where[l]
            for o in self.open[:0:-1]:
                if name(o) in ids:
                    break
                if kind(o) == FOR and not popped(o):
                    raise Invalid('For without Pop')
            super().x_goto(id, l)
    return C


ChainCode = strict(chain.Code, lambda o: o[0].id, lambda o: o[0].kind, lambda o: o[2])
PlacesCode = strict(places.Code, lambda o: o.id, lambda o: o.node.kind, lambda o: o.popped)


def run(m):
    try:
        return m.go()
    except chain.Crash as x:
        return 'CRASH ' + str(x)
    except (RecursionError, IndexError, KeyError, AttributeError, AssertionError) as x:
        return 'CRASH ' + type(x).__name__


def compare(p, broken=None):
    """(result, chain, places).  The result: 'alike', 'differs', or why it says nothing."""
    ChainCode.where = PlacesCode.where = chain.around(p)
    keep = chain.Code, places.Code, dict(program.CHANCE)
    chain.Code, places.Code = ChainCode, PlacesCode
    program.CHANCE['e:nomem-defer'] = program.CHANCE['e:nomem-seterr'] = 0   # asked at other places
    try:
        c = chain.Chain(p)
        e1 = run(c)
        q = places.Places(p, broken)
        e2 = run(q)
    except Invalid:
        return 'no program', None, None
    finally:
        chain.Code, places.Code = keep[:2]
        program.CHANCE.update(keep[2])
    # where one of them goes wrong both have to be alike up to there
    n = min(len(c.trace), len(q.trace))
    alike = c.trace[:n] == q.trace[:n]
    if not alike and q.leftopen and c.trace[:q.leftopen] == q.trace[:q.leftopen]:
        return 'differs behind a Pop Gosub and Goto out of a block in which something waits', c, q
    if alike and any(str(e)[6:] in chain.WRONG for e in (e1, e2)):
        return 'alike up to a Return without a Gosub, or the end of a For of the caller', c, q
    if alike and 'CRASH' in str(e1):
        return 'alike, and does not run on today', c, q
    return 'alike' if alike and e1 == e2 and len(c.trace) == len(q.trace) else 'differs', c, q
