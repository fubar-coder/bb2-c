"""The reference: the decisions read literally.  No chain, no stack pointer, no order of
entries to rely on.  A block that is entered gets a Scope of its own with a set of Defers and
at most one handler; a call has the scopes that are open in it.  The program is walked as a
tree, a jump is an exception that carries the scope it goes to.

What is decided is written where it is done: 11 the pass is the scope, 13 the block of the
handler keeps its Defers, 14 the order and "reached again", 15 an error in a Defer drops what
that exit had still to run, 16 the end of the program, 17 calls, 18 the handler of a block
goes first, 24 no memory, 25 a For left without Pop For.

Where the spec leaves the runtime a choice (the Defers of a For left without Pop For, here
"loose") the reference looks at what the chain did next and accepts it only at the places the
spec names; everything else has to come out alike.
"""
from program import FOR, WHILE, REPEAT, IF, HEAD, CASE, ROOT, LIMIT, CALM, Env, Stop, Invalid
from collections import Counter


class Mismatch(Exception):
    pass


class Excluded(Exception):
    """From here on the spec promises nothing that could be compared."""


class Goto(Exception):
    def __init__(self, scope, label):
        self.scope, self.label = scope, label


class Handler(Exception):
    def __init__(self, scope):
        self.scope = scope


class Return(Exception):
    def __init__(self, call):
        self.call = call


class PopGosub(Exception):
    def __init__(self, call, label):
        self.call, self.label = call, label


class Item:
    __slots__ = ('site', 'number', 'what', 'time', 'block', 'around', 'maybe')

    def __init__(self, site, number, what, time, block):
        self.site, self.number, self.what, self.time = site, number, what, time
        self.block, self.around, self.maybe = block, (), False


class Scope:
    __slots__ = ('body', 'cells', 'popped', 'defers', 'handler', 'msg', 'since')

    def __init__(self, body, cells=0):
        self.body, self.cells, self.popped = body, cells, False
        self.defers = {}                # site -> Item
        self.handler = self.msg = None  # the SetErr statement; the error it took
        self.since = 0


class Call:
    __slots__ = ('kind', 'scopes', 'loose')

    def __init__(self, kind):
        self.kind, self.scopes, self.loose = kind, [], []


class Reference:
    """other: the finished run of the chain, limits: go on where the spec promises nothing."""
    def __init__(self, p, other, limits=False):
        self.p, self.env, self.other, self.limits = p, Env(p), other, limits
        self.left = set()               # the Defers of calls left by an assembler RTS
        self.at = 0                     # events so far
        self.calls = []
        self.exits = []                 # each (why, list of (call, scopes, which loose must
                                        # run))
        self.time = self.number = self.done = 0
        self.last = None
        self.count = Counter()

    def emit(self, *e):
        if self.at >= LIMIT:
            raise Stop('limit')
        if self.at >= len(self.other.trace) or self.other.trace[self.at] != e:
            if self.at < len(self.other.trace):
                have = self.other.trace[self.at]
                if have[0] == 'D' and have[2] in self.left:
                    raise Excluded('a Defer of a call left by RTS runs later')
            raise Mismatch(e)
        self.at += 1

    # ------------------------------------------------------------ the ends

    def loose(self, call, why):
        """The next event of the chain is a loose Defer of this call: that one."""
        if call.loose and self.at < len(self.other.trace):
            e = self.other.trace[self.at]
            if e[0] == 'D':
                for i in call.loose:
                    if i.number == e[2]:
                        have = sum(s.handler is not None for c in self.calls for s in c.scopes)
                        if (have, self.env.asked, self.done, why) == self.other.moment[self.at]:
                            return i
        return None

    def finish(self, plan, why):
        """Ends the scopes of the plan, from the inside out."""
        me = (why, plan)
        self.exits.append(me)
        for call, scopes, must in plan:
            for s in scopes:
                self.runloose(call, why)
                s.handler = None                                # 18: first
                while True:
                    self.runloose(call, why)
                    if not s.defers:
                        break
                    i = max(s.defers.values(), key=lambda i: i.time)    # 14
                    del s.defers[i.site]                        # each once, also when it fails
                    self.run(i)
            while True:
                self.runloose(call, why)
                left = [i for i in call.loose if must(i) and not i.maybe]
                if not left:
                    break
                i = max(left, key=lambda i: i.time)
                call.loose.remove(i)
                self.run(i)
        self.exits.remove(me)

    def runloose(self, call, why):
        while True:
            i = self.loose(call, why)
            if not i:
                return
            call.loose.remove(i)
            self.count['loose Defer run'] += 1
            self.run(i)

    def here(self, why, scopes=()):
        """Scopes of the running call, whose loose Defers may run now."""
        self.finish([(self.calls[-1], list(scopes), lambda i: False)], why)

    def whole(self, calls):
        return [(c, c.scopes[::-1], lambda i: True) for c in reversed(calls)]

    def run(self, i):
        self.emit('D', i.site, i.number)
        if i.what is None:
            self.point('e:lib', i.site)
        else:
            self.procedure(self.p.procs[i.what], 'deferred')

    # ------------------------------------------------------------ an error

    def error(self, msg):
        # the newest handler registered takes it
        found = [(s.since, n, m) for n, c in enumerate(self.calls)
                 for m, s in enumerate(c.scopes) if s.handler is not None]
        # 15: what the exits in progress had still to run, wherever it stands.  Of an End only
        # what lies inside the block of the handler: the program goes on in that one.
        # Left open: of an exit that runs a statement with that End, what lies in the block of the
        # handler and further out.  The rest of one exit is dropped or kept as a whole, as the
        # chain did it; a kept one waits as before and has to run once
        for k, (why, plan) in enumerate(self.exits):
            both = set()
            open_ = found and any(w == 'End' for w, _ in self.exits[k + 1:])
            for call, scopes, must in plan:
                far = []
                if found and (why == 'End' or open_):
                    _, n, m = max(found)
                    c = self.calls.index(call)
                    if c < n:
                        scopes, far = [], scopes
                    elif c == n:
                        inner = call.scopes[m + 1:]
                        far = [s for s in scopes if s not in inner]
                        scopes = [s for s in scopes if s in inner]
                    if why == 'End' and c < n:
                        continue
                for s in scopes:
                    self.count['Defer dropped'] += len(s.defers)
                    s.defers.clear()
                if open_ and why != 'End':
                    for s in far:
                        for i in list(s.defers.values()):
                            gone = self.other.dropped.get(i.number) == self.at
                            self.count['left open: Defer ' + ('dropped' if gone else 'kept')] += 1
                            both.add(gone)
                            if gone:
                                del s.defers[i.site]
                            if len(both) > 1:
                                raise Mismatch(('one rest', 'dropped in part'))
                for i in call.loose:
                    i.maybe = True
        self.exits = []
        if not found:
            self.finish(self.whole(self.calls), 'error')        # 16
            self.emit('report', msg)
            raise Stop('report')
        _, n, m = max(found)
        call = self.calls[n]
        s = call.scopes[m]
        # the calls and blocks inside that of the handler; its own block keeps its Defers (13)
        self.finish(self.whole(self.calls[n + 1:])
                    + [(call, call.scopes[:m:-1], lambda i: s in i.around)], 'error')
        del self.calls[n + 1:]
        del call.scopes[m + 1:]
        for x in call.scopes:
            x.popped = False if x is not s else x.popped
        s.msg = self.last = msg
        self.emit('H', s.handler[1], msg)
        raise Handler(s)

    def point(self, kind, id):
        msg = self.env.error(kind, id)
        if msg:
            self.error(msg)

    # ------------------------------------------------------------ the walk

    def go(self):
        try:
            c = Call('main')
            self.calls.append(c)
            c.scopes.append(Scope(self.p.main))
            self.text(self.p.main, c.scopes[0], lambda: self.end('end'))
        except Stop as s:
            return s.args[0]

    def end(self, why):
        self.finish(self.whole(self.calls), 'End')
        self.emit(why)
        raise Stop(why)

    def text(self, body, scope, last):
        """The statements of a block and its end, with the jumps and handlers that go to it."""
        stmts, i = body.stmts, 0
        handler = None
        while True:
            try:
                if handler:
                    for s in handler[2].stmts:
                        getattr(self, 'x_' + s[0])(*s[1:])
                    # End SetErr: the handler ends, the error it took is raised again
                    self.here('statement')
                    msg = self.last
                    if scope.handler is handler:
                        msg = scope.msg or msg
                    scope.handler = None
                    self.error(msg)
                while i < len(stmts):
                    s = stmts[i]
                    i += 1
                    getattr(self, 'x_' + s[0])(*s[1:])
                return last()
            except Goto as g:
                if g.scope is not scope:
                    raise
                i = next(n for n, s in enumerate(stmts) if s[0] == 'label' and s[1] == g.label)
                handler = None
            except Handler as h:
                if h.scope is not scope:
                    raise
                handler = scope.handler

    def block(self, body, cells=0):
        """A block, a branch or a pass, entered and ended."""
        s = Scope(body, cells)
        self.calls[-1].scopes.append(s)
        self.text(body, s, lambda: self.here('block', [s]))
        self.calls[-1].scopes.pop()

    def x_label(self, l):
        pass

    def x_stmt(self, id):
        self.emit('s', id)
        if self.env.ctrlc(id):
            self.end('break')
        self.point('e:stmt', id)

    def x_defer(self, id, what):
        self.emit('d', id)
        self.number += 1
        number = self.number
        self.here('statement')
        call = self.calls[-1]
        s = call.scopes[-1]
        if id in s.defers:
            self.done += 1
            return                                              # 14: keeps its place
        if self.left and self.other.registered.get(number) == 'again' \
                and not any(i.site == id for i in call.loose):
            raise Excluded('a Defer of a call left by RTS taken for the same one again')
        for i in call.loose:
            # the same block entered again while the Defer of the loop left still waits
            if i.site == id and self.other.registered.get(number) == 'again':
                call.loose.remove(i)
                s.defers[id] = i
                self.done += 1
                return
        self.time += 1
        i = Item(id, number, what, self.time, s.body)
        msg = self.env.error('e:nomem-defer', id)
        if msg:
            self.run(i)                                         # 24
            self.error(msg)
        s.defers[id] = i
        self.done += 1

    def x_seterr(self, id, b):
        if not b.stmts:
            return self.clrerr()
        self.emit('h', id)
        self.here('statement')
        s = self.calls[-1].scopes[-1]
        if s.handler is None:
            self.point('e:nomem-seterr', id)
        self.time += 1
        s.handler, s.msg, s.since = ['seterr', id, b], None, self.time

    def clrerr(self):
        self.here('statement')
        self.calls[-1].scopes[-1].handler = None

    def x_clrerr(self, id):
        if not any(c.kind in ('proc', 'deferred') for c in self.calls):
            self.clrerr()

    def x_if(self, id, then, other):
        self.point('e:if', id)
        if self.env.ask('branch', id):
            self.block(then)
        elif other:
            self.block(other)

    def x_select(self, id, head, cases):
        self.point('e:select', id)
        self.block(head, 1)
        for c in cases:
            self.point('e:case', id)
            if self.env.ask('case', id):
                self.block(c)
                break

    def more(self, id):
        return self.env.ask('loop', id) and self.at < CALM

    def x_for(self, id, b, cells):
        self.point('e:for', id)
        if not self.env.ask('first', id):
            return self.here('loop exit')                       # a loop without a pass
        while True:
            self.emit('l', id)
            self.block(b, cells)                                # 11: one pass
            self.point('e:next', id)                            # outside the pass
            if not self.more(id):
                return self.here('loop exit')

    def x_while(self, id, b):
        while True:
            self.point('e:while', id)
            if not self.more(id):
                return self.here('loop exit')
            self.emit('l', id)
            self.block(b)

    def x_repeat(self, id, b, forever):
        while True:
            self.emit('l', id)
            self.block(b)
            if not forever:
                self.point('e:until', id)
                if not self.more(id):
                    return self.here('loop exit')

    def x_pop(self, id, block, kind):
        scopes = self.calls[-1].scopes
        n = max(n for n, s in enumerate(scopes) if s.body.id == block)
        self.here('Pop', scopes[:n - 1 if n else None:-1])
        scopes[n].popped = True

    def x_goto(self, id, l):
        self.emit('g', id)
        call = self.calls[-1]
        n = max(n for n, s in enumerate(call.scopes)
                if any(x[0] == 'label' and x[1] == l for x in s.body.stmts))
        out, kept = call.scopes[:n:-1], []
        for k, s in enumerate(out):
            if s.body.kind == FOR and not s.popped:
                out, kept = out[:k], out[k:]                    # 25: still open
                break
        if any(s.body.kind == HEAD and not s.popped for s in out):
            self.excluded('Goto out of a Select in front of its first Case, without Pop Select')
        if kept:
            if any(s.cells and not s.popped for s in kept):
                self.excluded('For with values on the stack left without Pop For')
            if any(s.handler for s in kept):
                self.excluded('handler in a For left without Pop For')
        if out:
            self.here('Goto', out)
        for k, s in enumerate(kept):
            for i in s.defers.values():
                self.count['Defer left in a For without Pop For' if s.body.kind == FOR else
                           'Defer left in a block around it'] += 1
                i.around = call.scopes[:n + len(kept) - k]
                call.loose.append(i)
        del call.scopes[n + 1:]
        call.scopes[n].popped = False
        raise Goto(call.scopes[n], l)

    def excluded(self, why):
        if not self.limits:
            raise Excluded(why)

    def sub(self, name):
        """A Gosub up to its Return; the label of a Pop Gosub or None."""
        c = Call('sub')
        self.calls.append(c)
        body = self.p.subs[name][0]
        c.scopes.append(Scope(body))
        try:
            self.text(body, c.scopes[0], lambda: self.x_return(0))
        except Return as r:
            if r.call is not c:
                raise
        except PopGosub as r:
            if r.call is not c:
                raise
            return r.label
        return None

    def x_gosub(self, id, name):
        self.point('e:gosub', id)
        if not self.env.ask('call', id) or self.at >= CALM:
            return
        self.emit('c', id)
        l = self.sub(name)
        if l is not None:
            s = self.calls[-1].scopes[-1]
            if not any(x[0] == 'label' and x[1] == l for x in s.body.stmts):
                raise Excluded('Pop Gosub and Goto out of the block of the Gosub')
            raise Goto(s, l)

    def leavecall(self):
        call = self.calls[-1]
        self.finish(self.whole([call]), 'call')                 # the call is still whole
        self.calls.pop()
        return call

    def x_return(self, id):
        call = self.leavecall()
        self.emit('r')
        raise Return(call)

    def x_popgosub(self, id, l):
        call = self.leavecall()
        self.emit('g', id)
        raise PopGosub(call, l)

    def procedure(self, body, kind):
        c = Call(kind)
        self.calls.append(c)
        c.scopes.append(Scope(body))
        try:
            self.text(body, c.scopes[0], lambda: self.x_pret(0))
        except Return as r:
            if r.call is not c:
                raise

    def x_call(self, id, name):
        self.point('e:call', id)
        if self.env.ask('call', id) and self.at < CALM:
            self.emit('c', id)
            self.procedure(self.p.procs[name], 'proc')

    def x_pret(self, id):
        n = max(n for n, c in enumerate(self.calls) if c.kind in ('proc', 'deferred'))
        call = self.calls[n]
        self.finish(self.whole(self.calls[n:]), 'call')
        del self.calls[n:]
        self.emit('r')
        raise Return(call)

    def x_rts(self, id):
        n = max(n for n, c in enumerate(self.calls) if c.kind in ('proc', 'deferred'))
        call = self.calls[n]
        for c in self.calls[n:]:
            self.left.update(i.number for s in c.scopes for i in s.defers.values())
            self.left.update(i.number for i in c.loose)
        del self.calls[n:]
        self.emit('r')
        raise Return(call)

    def x_end(self, id):
        self.end('end')
