"""The programs of the model: the tree, the decisions taken at run time, the random
generator, the printer and the shrinker.  Nothing here knows a Defer chain.

A statement is a list [op, id, ...], a block a Body.  Both implementations read the same
tree and ask the same Env, by (kind of question, id of the statement, number of the visit),
so a branch or an error does not move when another statement is taken out.
"""
import random

FOR, WHILE, REPEAT, IF, HEAD, CASE = 'For', 'While', 'Repeat', 'If', 'Select', 'Case'
ROOT = 'root'                           # the text of the main program, a subroutine, a procedure
LIMIT = 160                             # events of a run; it is cut off there
CALM = 80                               # from here on no call and no further pass


class Stop(Exception):
    """The program has ended."""


class Invalid(Exception):
    """The shrinker made something that is no program."""


class Body:
    __slots__ = ('id', 'kind', 'stmts')

    def __init__(self, id, kind, stmts=None):
        self.id, self.kind, self.stmts = id, kind, stmts if stmts is not None else []


class Program:
    """subs: name -> (Body, procedure it belongs to or None); procs: name -> Body."""
    def __init__(self):
        self.main = None
        self.subs = {}
        self.procs = {}
        self.checked = self.rare = False
        self.inside = False             # a Return in a For is one of a subroutine called from there
        self.seed = 0
        self.mute = set()               # errors switched off by the shrinker
        self.script = None              # a scenario: decisions by hand


# the operations with bodies: where they are
def bodies_of(s):
    op = s[0]
    if op == 'if':
        return [b for b in (s[2], s[3]) if b]
    if op in ('for', 'while', 'repeat'):
        return [s[2]]
    if op == 'select':
        return [s[2]] + s[3]
    if op == 'seterr':
        return [s[2]]                   # no block of its own
    return []


def all_bodies(p):
    out = []

    def walk(b):
        out.append(b)
        for s in b.stmts:
            for c in bodies_of(s):
                walk(c)
    walk(p.main)
    for b, _ in p.subs.values():
        walk(b)
    for b in p.procs.values():
        walk(b)
    return out


def size(p):
    return sum(len(b.stmts) for b in all_bodies(p)) + len(p.subs) + len(p.procs)


# ---------------------------------------------------------------- decisions

QUESTIONS = {k: i * 0x9E3779B1 for i, k in enumerate(
    ('branch', 'case', 'first', 'loop', 'call', 'break', 'e:stmt', 'e:lib', 'e:if', 'e:select',
     'e:case', 'e:for', 'e:next', 'e:while', 'e:until', 'e:gosub', 'e:call', 'e:nomem-defer',
     'e:nomem-seterr', 'on', 'which'), 1)}
# in 1/1000
CHANCE = {'branch': 750, 'case': 500, 'first': 850, 'loop': 400, 'call': 800, 'break': 6,
          'on': 500, 'which': 500,
          'e:stmt': 130, 'e:lib': 250, 'e:nomem-defer': 40, 'e:nomem-seterr': 60}

RARE = {'break': 60, 'e:stmt': 250}     # in a program of Gen.rare


class Env:
    def __init__(self, p):
        self.p, self.seed, self.visits = p, p.seed & 0xFFFFFFFF, {}
        self.errors = self.asked = 0
        self.budget = 1 + self.seed % 6
        self.fired = []

    def ask(self, kind, id):
        self.asked += 1
        key = (kind, id)
        n = self.visits[key] = self.visits.get(key, 0) + 1
        if self.p.script is not None:
            v = self.p.script.get(key, kind in ('branch', 'case', 'first', 'call'))
            return n in v if isinstance(v, (set, frozenset)) else v
        x = (self.seed * 0x9E3779B97F4A7C15 + id * 0xC2B2AE3D27D4EB4F
             + n * 0x165667B19E3779F9 + QUESTIONS[kind]) & 0xFFFFFFFFFFFFFFFF
        x = ((x ^ (x >> 31)) * 0xBF58476D1CE4E5B9) & 0xFFFFFFFFFFFFFFFF
        x = ((x ^ (x >> 27)) * 0x94D049BB133111EB) & 0xFFFFFFFFFFFFFFFF
        return (x >> 33) % 1000 < \
            (RARE if self.p.rare and kind in RARE else CHANCE).get(kind, 40)

    def error(self, kind, id):
        """None or the message of a runtime error at this point."""
        if self.errors >= self.budget and self.p.script is None:
            return None
        if not self.happens(kind, id):
            return None
        self.errors += 1
        return 'E%d' % self.errors

    def happens(self, kind, id):
        if not self.ask(kind, id) or (kind, id, self.visits[kind, id]) in self.p.mute:
            return False
        self.fired.append((kind, id, self.visits[kind, id]))
        return True

    def ctrlc(self, id):
        return self.happens('break', id)


# ---------------------------------------------------------------- generator

class Gen:
    """limits: also what the comparison leaves out (a For with values on the stack or a
    Select in front of its first Case, left by Goto without Pop)."""
    def __init__(self, seed, limits=False):
        self.r = random.Random(seed)
        self.n = 0
        self.limits = limits
        self.p = Program()
        self.p.seed = self.r.getrandbits(32)
        self.p.checked = self.r.random() < 0.4
        self.p.rare = self.r.random() < 0.4

    def id(self):
        self.n += 1
        return self.n

    def program(self):
        r, p = self.r, self.p
        self.procs = ['P%d' % i for i in range(r.randint(p.rare, 2))]
        self.subs = {None: ['s%d' % i for i in range(r.randint(p.rare, 2))]}
        for q in self.procs:
            self.subs[q] = [q + 's'] if r.random() < 0.3 else []
        p.main = self.body(ROOT, [], None, 'main', 5)
        for q in self.procs:
            p.procs[q] = self.body(ROOT, [], q, 'proc', 3)
        for q, names in self.subs.items():
            for s in names:
                p.subs[s] = (self.body(ROOT, [], q, 'sub', 3), q)
        return p

    def body(self, kind, ctx, proc, unit, most, handler=None, popto=None, cells=0):
        """ctx: the open blocks [Body, cells, labels], from the outermost; handler: the body
        of a SetErr, which is none of them."""
        r = self.r
        b = Body(self.id(), kind)
        if handler is None:
            labels = [self.id() for _ in range(r.choice((0, 1, 1, 2)))]
            ctx = ctx + [[b, cells, labels]]
        if handler is None and not proc and r.random() < (0.4 if kind == ROOT else 0.2):
            h = self.body('handler', ctx, proc, unit, 2, True, popto)
            b.stmts += [['seterr', self.id(), h]]
        for _ in range(r.randint(1 if kind != HEAD else 0, most)):
            b.stmts += self.stmt(ctx, proc, unit, handler is not None, popto)
        if self.p.rare and kind == ROOT:
            b.stmts += self.rare(ctx, proc, unit, popto)
        if handler is None and kind != ROOT and r.random() < 0.3:
            b.stmts += self.leave(ctx, proc, unit, popto)
        if handler is None:
            for l in labels:
                b.stmts.insert(r.randint(0, len(b.stmts)) if r.random() < 0.4 else len(b.stmts),
                               ['label', l])
        elif r.random() < (0.4 if self.p.rare else 0.75):
            b.stmts += self.leave(ctx, proc, unit, popto)
        self.fix(b, ctx)
        return b

    def rare(self, ctx, proc, unit, popto):
        """What chance alone makes too seldom: handlers and Defers in one another, left all at
        once, and Statements in a Defer that execute End."""
        r = self.r
        if proc:
            x = r.random()
            if x < 0.3:
                return [self.simple(proc), ['end', self.id()]]
            if x < 0.55:
                return [['defer', self.id(), r.choice(self.procs)], ['stmt', self.id()]]
            return [['stmt', self.id()]] if x < 0.75 else []
        out = [['gosub', self.id(), r.choice(self.subs[None])]] if unit == 'main' else []
        return out + self.nest(ctx, unit, popto, r.randint(1, 2))

    def nest(self, ctx, unit, popto, levels):
        r = self.r
        out = []
        if r.random() < 0.6:
            out.append(['seterr', self.id(), self.body('handler', ctx, None, unit, 2, True, popto)])
        for _ in range(r.randint(1, 2)):
            out.append(['defer', self.id(), r.choice(self.procs) if r.random() < 0.6 else None])
        if not levels:
            return out + self.leave(ctx, None, unit, popto)
        b = Body(self.id(), IF)
        b.stmts = self.nest(ctx + [[b, 0, []]], unit, popto, levels - 1)
        return out + [['if', self.id(), b, None]]

    def fix(self, b, ctx):
        """No label between a Pop and the jump behind it."""
        out, held = [], []
        popping = False
        for s in b.stmts:
            if s[0] == 'pop':
                popping = True
            if popping and s[0] == 'label':
                held.append(s)
                continue
            out.append(s)
            if s[0] in ('goto', 'return', 'pret', 'end', 'popgosub'):
                popping = False
                out += held
                held = []
        b.stmts = out + held

    def pops(self, ctx, upto, must, proc):
        """Pop statements for ctx[upto:], from the inside out."""
        out = []
        for c in reversed(ctx[upto:]):
            kind = c[0].kind
            if kind == ROOT:
                break
            if kind == FOR:
                if not must or not c[1]:
                    if self.r.random() < (0.3 if c[1] == 0 else 0.35 if self.limits else 0.04):
                        if must:
                            continue
                        break           # left without Pop For
            elif kind == HEAD:
                if self.limits and not must and self.r.random() < 0.3:
                    break
            elif self.r.random() < 0.7:
                continue
            out.append(['pop', self.id(), c[0].id, kind])
        if out and self.r.random() < 0.3:
            out.append(self.simple(proc))
        return out

    def leave(self, ctx, proc, unit, popto):
        """A way out: Goto, Return, Pop Gosub, the end of a procedure, End."""
        r = self.r
        x = r.random()
        if x < 0.06:
            return [['end', self.id()]]
        if unit == 'proc' and x < 0.4 or proc and x < 0.12:
            return [['pret', self.id()]]
        if unit == 'sub' and x < 0.5:
            pops = self.pops(ctx, 0, True, proc)
            if popto and r.random() < 0.7:
                return pops + [['popgosub', self.id(), popto]]
            return pops + [['return', self.id()]]
        where = [i for i, c in enumerate(ctx) if c[2]]
        if not where:
            return []
        i = r.choice(where)
        return self.pops(ctx, i + 1, False, proc) + [['goto', self.id(), r.choice(ctx[i][2])]]

    def what(self, proc):
        """A Defer of a Statement or None, a Defer of a command."""
        if self.procs and self.r.random() < (0.2 if proc else 0.45):
            return self.r.choice(self.procs)
        return None

    def simple(self, proc):
        r = self.r
        if r.random() < 0.6:
            what = self.what(proc)
            return ['defer', self.id(), what]
        return ['stmt', self.id()]

    def stmt(self, ctx, proc, unit, inhandler, popto):
        r = self.r
        x = r.random()
        deep = len(ctx) > 4
        if x < 0.26:
            what = self.what(proc)
            return [['defer', self.id(), what]]
        if x < 0.36:
            return [['stmt', self.id()]]
        if x < 0.47 and not proc and not inhandler:
            if r.random() < 0.1:
                return [['seterr', self.id(), Body(self.id(), 'handler')]]
            return [['seterr', self.id(), self.body('handler', ctx, proc, unit, 2, True, popto)]]
        if x < 0.50:
            return [['clrerr', self.id()]]
        if x < 0.75:
            if deep:
                return [self.simple(proc)]
            i, k = self.id(), r.random()
            new = lambda kind, cells=0: self.body(kind, ctx, proc, unit, 3, None, popto, cells)
            if k < 0.35:
                return [['if', i, new(IF), new(IF) if r.random() < 0.3 else None]]
            if k < 0.55:
                cells = (2 if r.random() < 0.5 else 0) + self.p.checked
                return [['for', i, new(FOR, cells), cells]]
            if k < 0.70:
                return [['while', i, new(WHILE)]]
            if k < 0.85:
                return [['repeat', i, new(REPEAT), r.random() < 0.15]]
            return [['select', i, new(HEAD, 1), [new(CASE) for _ in range(r.randint(0, 2))]]]
        if x < 0.88:
            names = self.subs[proc]
            if ctx[-1][2] and r.random() < 0.7 and not deep:
                name = 'x%d' % self.id()
                b = self.body(ROOT, [], proc, 'sub', 3, None, r.choice(ctx[-1][2]))
                self.p.subs[name] = (b, proc)
                return [['gosub', self.id(), name]]
            return [['gosub', self.id(), r.choice(names)]] if names else [['stmt', self.id()]]
        if x < 0.93 and self.procs:
            return [['call', self.id(), r.choice(self.procs)]]
        return self.leave(ctx, proc, unit, popto)


# ---------------------------------------------------------------- printer

def listing(p, fired=()):
    bad = {}
    for kind, id, n in fired:
        bad.setdefault(id, []).append(('Ctrl-C' if kind == 'break' else kind[2:] + ' fails')
                                      + ' (visit %d)' % n)
    out = []

    def line(ind, text, id=None):
        note = '   ; ' + ', '.join(bad[id]) if id in bad else ''
        out.append('  ' * ind + text + note)

    def body(b, ind):
        for s in b.stmts:
            op, id = s[0], s[1]
            if op == 'label':
                line(ind - 1, 'L%d:' % id)
            elif op == 'stmt':
                line(ind, 'stmt%d' % id, id)
            elif op == 'defer':
                line(ind, 'Defer %s   ; D%d' % (s[2] + '{}' if s[2] else 'command', id), id)
            elif op == 'seterr':
                line(ind, 'SetErr   ; H%d' % id, id)
                body(s[2], ind + 1)
                line(ind, 'End SetErr')
            elif op == 'clrerr':
                line(ind, 'ClrErr')
            elif op == 'if':
                line(ind, 'If c%d' % id, id)
                body(s[2], ind + 1)
                if s[3]:
                    line(ind, 'Else')
                    body(s[3], ind + 1)
                line(ind, 'End If')
            elif op == 'for':
                line(ind, 'For i%d = 1 To %s' % (id, 'n' if s[3] > p.checked else '3'), id)
                body(s[2], ind + 1)
                line(ind, 'Next')
            elif op == 'while':
                line(ind, 'While c%d' % id, id)
                body(s[2], ind + 1)
                line(ind, 'Wend')
            elif op == 'repeat':
                line(ind, 'Repeat')
                body(s[2], ind + 1)
                line(ind, 'Forever' if s[3] else 'Until c%d' % id, id)
            elif op == 'select':
                line(ind, 'Select x%d' % id, id)
                body(s[2], ind + 1)
                for i, c in enumerate(s[3]):
                    line(ind, 'Case %d' % i)
                    body(c, ind + 1)
                line(ind, 'End Select')
            elif op == 'pop':
                line(ind, 'Pop %s' % (s[3] if s[3] != CASE else 'Select'))
            elif op in ('goto', 'popgosub'):
                line(ind, ('Goto' if op == 'goto' else 'Pop Gosub : Goto') + ' L%d' % s[2])
            elif op == 'ongoto':
                line(ind, 'On x%d Goto L%d,L%d' % tuple(s[1:]), id)
            elif op == 'gosub':
                line(ind, 'Gosub %s' % (s[2] if isinstance(s[2], str) else 'L%d' % s[2][1]), id)
            elif op == 'call':
                line(ind, '%s{}' % s[2], id)
            elif op == 'return':
                line(ind, 'Return')
            elif op == 'pret':
                line(ind, 'Statement Return')
            elif op == 'end':
                line(ind, 'End')
    body(p.main, 1)
    line(1, 'End   ; of the source')
    for n, (b, proc) in p.subs.items():
        out.append('%s:%s' % (n, '   ; in ' + proc if proc else ''))
        body(b, 1)
        line(1, 'Return')
    for n, b in p.procs.items():
        out.append('Statement %s{}' % n)
        body(b, 1)
        out.append('End Statement')
    out.append('; %s runtime error checking' % ('with' if p.checked else 'without'))
    return '\n'.join(out)


# ---------------------------------------------------------------- shrinker

def shrink(p, still):
    """The smallest program that still(p) accepts, by taking things out one at a time.
    still(p) returns None or the errors that were raised."""
    fired = still(p)
    again = True
    while again:
        again = False
        for name in list(p.subs):
            keep = p.subs.pop(name)
            got = still(p)
            if got is None:
                p.subs[name] = keep
            else:
                fired, again = got, True
        for name in list(p.procs):
            keep = p.procs.pop(name)
            got = still(p)
            if got is None:
                p.procs[name] = keep
            else:
                fired, again = got, True
        for f in list(fired):
            p.mute.add(f)
            got = still(p)
            if got is None:
                p.mute.discard(f)
            else:
                fired, again = got, True
        if p.checked:
            p.checked = False
            got = still(p)
            if got is None:
                p.checked = True
            else:
                fired, again = got, True
        for b in all_bodies(p):
            i = 0
            while i < len(b.stmts):
                s, old = b.stmts[i], b.stmts
                tries = [[]] + [list(c.stmts) for c in bodies_of(s) if c.stmts]
                if s[0] == 'defer' and s[2]:
                    tries.append([['defer', s[1], None]])
                if s[0] == 'if' and s[3]:
                    tries.append([['if', s[1], s[2], None]])
                if s[0] == 'select' and s[3]:
                    tries.append([['select', s[1], s[2], s[3][:-1]]])
                if s[0] == 'for' and s[3] > p.checked:
                    tries.append([['for', s[1], s[2], int(p.checked)]])
                if s[0] in ('while', 'repeat', 'for', 'select'):
                    c = s[2] if s[0] != 'select' or not s[3] else s[3][0]
                    tries.append([['if', s[1], Body(c.id, IF, c.stmts), None]])
                for t in tries:
                    b.stmts = old[:i] + t + old[i + 1:]
                    got = still(p)
                    if got is not None:
                        fired, again = got, True
                        break
                else:
                    b.stmts = old
                    i += 1
    return fired


# ---------------------------------------------------------------- many jumps

class Jumps(Gen):
    """Blocks with several labels, Defers and conditional Gotos forward and back, in and out of
    handlers: what the places of a block depend on."""
    def program(self):
        self.p.rare = False
        return super().program()

    def body(self, kind, ctx, proc, unit, most, handler=None, popto=None, cells=0):
        r = self.r
        b = Body(self.id(), kind)
        if handler is None:
            labels = [self.id() for _ in range(r.choice((1, 2, 2, 3)))]
            ctx = ctx + [[b, cells, labels]]
        if handler is None and not proc and r.random() < 0.3:
            b.stmts += [['seterr', self.id(), self.body('handler', ctx, proc, unit, 2, True, popto)]]
        for _ in range(r.randint(2, most + 3) if handler is None else r.randint(1, 2)):
            x = r.random()
            if x < 0.34:
                b.stmts.append(['defer', self.id(), self.what(proc)])
            elif x < 0.62:
                b.stmts.append(self.jump(ctx, r.randrange(len(ctx)) if r.random() < 0.3 else len(ctx) - 1, proc))
            else:
                b.stmts += self.stmt(ctx, proc, unit, handler is not None, popto)
        if handler is not None:
            b.stmts += self.leave(ctx, proc, unit, popto)
        else:
            for l in labels:
                b.stmts.insert(r.randint(0, len(b.stmts)), ['label', l])
        self.fix(b, ctx)
        return b


    def jump(self, ctx, i, proc):
        g = Body(self.id(), IF)
        g.stmts = self.pops(ctx, i + 1, False, proc) + [['goto', self.id(), self.r.choice(ctx[i][2])]]
        return ['if', self.id(), g, None]


class Ons(Jumps):
    """The same with many an On..Goto in place of a Goto."""
    def jump(self, ctx, i, proc):
        if self.r.random() < 0.4:
            return super().jump(ctx, i, proc)
        k = self.r.randrange(len(ctx))
        return ['ongoto', self.id(), self.r.choice(ctx[i][2]), self.r.choice(ctx[k][2])]


class Sparse(Gen):
    """Most texts have no Defer and no handler outside their blocks, so most Returns have nothing
    to do: closer to real programs, and hard on the rule that leaves the test out."""
    def body(self, kind, ctx, proc, unit, most, handler=None, popto=None, cells=0):
        b = super().body(kind, ctx, proc, unit, most, handler, popto, cells)
        if kind == ROOT and self.r.random() < 0.8:
            b.stmts = [s for s in b.stmts if s[0] != 'defer'
                       and (s[0] != 'seterr' or any(bodies_of(x) or x[0] == 'gosub' for x in s[2].stmts))]
        return b


def generate(seed, limits=False, kind=None):
    return {'jumps': Jumps, 'ons': Ons, 'sparse': Sparse}.get(kind, Gen)(seed, limits).program()
