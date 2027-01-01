"""The Defer block: a head and N places for each running call, the places given out by the
compiler.  Same programs, same questions and same trace as chain.py, so both can be compared
with the reference and with one another.

Compiler: two passes over the text in the order of the source.  The first one only writes down
what it meets: for a program block a few words (Node), for a label and a Goto the blocks around
them (Spot).  At its end judge() gives out the places, the second one uses them.  "Left" is
short for: can be left without its end (design.md, decision 2).

Runtime: a place is a cell with a routine or 0.  The block of a procedure lies in the real
stack memory below its A4, so a dangling link reads what has been written there since.
"""
from collections import Counter

from program import FOR, WHILE, REPEAT, IF, HEAD, CASE, ROOT, LIMIT, CALM, Env, Stop, Invalid
from chain import Crash, Jump, KIND, TOP

LOOPS = (FOR, WHILE, REPEAT)


class Node:
    """A program block, or the text outside all of them, as the first pass leaves it."""
    __slots__ = ('kind', 'up', 'region', 'own', 'handler', 'gosub', 'looplabel', 'left', 'back',
                 'size', 'lefts', 'most', 'hmost', 'holds', 'hleft', 'base', 'next', 'hbase')

    def __init__(self, kind, up, region):
        self.kind, self.up, self.region = kind, up, region
        self.own = 0                    # the Defers directly in it
        self.handler = 0                # 1: it has a SetErr
        self.gosub = self.looplabel = False     # a Gosub, a label stands in it
        self.left = self.back = False   # can be left without its end; a Goto leads back over an entry
        # by judge(): its places with those of the blocks inside it; those of the left ones in it,
        # next to one another; the most that one of the others needs; the same for handlers
        self.size = self.lefts = self.most = self.hmost = 0
        self.holds = self.hleft = False  # an entry somewhere in it; a handler in a left one in it
        self.base = self.next = self.hbase = 0


class Open:
    """A program block the compiler is in."""
    __slots__ = ('node', 'id', 'cells', 'popped', 'defers', 'entries')

    def __init__(self, node, id, cells):
        self.node, self.id, self.cells, self.popped = node, id, cells, False
        self.defers = self.entries = 0  # directly in it up to here: Defers; with the SetErrs


class Spot:
    """Where a label, a Goto or an On..Goto stands."""
    def __init__(self, code, labels=(), unseen=False):
        self.labels, self.unseen = labels, unseen
        self.region, self.at = code.region, len(code.b.gotos)
        self.around = [(o.node, o.popped, o.entries) for o in code.open[1:]]
        self.entries = code.entries

    def common(self, label):
        """How many of the blocks around it are also around the label."""
        n = 0
        while n < min(len(self.around), len(label.around)) and self.around[n][0] is label.around[n][0]:
            n += 1
        return n


class Body:
    """The main program with its subroutines, or a procedure with its own."""
    def __init__(self):
        self.nodes = [Node(ROOT, None, 0)]
        self.regions = [0]              # Defers outside every program block, by region: a region
                                        # begins at a label directly behind a jump
        self.up = [0]                   # the region a Goto connects it with, as a tree
        self.labels, self.gotos = {}, []
        self.subs = False
        self.pops = []                  # (region, label) of each Pop Gosub and its Goto
        self.seterr = set()             # regions with a SetErr outside every block
        self.N = self.M = 0


class Code:
    """broken: the name of a rule broken on purpose, or None."""
    def __init__(self, p, broken=None):
        self.p, self.broken = p, broken
        self.bodies = {}
        for self.n in (1, 2):
            self.code, self.at = [], {}
            self.nested, self.inhandler = 0, set()
            self.text(None)
            for name in p.procs:
                self.text(name)
        for i in self.code:
            for k in {'jmp': (1,), 'branch': (1,), 'again': (1,), 'gosub': (1,), 'call': (1,),
                      'seterr': (1,), 'on': (2, 3)}.get(i[0], ()):
                if i[k] not in self.at:
                    raise Invalid(i)
                i[k] = self.at[i[k]]

    def emit(self, *i):
        self.code.append(list(i))

    def mark(self, name):
        self.at[name] = len(self.code)

    # ---------------------------------------------------------------- a body

    def text(self, proc):
        """The main program or a procedure, behind it its subroutines."""
        p = self.p
        self.proc = proc
        if self.n == 1:
            self.bodies[proc] = Body()
        self.b = self.bodies[proc]
        self.region, self.dead, self.label = 0, False, False
        self.entries = 0                # Defers and SetErrs outside every block up to here
        self.blocks = 0
        self.used, self.met = {}, set()     # shared places given out; regions with an entry so far
        if proc:
            self.mark(proc)
        self.unit(p.procs[proc] if proc else p.main, 'pret' if proc else 'end')
        for name, (s, q) in p.subs.items():
            if q == proc:
                self.newlabel()
                self.mark(name)
                self.unit(s, 'return')
        if self.n == 1:
            self.judge()

    def unit(self, body, last):
        self.open = [Open(self.b.nodes[0], body.id, 0)]
        self.body(body)
        if last == 'return':
            self.emit(last, self.n == 2 and self.waits(), 0)
        else:
            self.emit(last)
        self.dead = True

    def newlabel(self):
        """A label outside every block: directly behind an unconditional jump a new region begins,
        but not in a handler: the text behind that one goes on in the region in front of it."""
        if self.dead and not self.nested:
            self.region += 1
            self.dead = False
            if self.n == 1:
                self.b.regions.append(0)
                self.b.up.append(self.region)
        self.label = True

    def root(self, r):
        up = self.b.up
        while up[r] != r:
            r = up[r]
        return r

    def connect(self, a, b):
        a, b = self.root(a), self.root(b)
        self.b.up[max(a, b)] = min(a, b)

    def places(self, r):
        """The regions that share no places outside the blocks: with a Pop Gosub all of them."""
        return 0 if self.b.pops and self.broken != 'with a Pop Gosub regions share' else self.root(r)

    def judge(self):
        """The end of the first pass for this body."""
        b, broken = self.b, self.broken
        back = set()                    # regions: a Goto leads back over an entry outside every block
        for g in b.gotos:
            for l in g.labels:
                if l not in b.labels:
                    raise Invalid('goto')
                label = b.labels[l]
                if broken != 'a Goto connects nothing':
                    self.connect(g.region, label.region)
                n = g.common(label)
                # from the inside out; from a For without Pop For on nothing is ended
                for i in range(len(g.around) - 1, n - 1, -1):
                    node, popped, _ = g.around[i]
                    if g.unseen and broken != 'an On..Goto leaves nothing open' \
                            or node.kind == FOR and not popped:
                        for x, _, _ in g.around[n:i + 1]:
                            x.left = True
                        break
                if label.at <= g.at:    # back, over an entry?
                    if n and g.around[n - 1][2] > label.around[n - 1][2]:
                        g.around[n - 1][0].back = True
                    elif not n and g.entries > label.entries:
                        back.add(g.region)
        for r, l in b.pops:
            if l not in b.labels:
                raise Invalid('goto')
            self.connect(r, b.labels[l].region)
        if b.pops:
            for x in b.nodes[1:]:
                x.left |= x.gosub and broken != 'a block left by Pop Gosub shares'
        # the sizes, from the inside out
        own = broken != 'a block left open shares'
        b.count = Counter()
        for r, c in enumerate(b.regions):
            b.count[self.places(r)] += c
        b.N0 = b.nodes[0].own = max(b.count.values())
        for x in b.nodes[:0:-1]:
            x.size = x.own + x.lefts + x.most
            x.holds |= bool(x.own or x.handler)
            up = x.up
            up.holds |= x.holds
            if x.left:
                up.hleft |= bool(x.handler or x.hleft)
            if x.left and own:
                up.lefts += x.size
            else:
                up.most = max(up.most, x.size)
            up.hmost = max(up.hmost, x.handler + x.hmost)
        # the places, from the outside in
        top = b.nodes[0]
        top.next = top.own
        for x in b.nodes[1:]:
            up = x.up
            if x.left and own:
                x.base = up.next
                up.next += x.size
            else:
                x.base = up.base + up.own + up.lefts
            x.next = x.base + x.own
            x.hbase = up.hbase + up.handler
        b.N, b.M = top.own + top.lefts + top.most, top.handler + top.hmost
        b.holds = bool(b.N or b.M)
        b.back = {self.root(r) for r in back}
        b.odd = {self.root(x.region) for x in b.nodes[1:] if x.left and x.holds}
        b.seterr = {self.root(r) for r in b.seterr}
        b.poproot = {self.root(r) for r, _ in b.pops}

    # --------------------------------------------------------------- a block

    def K(self):
        return sum(o.cells for o in self.open if not o.popped)

    def byP(self):
        """This place can be run by a Gosub: the block is found by the stack pointer."""
        return self.b.subs and (self.label or any(o.node.looplabel for o in self.open[1:]))

    def block(self, body, cells, why):
        self.blocks += 1
        if self.n == 1:
            self.b.nodes.append(Node(body.kind, self.open[-1].node, self.region))
        o = Open(self.b.nodes[self.blocks], body.id, cells)
        self.open.append(o)
        self.body(body)
        self.closed()
        self.ends(o, why)
        self.open.pop()
        self.dead = False

    def ends(self, o, why):
        """The end of a block: its handler goes, then what is in its places runs; with it those
        that were left in it."""
        if self.n == 1:
            return
        x = o.node
        lo, hi, h = x.base, x.base + x.own + x.lefts, x.hbase if x.handler or x.hleft else None
        if self.broken == 'the end of a block forgets those left in it':
            hi, h = x.base + x.own, x.hbase if x.handler else None
        if hi > lo or h is not None:    # the last one: a handler can stand between the places
            self.emit('ends', self.byP(), self.K(), lo, hi, h, why, bool(x.hleft or x.handler and x.lefts))

    def closed(self):
        if any(o.popped for o in self.open):
            raise Invalid('a block ends behind a Pop')

    def body(self, body):
        for s in body.stmts:
            if self.nested:
                self.inhandler.add(s[1])
            if s[0] != 'label':
                self.dead = False
            getattr(self, 'x_' + s[0])(*s[1:])

    # ----------------------------------------------------------- statements

    def x_label(self, l):
        self.closed()
        if len(self.open) == 1:
            self.newlabel()
        self.label = True
        for o in self.open[1:]:
            if o.node.kind in LOOPS:
                o.node.looplabel = True
        if self.n == 1:
            self.b.labels[l] = Spot(self)
        self.at['L', l] = len(self.code)

    def x_stmt(self, id):
        self.emit('stmt', id)

    def entry(self):
        """A Defer or a SetErr that counts stands here."""
        self.open[-1].entries += 1
        if len(self.open) == 1:
            self.entries += 1
            self.met.add(self.root(self.region))

    def x_defer(self, id, what):
        if what and what not in self.p.procs:
            raise Invalid(what)
        o, b, broken = self.open[-1], self.b, self.broken
        self.entry()
        outside = len(self.open) == 1
        if self.n == 1:
            if outside:
                b.regions[-1] += 1
            else:
                o.node.own += 1
            self.emit('defer')
            return
        # the order of the source is not that of the execution: where a jump leads back; beside
        # a handler, since an error goes back to it from anywhere; in a block that can be entered
        # again while the Defers of the time before still wait; behind a Pop Gosub
        if outside:
            c, r = self.places(self.region), self.root(self.region)
            k = self.used[c] = self.used.get(c, -1) + 1
            lo, hi, place = 0, b.count[c], k
            back, seterr, left, pop = r in b.back, r in b.seterr, False, b.pops
        else:
            x = o.node
            lo, hi, place = x.base, x.base + x.own, x.base + o.defers
            back, seterr, left, pop = x.back, x.handler, x.left, False
        o.defers += 1
        search = back and broken != 'no search where a Goto leads back' \
            or seterr and broken != 'no search beside a handler' \
            or left and broken != 'no search in a block left open' \
            or pop and broken != 'no search with a Pop Gosub'
        self.emit('defer', self.byP(), self.K(), place, lo, hi, bool(search), id, what)

    def waits(self):
        """Can something of the running call wait here, at a Return or a Pop Gosub?"""
        b, broken = self.b, self.broken
        c = self.root(self.region)
        return (c in self.met and broken != 'Return asks only for blocks'
                or c in b.back and broken != 'Return does not ask behind a jump back'
                or c in b.odd and broken != 'Return does not ask for blocks left open'
                or c in b.poproot and b.holds and broken != 'Return does not ask behind a Pop Gosub'
                or any(o.entries or o.node.back and broken != 'Return does not ask behind a jump back'
                       for o in self.open[1:]))

    def x_seterr(self, id, body):
        x = self.open[-1].node
        if not body.stmts:
            self.clear(id)
            return
        x.handler = 1
        self.entry()
        if self.n == 1 and len(self.open) == 1:
            self.b.seterr.add(self.region)
        self.emit('seterr', ('H', id), self.byP(), self.K(), x.hbase, x.base + x.own, id)
        self.emit('jmp', ('HE', id))
        self.mark(('H', id))
        self.nested += 1
        self.body(body)
        self.dead = False               # the text behind the handler is reached around it
        self.nested -= 1
        self.closed()
        self.emit('endseterr', self.byP(), self.K(), x.hbase, id)
        self.mark(('HE', id))

    def clear(self, id):
        x = self.open[-1].node
        self.emit('noseterr', self.byP(), self.K(), x.hbase if x.handler and self.n == 2 else None)

    def x_clrerr(self, id):
        if not self.proc:
            self.clear(id)

    def x_if(self, id, then, other):
        self.emit('point', 'e:if', id)
        self.emit('branch', ('E', id), 'branch', id)
        self.block(then, 0, 'If')
        self.emit('jmp', ('X', id))
        self.mark(('E', id))
        if other:
            self.block(other, 0, 'If')
        self.mark(('X', id))

    def x_select(self, id, head, cases):
        self.emit('point', 'e:select', id)
        self.emit('push', 1)
        self.block(head, 1, 'first Case')
        self.emit('drop', 1)
        for n, c in enumerate(cases):
            self.emit('point', 'e:case', id)
            self.emit('branch', ('C', id, n), 'case', id)
            self.block(c, 0, 'Case')
            self.emit('jmp', ('X', id))
            self.mark(('C', id, n))
        self.mark(('X', id))

    def x_for(self, id, b, cells):
        self.emit('point', 'e:for', id)
        self.emit('push', cells)
        self.emit('branch', ('X', id), 'first', id)
        self.mark(('T', id))
        self.emit('pass', id)
        self.block(b, cells, 'Next')
        self.emit('point', 'e:next', id)
        self.emit('again', ('T', id), id)
        self.mark(('X', id))
        self.emit('drop', cells)

    def x_while(self, id, b):
        self.mark(('T', id))
        self.emit('point', 'e:while', id)
        self.emit('branch', ('X', id), 'loop', id)
        self.emit('pass', id)
        self.block(b, 0, 'Wend')
        self.emit('jmp', ('T', id))
        self.mark(('X', id))

    def x_repeat(self, id, b, forever):
        self.mark(('T', id))
        self.emit('pass', id)
        self.block(b, 0, 'Forever' if forever else 'Until')
        if forever:
            self.emit('jmp', ('T', id))
            return
        self.emit('point', 'e:until', id)
        self.emit('again', ('T', id), id)

    def find(self, id, kind):
        for i in range(len(self.open) - 1, 0, -1):
            if self.open[i].id == id and self.open[i].node.kind == kind:
                return i
        raise Invalid('pop')

    def x_pop(self, id, block, kind):
        i = self.find(block, kind)
        for o in self.open[:i - 1:-1]:
            self.ends(o, 'Pop')
        o = self.open[i]
        if not o.popped:
            self.emit('drop', o.cells)
        o.popped = True

    def x_goto(self, id, l):
        self.emit('goto', id)
        g = Spot(self, (l,))
        if self.n == 1:
            self.b.gotos.append(g)
        else:
            n = g.common(self.b.labels[l])
            if n and self.open[n].popped:
                raise Invalid('goto')
            for o in self.open[:n:-1]:      # a For without Pop For and what is around it stay open
                if o.node.kind == FOR and not o.popped:
                    break
                self.ends(o, 'Goto')
        self.emit('jmp', ('L', l))
        self.away()

    def x_ongoto(self, id, l, m):
        """On x Goto l, m.  It falls through for any other x, and leaves every block as it is."""
        self.closed()
        if self.n == 1:
            self.b.gotos.append(Spot(self, (l, m), True))
        self.emit('on', id, ('L', l), ('L', m))

    def away(self):
        for o in self.open:
            o.popped = False
        self.dead = len(self.open) == 1

    def x_gosub(self, id, name):
        self.b.subs = True
        for o in self.open[1:]:
            o.node.gosub = True
        self.emit('point', 'e:gosub', id)
        self.emit('gosub', name, id)

    def outer(self):
        """The cells of the blocks around a Return.  They belong to a call further out, which has come
        here by a Gosub out of the same block."""
        if self.K() and not self.p.inside:
            raise Invalid('values of a block above the return address')
        return self.K()

    def x_return(self, id):
        self.emit('return', self.n == 2 and self.waits(), self.outer())
        self.away()

    def x_popgosub(self, id, l):
        if self.n == 1:
            self.b.pops.append((self.region, l))
        self.emit('popgosub', id, self.n == 2 and self.waits(), self.outer(), l)
        self.emit('jmp', ('L', l))
        self.away()

    def x_call(self, id, name):
        self.emit('point', 'e:call', id)
        self.emit('call', name, id)

    def x_pret(self, id):
        self.emit('pret')
        self.away()

    def x_end(self, id):
        self.emit('end')
        self.away()


# ------------------------------------------------------------------ runtime

class Routine:
    """What a place holds: the address of the routine.  number serves only the trace."""
    __slots__ = ('site', 'number', 'what')

    def __init__(self, site, number, what):
        self.site, self.number, self.what = site, number, what


class Handler:
    """A place for a handler: address, message, stack pointer (the list heads with checking);
    inside: the constant word in front of its code."""
    __slots__ = ('site', 'pc', 'msg', 'a7', 'gosubs', 'inside')


class Store:
    """The block of a call by Gosub, or of the main program.  No a4: it is that of the next frame
    with a block further out, since the text of the main program never runs inside a procedure,
    and a procedure whose subroutines can have a Defer has a block itself."""
    __slots__ = ('P', 'places', 'handlers')

    def __init__(self, P, N, M):
        self.P, self.places, self.handlers = P, [0] * N, [None] * M


class Places:
    def __init__(self, p, broken=None):
        self.p, self.env, self.broken = p, Env(p), broken
        self.trace, self.moment, self.registered = [], {}, {}
        self.allocs = set()             # the numbers of the Defers that needed a new block
        self.count = Counter()
        self.c = Code(p, broken)
        self.mem = {}
        self.a7 = self.a4 = TOP
        self.number = self.tokens = 0
        self.last = None
        self.token()
        self.push(0)                    # the head of the list of Gosubs
        b = self.c.bodies[None]
        self.main = Store(self.a7, b.N, b.M)
        self.store = []                 # the blocks of calls by Gosub, the newest last
        self.ptop = None                # the head of the newest block in a frame
        self.leftopen = 0
        self.why = None

    def push(self, v):
        self.a7 -= 1
        self.mem[self.a7] = v

    def pop(self):
        self.a7 += 1
        return self.mem.get(self.a7 - 1)

    def token(self):
        self.tokens += 1
        self.push(('frame', self.tokens))

    def emit(self, *e):
        if len(self.trace) >= LIMIT:
            raise Stop('limit')
        self.trace.append(e)

    # ------------------------------------------------- the block of the call

    def find(self, byP, K):
        """The block of the running call or None: at a constant address, or by P."""
        if not byP:
            return self.frame() if self.code_proc() else self.main
        P = self.a7 + K
        while self.store and self.store[-1].P < P and self.broken != 'a stale block hides the others':
            self.count['stale block dropped'] += 1      # its call has ended: a Return without the
                                                        # test leaves an empty one behind
            self.store.pop()
        if self.store and self.store[-1].P == P:
            return self.store[-1]
        if self.code_proc():
            f = self.frame()
            return f if f and f.P == P else None
        return self.main if self.main.P == P else None

    def code_proc(self):
        return self.a4 != TOP

    def frame(self):
        """The block below A4; only a procedure with a Defer has one."""
        N = self.mem.get(('N', self.a4))
        return Frame(self, self.a4, N) if N else None

    def new(self, K):
        P = self.a7 + K
        while self.store and self.store[-1].P < P:      # of calls that have ended
            self.count['stale block dropped'] += 1
            self.store.pop()
        if self.store and self.store[-1].P == P:
            return self.store[-1]
        b = self.c.bodies[self.procname()]
        s = Store(P, b.N, b.M)
        self.store.append(s)
        self.count['block from the store'] += 1
        self.count['most blocks in the store'] = max(self.count['most blocks in the store'],
                                                     len(self.store))
        return s

    def procname(self):
        return self.mem.get(('proc', self.a4))

    # ------------------------------------------------------------ the places

    def defer(self, byP, K, place, lo, hi, search, site, what):
        self.emit('d', site)
        self.number += 1
        number = self.number
        b = self.find(byP, K)
        if b is None and byP:
            msg = self.nomem('e:nomem-defer', site, number)
            if msg:
                self.run(Routine(site, number, what), None, None)
                self.error(msg)
            b = self.new(K)
        if search:
            for i in range(lo, hi):
                if b.places[i] == 0:
                    place = i
                    break
                if b.places[i].site == site:
                    self.registered[number] = 'again'
                    self.count['Defer reached again'] += 1
                    return
            else:
                raise Crash('no free place')
        if place >= len(b.places):
            raise Crash('a place outside the block')
        old = b.places[place]
        if old:
            if old.site != site:
                raise Crash('place taken')
            self.registered[number] = 'again'
            self.count['Defer reached again, the same place'] += 1
            return
        self.registered[number] = 'new'
        b.places[place] = Routine(site, number, what)

    def nomem(self, kind, site, number=None):
        self.allocs.add(number if number else ('h', len(self.trace)))
        msg = self.env.error(kind, site)
        if msg:
            self.count['error at ' + kind] += 1
        return msg

    def ends(self, byP, K, lo, hi, h, why, deep):
        b = self.find(byP, K)
        if b is None:
            return
        # from the inside out: a handler goes before the first place that is not inside its block
        for i in range(hi - 1, lo - 1, -1):
            if i < len(b.places) and b.places[i]:
                self.leave(b, i)
            self.place(b, i, why)
        if h is not None:
            for j in range(h, len(b.handlers) if deep else h + 1):
                self.count['handler ended by ' + why] += b.handlers[j] is not None
                b.handlers[j] = None

    def place(self, b, i, why):
        if i >= len(b.places):
            raise Crash('a place outside the block')
        r = b.places[i]
        if r:
            self.count['Defer run by ' + why] += 1
            b.places[i] = 0                     # cleared first: an error cannot run it again
            self.run(r, b, why)

    def whole(self, b, why, lo=None):
        """A whole block from the top down.  A handler goes as soon as the next place to run
        is not inside its block."""
        for i in range(len(b.places) - 1, (lo or 0) - 1, -1):
            if b.places[i]:
                self.leave(b, i)
                self.place(b, i, why)
        if lo is None:
            self.leave(b, -1)

    def leave(self, b, i):
        for h in range(len(b.handlers) - 1, -1, -1):
            if b.handlers[h]:
                if i >= b.handlers[h].inside and self.broken != 'the handler goes first':
                    break
                b.handlers[h] = None
                self.count['handler ended with its call'] += 1

    def run(self, r, b, why):
        self.moment[len(self.trace)] = (self.handlers(), self.env.asked, len(self.registered),
                                        KIND.get(why, 'block') if b else None)
        self.emit('D', r.site, r.number)
        a7, a4, top = self.a7, self.a4, self.ptop
        if isinstance(b, Frame):
            if self.mem.get(b.a4 - 1) != b.token:
                raise Crash('the frame of the Defer is gone')
            self.a4 = b.a4
        elif b:
            out = self.ptop + 3 if self.ptop is not None and self.ptop > b.P else TOP
            if KIND.get(why, 'block') not in ('error', 'End') and out != self.a4:
                raise Crash('another a4 than that of the running call')
            self.a4 = out
        self.running = getattr(self, 'running', 0) + 1
        if r.what is None:
            self.push('library')
            self.point('e:lib', r.site)
            self.pop()
        else:
            self.count['Defer of a Statement'] += 1
            self.enter(r.what, 'back')
            self.loop(self.pc)
        self.a4 = a4
        self.running -= 1
        if (a7, top) != (self.a7, self.ptop):
            raise Crash('stack pointer or chain behind a deferred statement')

    def handlers(self):
        return sum(x is not None for s in self.store + [self.main] for x in s.handlers)

    # ------------------------------------------------------------ handlers

    def seterr(self, pc, byP, K, h, inside, site):
        self.emit('h', site)
        b = self.find(byP, K)
        if b is None:
            msg = self.nomem('e:nomem-seterr', site)
            if msg:
                self.error(msg)
            b = self.new(K)
        if b.handlers[h]:
            self.count['handler replaced'] += 1
        x = Handler()
        x.site, x.pc, x.msg, x.a7, x.inside = site, pc, None, self.a7, inside
        x.gosubs = self.mem[self.a4 - 2]
        b.handlers[h] = x

    def noseterr(self, byP, K, h):
        b = self.find(byP, K)
        if b and h is not None:
            b.handlers[h] = None

    def endseterr(self, byP, K, h, site):
        if self.last is None:
            return                      # before the first error it does nothing
        b = self.find(byP, K)
        msg = self.last
        if b and b.handlers[h]:
            x = b.handlers[h]
            if x.site == site:
                msg = x.msg             # None: a Goto has led here, and it took no error
            b.handlers[h] = None
        self.count['End SetErr reached'] += 1
        if msg:
            self.error(msg)

    # ------------------------------------------------------------ an error

    def inner(self):
        """The innermost block of all calls: a frame or one of the store, by stack address."""
        while self.store and self.store[-1].P < self.a7:
            self.count['stale block dropped'] += 1
            self.store.pop()
        self.steps = getattr(self, 'steps', 0) + 1
        if self.steps > 4000:
            raise Crash('the chain is a ring')
        if self.ptop is not None and self.ptop < self.a7:
            raise Crash('the chain leads below the stack pointer')
        if self.ptop is not None and (not self.store or self.ptop < self.store[-1].P):
            return Frame(self, self.ptop + 3, None)
        return self.store[-1] if self.store else self.main

    def drop(self, b):
        if isinstance(b, Frame):
            self.ptop = b.prev()
        else:
            while self.store.pop() is not b:
                self.count['stale block dropped'] += 1

    def taker(self):
        for b in reversed(self.store):
            if b.P >= self.a7 and any(b.handlers):
                break
        else:
            b = self.main
            if not any(b.handlers):
                return None, None
        return b, max(i for i, h in enumerate(b.handlers) if h)

    def error(self, msg):
        if getattr(self, 'running', 0):
            self.count['error in a deferred statement'] += 1
        self.running = 0
        to, h = self.taker()
        why = 'an error' if to else 'an error without a handler'
        while True:
            b = self.inner()
            if b is to:
                break
            self.whole(b, why)
            if b is self.main:
                self.emit('report', msg)
                raise Stop('report')
            self.drop(b)
        x = to.handlers[h]
        self.whole(to, why, x.inside)
        if self.ptop is not None:
            raise Crash('a frame is linked when a handler starts')
        self.a7, self.a4 = x.a7, TOP
        self.mem[self.a4 - 2] = x.gosubs
        x.msg = self.last = msg
        self.count['handler started'] += 1
        self.emit('H', x.site, msg)
        raise Jump(x.pc)

    def end(self, why):
        if getattr(self, 'running', 0):
            self.count[why + ' in a deferred statement'] += 1
        while True:
            b = self.inner()
            self.whole(b, 'End')
            if b is self.main:
                break
            self.drop(b)
        self.emit(why)
        raise Stop(why)

    def point(self, kind, id):
        msg = self.env.error(kind, id)
        if msg:
            self.count['error at ' + kind] += 1
            self.a7 -= 3
            self.error(msg)

    # --------------------------------------------------------------- calls

    def enter(self, name, back):
        self.push(back)
        self.push(self.a4)
        self.a4 = self.a7
        self.token()
        self.push(0)
        b = self.c.bodies[name]
        self.mem['proc', self.a4] = name
        self.mem['N', self.a4] = b.N
        if b.N:
            self.push(self.ptop)                # the link, at A4 - 3
            self.mem['P', self.a4] = None
            for _ in range(b.N):
                self.push(0)
            self.mem['P', self.a4] = self.a7
            self.ptop = self.a4 - 3
        self.pc = self.c.at[name]

    def returns(self, why, test, K):
        """Return and Pop Gosub: the block of the call, then the call.  test: the compiler has
        seen that something can wait here; without it the Return is an RTS."""
        P = self.a7 + (K if self.broken != 'a Return in a For of the caller' else 0)
        self.count['%s %s' % (why, 'with the test' if test else 'without the test')] += 1
        if not test:
            if self.store and self.store[-1].P == P \
                    and (any(self.store[-1].places) or any(self.store[-1].handlers)):
                raise Crash('something waits at a %s without the test' % why)
        elif self.c.bodies[self.procname()].subs:
            mine = self.store and self.store[-1].P == P
            self.count['%s with the test, %s' % (why, 'something there' if mine else 'nothing there')] += 1
            while self.store and self.store[-1].P < P:
                self.count['stale block dropped'] += 1
                self.store.pop()
            if self.store and self.store[-1].P == P:
                b = self.store[-1]
                self.whole(b, why)
                while self.store.pop() is not b:
                    self.count['stale block dropped'] += 1      # of calls that have ended
        back = self.pop()
        if self.p.checked:
            if self.mem[self.a4 - 2] != self.a7:
                raise Crash('Return without Gosub')
            self.mem[self.a4 - 2] = self.pop()
        if type(back) is not tuple or back[0] != 'gosub':
            raise Crash('Return to nowhere')
        return back[1]

    def leaves(self, l):
        """Only for wild.py: does the Goto behind a Pop Gosub leave a block of the caller in which
        something waits?  The spec lets that wait, and not for how long."""
        b = self.c.bodies[self.procname()]
        around = {x for x, _, _ in b.labels[l].around}
        m = next((s for s in reversed(self.store) if s.P >= self.a7), None)
        f = self.frame() if self.code_proc() else self.main
        m = m if m and (not f or m.P < f.P) else f
        for x in b.nodes[1:] if m and not self.leftopen else ():
            if x.gosub and x not in around and (
                    any(m.places[i] for i in range(x.base, x.base + x.own))
                    or x.handler and m.handlers[x.hbase]):
                self.leftopen = len(self.trace)

    def procend(self):
        """The end of a procedure: its subroutines still running, then its own block."""
        name = self.procname()
        while self.store and self.store[-1].P < self.a4:
            b = self.store[-1]
            if b.P < self.a7:
                self.count['stale block dropped'] += 1
            else:
                self.whole(b, 'the end of a procedure')
            while self.store.pop() is not b:
                self.count['stale block dropped'] += 1
        f = self.frame()
        if f:
            self.whole(f, 'the end of a procedure')
            if self.ptop != self.a4 - 3:
                raise Crash('another frame is linked at the end of a procedure')
            self.ptop = f.prev()

    def go(self):
        pc = 0
        while True:
            try:
                self.loop(pc)
            except Jump as j:
                pc = j.args[0]
            except Stop as s:
                return s.args[0]

    def loop(self, pc):
        code, env, count = self.c.code, self.env, self.count
        while True:
            i = code[pc]
            pc += 1
            op = i[0]
            if op == 'stmt':
                self.emit('s', i[1])
                if env.ctrlc(i[1]):
                    self.end('break')
                self.point('e:stmt', i[1])
            elif op == 'point':
                self.point(i[1], i[2])
            elif op == 'ends':
                self.ends(*i[1:])
            elif op == 'defer':
                count['Defer executed'] += 1
                count['Defer executed, block found by P' if i[1] else
                      'Defer executed, place at a constant address'] += 1
                self.defer(*i[1:])
            elif op == 'jmp':
                pc = i[1]
            elif op == 'branch':
                if not (env.ask(i[2], i[3]) and (i[2] != 'loop' or len(self.trace) < CALM)):
                    pc = i[1]
            elif op == 'again':
                if env.ask('loop', i[2]) and len(self.trace) < CALM:
                    pc = i[1]
            elif op == 'pass':
                self.emit('l', i[1])
            elif op == 'push':
                for _ in range(i[1]):
                    self.push('value')
            elif op == 'drop':
                for _ in range(i[1]):
                    if self.pop() != 'value':
                        raise Crash('a value of a block that is none')
            elif op == 'seterr':
                count['SetErr executed'] += 1
                self.seterr(*i[1:])
            elif op == 'noseterr':
                self.noseterr(*i[1:])
            elif op == 'endseterr':
                self.endseterr(*i[1:])
            elif op == 'goto':
                count['Goto'] += 1
                self.emit('g', i[1])
            elif op == 'on':
                if env.ask('on', i[1]):
                    count['On..Goto'] += 1
                    self.emit('g', i[1])
                    pc = i[2] if env.ask('which', i[1]) else i[3]
            elif op == 'gosub':
                if env.ask('call', i[2]) and len(self.trace) < CALM:
                    count['Gosub'] += 1
                    self.emit('c', i[2])
                    if self.p.checked:
                        self.push(self.mem[self.a4 - 2])
                        self.mem[self.a4 - 2] = self.a7
                    self.push(('gosub', pc))
                    pc = i[1]
            elif op == 'return':
                pc = self.returns('Return', i[1], i[2])
                self.emit('r')
            elif op == 'popgosub':
                self.returns('Pop Gosub', i[2], i[3])
                count['Pop Gosub'] += 1
                self.emit('g', i[1])
                self.leaves(i[4])
            elif op == 'call':
                if env.ask('call', i[2]) and len(self.trace) < CALM:
                    count['procedure called'] += 1
                    self.emit('c', i[2])
                    name = self.name(i[1])
                    self.enter(name, ('proc', pc))
                    pc = self.pc
            elif op == 'pret':
                self.procend()
                self.a7 = self.a4
                self.a4 = self.pop()
                back = self.pop()
                self.emit('r')
                if back == 'back':
                    return
                if type(back) is not tuple or back[0] != 'proc':
                    raise Crash('the end of a procedure to nowhere')
                pc = back[1]
            elif op == 'end':
                self.end('end')
            else:
                raise AssertionError(op)

    def name(self, pc):
        for n in self.p.procs:
            if self.c.at[n] == pc:
                return n


class Frame:
    """The block in the frame a4, read from the stack: the link at a4 - 3, place i at
    a4 - 4 - i."""
    def __init__(self, m, a4, N):
        self.m, self.a4 = m, a4
        self.token = m.mem.get(a4 - 1)
        self.N = m.mem.get(('N', a4)) if N is None else N
        if self.N is None:
            raise Crash('no block where the chain leads')
        self.P = m.mem.get(('P', a4))
        self.places = Cells(m.mem, a4 - 4, self.N)
        self.handlers = []

    def prev(self):
        v = self.m.mem.get(self.a4 - 3, 'nothing')
        if v is not None and type(v) is not int:
            raise Crash('the link of a block is gone')
        return v


class Cells:
    def __init__(self, mem, at, n):
        self.mem, self.at, self.n = mem, at, n

    def __len__(self):
        return self.n

    def __getitem__(self, i):
        assert 0 <= i < self.n
        v = self.mem[self.at - i]
        if v != 0 and not isinstance(v, Routine):
            raise Crash('a place holds something else')
        return v

    def __setitem__(self, i, v):
        assert 0 <= i < self.n
        self.mem[self.at - i] = v
