"""The chain as designed: one stack of entries, the newest last; an entry has the stack
pointer P and the depth d of its statement.  The program is compiled to flat code; what
the compiler knows at a place (d, and K, the cells the open blocks have on the stack) is an
operand, everything else has to come from the stack pointer and the chain.

The stack is real memory: addresses fall, a push writes, so a return address that was
given up is overwritten by the next deferred statement.
"""
from program import FOR, WHILE, REPEAT, IF, HEAD, CASE, ROOT, LIMIT, CALM, Env, Stop, Invalid
from collections import Counter

TOP = 1000000

# the exits as the reference names them
KIND = {'Return': 'call', 'Pop Gosub': 'call', 'the end of a procedure': 'call',
        'an error': 'error', 'an error without a handler': 'error', 'End': 'End',
        'Goto': 'Goto', 'Pop': 'Pop', 'loop exit': 'loop exit',
        'the next Defer': 'statement', 'the next SetErr': 'statement', 'End SetErr': 'statement',
        'ClrErr or an empty SetErr': 'statement'}


class Crash(Exception):
    """What a real program would not survive."""


class Jump(Exception):
    """A handler takes an error: everything nested is left."""


# ----------------------------------------------------------------- compiler

class Code:
    def __init__(self, p):
        self.p, self.code, self.at = p, [], {}
        self.nested, self.inhandler = 0, set()      # the statements in the body of a handler
        self.unit(p.main, None, 'end')
        for name, (b, proc) in p.subs.items():
            self.at[name] = len(self.code)
            self.unit(b, proc, 'return')
        for name, b in p.procs.items():
            self.at[name] = len(self.code)
            self.unit(b, name, 'pret')
        for i in self.code:
            if i[0] in ('jmp', 'branch', 'again', 'gosub', 'seterr', 'call'):
                if i[1] not in self.at:
                    raise Invalid(i)
                i[1] = self.at[i[1]]

    def emit(self, *i):
        self.code.append(list(i))

    def mark(self, name):
        self.at[name] = len(self.code)

    def unit(self, b, proc, last):
        self.proc, self.open = proc, [[b, 0, False]]      # Body, cells, popped
        self.body(b)
        self.emit(last)

    def d(self):
        return len(self.open) - 1

    def K(self):
        return sum(c for _, c, popped in self.open if not popped)

    def clear(self, why, d=None):
        self.emit('clear', self.d() if d is None else d, self.K(), why)

    def block(self, b, cells, why, clear=True):
        self.open.append([b, cells, False])
        self.body(b)
        self.closed()
        if clear:
            self.clear(why)
        self.open.pop()

    def closed(self):
        if any(o[2] for o in self.open):
            raise Invalid('a block ends behind a Pop')

    @staticmethod
    def own(b):
        """A Defer or SetErr directly in the body; the body of a handler is no block."""
        for s in b.stmts:
            if s[0] in ('defer', 'seterr'):
                return True
        return False

    def body(self, b):
        for s in b.stmts:
            if self.nested:
                self.inhandler.add(s[1])
            getattr(self, 'x_' + s[0])(*s[1:])

    def x_label(self, l):
        self.closed()
        self.at['L', l] = len(self.code)

    def x_stmt(self, id):
        self.emit('stmt', id)

    def x_defer(self, id, what):
        if what and what not in self.p.procs:
            raise Invalid(what)
        self.emit('defer', self.d(), self.K(), id, what)

    def x_seterr(self, id, b):
        if not b.stmts:
            self.emit('noseterr', self.d(), self.K(), id)
            return
        self.emit('seterr', ('H', id), self.d(), self.K(), id)
        self.emit('jmp', ('HE', id))
        self.mark(('H', id))
        self.nested += 1
        self.body(b)
        self.nested -= 1
        self.closed()
        self.emit('endseterr', self.d(), self.K(), id)
        self.mark(('HE', id))

    def x_clrerr(self, id):
        if not self.proc:
            self.emit('clrerr', self.d(), self.K(), id)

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

    def loopexit(self, b, cells):
        """A loop that holds entries only in a block inside it: at its exit."""
        if not self.own(b):
            self.open.append([b, cells, False])
            self.clear('loop exit')
            self.open.pop()

    def x_for(self, id, b, cells):
        self.emit('point', 'e:for', id)
        self.emit('push', cells)
        self.emit('branch', ('X', id), 'first', id)
        self.mark(('T', id))
        self.emit('pass', id)
        self.block(b, cells, 'Next', self.own(b))
        self.emit('point', 'e:next', id)
        self.emit('again', ('T', id), id)
        self.mark(('X', id))
        self.loopexit(b, cells)
        self.emit('drop', cells)

    def x_while(self, id, b):
        self.mark(('T', id))
        self.emit('point', 'e:while', id)
        self.emit('branch', ('X', id), 'loop', id)
        self.emit('pass', id)
        self.block(b, 0, 'Wend', self.own(b))
        self.emit('jmp', ('T', id))
        self.mark(('X', id))
        self.loopexit(b, 0)

    def x_repeat(self, id, b, forever):
        self.mark(('T', id))
        self.emit('pass', id)
        self.block(b, 0, 'Forever' if forever else 'Until', self.own(b))
        if forever:
            self.emit('jmp', ('T', id))
            return
        self.emit('point', 'e:until', id)
        self.emit('again', ('T', id), id)
        self.loopexit(b, 0)

    def find(self, id, kind):
        for i in range(len(self.open) - 1, 0, -1):
            if self.open[i][0].id == id and self.open[i][0].kind == kind:
                return i
        raise Invalid('pop')

    def x_pop(self, id, block, kind):
        i = self.find(block, kind)
        self.emit('note', 'Pop ' + kind)
        self.clear('Pop', i)
        o = self.open[i]
        if not o[2]:
            self.emit('drop', o[1])
        o[2] = True

    def x_goto(self, id, l):
        depth = None
        for i, o in enumerate(self.open):
            if any(s[0] == 'label' and s[1] == l for s in o[0].stmts):
                depth = i
        if depth is None or self.open[depth][2]:
            raise Invalid('goto')       # no such label, or in a block a Pop has removed
        self.emit('goto', id)
        last = None
        for i in range(len(self.open) - 1, depth, -1):
            if self.open[i][0].kind == FOR and not self.open[i][2]:
                self.emit('note', 'Goto out of a For without Pop For')
                break
            last = i
        if last is not None:
            self.clear('Goto', last)
        self.emit('jmp', ('L', l))
        self.away()

    def away(self):
        for o in self.open:
            o[2] = False

    def x_gosub(self, id, name):
        self.emit('point', 'e:gosub', id)
        self.emit('gosub', name, id)

    def empty(self):
        if self.K():
            raise Invalid('values of a block above the return address')

    def x_return(self, id):
        self.empty()
        self.emit('return')
        self.away()

    def x_popgosub(self, id, l):
        self.empty()
        self.emit('popgosub', id)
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

class Entry:
    __slots__ = ('P', 'd', 'site', 'handler', 'what', 'number', 'msg', 'pc', 'a4', 'token',
                 'gosubs', 'doomed')

    def __init__(self):
        self.doomed = False


class Exit:
    """An unwinding in progress: inside(entry) says whether its place lies further out; mark
    is the length of the chain when the deferred statement started, so what lies below it
    down to the place is what this exit had still to run."""
    __slots__ = ('inside', 'mark', 'why')

    def __init__(self, inside, why):
        self.inside, self.mark, self.why = inside, 0, why


class Chain:
    """broken: the name of a rule broken on purpose, or None."""
    def __init__(self, p, broken=None):
        self.p, self.env, self.broken = p, Env(p), broken
        self.trace = []
        self.moment = {}                # for a Defer event where the program is: handlers in
                                        # the chain, questions asked, finished Defer statements,
                                        # the exit
        self.registered = {}            # number of the Defer -> 'new' or 'again'
        self.count = Counter()
        self.c = Code(p)
        self.mem = {}
        self.a7 = TOP
        self.chain, self.exits = [], []
        self.number = self.tokens = 0
        self.last = None
        self.a4 = self.a7
        self.token()
        self.push(0)                    # the head of the list of Gosubs

    # the stack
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

    # the chain
    def running(self, e, K):
        return self.a7 <= e.P <= self.a7 + K

    def exit(self, why, inside):
        """Takes the entries from the top down to a place and runs the Defers."""
        x = Exit(inside, why)
        self.exits.append(x)
        n = 0
        while self.chain and inside(self.chain[-1]):
            e = self.chain[-1]
            if self.broken != 'entry stays while it runs' or e.handler:
                self.chain.pop()
            x.mark = self.chain.index(e) if e in self.chain else len(self.chain)
            if e.handler:
                self.count['handler ended by ' + why] += 1
                continue
            if e.doomed and why != 'End':
                continue
            n += 1
            self.count['Defer run by ' + why] += 1
            self.run(e.site, e.number, e.what, e)
            if self.broken == 'entry stays while it runs':
                self.chain.remove(e)
        self.exits.pop()
        if n > 1:
            self.count['exit with several Defers'] += 1

    def run(self, site, number, what, e=None):
        self.moment[len(self.trace)] = (sum(x.handler for x in self.chain), self.env.asked,
                                        len(self.registered),
                                        KIND.get(self.exits[-1].why, 'block') if e else None)
        self.emit('D', site, number)
        if e and self.mem.get(e.a4 - 1) != e.token:
            raise Crash('the frame of the Defer is gone')
        a7, a4 = self.a7, self.a4
        if what is None:
            self.push('library')
            self.point('e:lib', site)
            self.pop()
        else:
            self.count['Defer of a Statement'] += 1
            self.enter(self.c.at[what], 'back')
            self.loop(self.pc)
        if (a7, a4) != (self.a7, self.a4):
            raise Crash('stack pointer behind a deferred statement')

    def clear(self, d, K, why):
        a7 = self.a7
        # P < A7: of a call further in, only met by a drop
        self.exit(why, lambda e: e.P < a7 or e.P <= a7 + K and e.d >= d)

    def defer(self, d, K, site, what):
        self.emit('d', site)
        self.number += 1
        number = self.number
        if self.broken != 'a Defer leaves deeper entries':
            self.clear(d + 1, K, 'the next Defer')
        if self.broken != 'no search':
            for e in reversed(self.chain):
                if not self.running(e, K) or e.d != d:
                    break
                if not e.handler and e.site == site:
                    self.count['Defer reached again'] += 1
                    self.registered[number] = 'again'
                    if self.broken == 'reached again moves':
                        self.chain.remove(e)
                        break
                    return
            else:
                e = None
            if self.registered.get(number) == 'again':
                self.chain.append(e)
                return
        msg = self.env.error('e:nomem-defer', site)
        if msg:
            self.count['error at e:nomem-defer'] += 1
            self.run(site, number, what)
            self.error(msg)
        self.registered[number] = 'new'
        e = Entry()
        e.P, e.d, e.site, e.what, e.number, e.handler = self.a7, d, site, what, number, False
        e.a4, e.token = self.a4, self.mem[self.a4 - 1]
        top = self.chain[-1] if self.chain else None
        if (top and top.handler and top.d == d and self.running(top, K)
                and self.broken != 'Defer above the handler'):
            self.count['Defer linked below the handler'] += 1
            self.chain.insert(-1, e)
        else:
            self.chain.append(e)
        self.sorted()

    def sorted(self):
        """The order the comparisons rely on: P falls, within a call d rises."""
        if len(self.chain) > 1 and not self.broken:
            for a, b in zip(self.chain[:-1], self.chain[1:]):
                if b.P > a.P or b.P == a.P and b.d < a.d:
                    self.count['chain out of order'] += 1

    def ownhandler(self, d, K):
        top = self.chain[-1] if self.chain else None
        return top if top and top.handler and top.d == d and self.running(top, K) else None

    def noseterr(self, d, K, why):
        if self.broken == 'ClrErr runs the Defers':
            self.clear(d, K, why)
            return
        self.clear(d + 1, K, why)
        if self.ownhandler(d, K):
            self.chain.pop()
        if self.broken == 'ClrErr removes the Defers':
            while self.chain and self.running(self.chain[-1], K) and self.chain[-1].d == d:
                self.chain.pop()

    def seterr(self, pc, d, K, site):
        self.emit('h', site)
        self.clear(d + 1, K, 'the next SetErr')
        old = self.ownhandler(d, K)
        if old:
            self.count['handler replaced'] += 1
            self.chain.pop()
            if self.broken == 'SetErr removes the Defers':
                while self.chain and self.running(self.chain[-1], K) and self.chain[-1].d == d:
                    self.chain.pop()
        else:
            msg = self.env.error('e:nomem-seterr', site)
            if msg:
                self.count['error at e:nomem-seterr'] += 1
                self.error(msg)
        e = Entry()
        e.P, e.d, e.site, e.handler, e.msg, e.pc = self.a7, d, site, True, None, pc
        e.gosubs = self.mem[self.a4 - 2]
        self.chain.append(e)
        self.sorted()

    def endseterr(self, d, K, site):
        self.clear(d + 1, K, 'End SetErr')
        msg = self.last
        h = self.ownhandler(d, K)
        if h:
            if h.site == site and h.msg:
                msg = h.msg
            self.chain.pop()
        self.count['End SetErr reached'] += 1
        self.error(msg)

    def newest(self):
        for i in range(len(self.chain) - 1, -1, -1):
            if self.chain[i].handler and self.chain[i].P >= self.a7:
                return self.chain[i]
        return None

    def drop(self, handler):
        """An error in a deferred statement: what the exits in progress had still to run goes,
        down to the place of the outermost one.  A handler among it stays.  The place of an End
        is the handler that takes the error, since the program goes on in it."""
        if self.broken == 'an error drops nothing':
            return
        exits = self.exits
        if self.broken == 'only the inner exit is dropped':
            exits = exits[-1:]
        if self.broken == 'all from the inner to the outer place is dropped' and exits:
            x = Exit(exits[0].inside, exits[0].why)
            x.mark = exits[-1].mark
            exits = [x]
        mark = len(self.chain)
        for x in reversed(exits):       # the inner ones lie higher in the chain
            mark = min(mark, x.mark)    # an End inside can have run what x had still to run
            i = mark - 1
            if self.broken == 'everything down to the place is dropped':
                i = len(self.chain) - 1
            while i >= 0 and x.inside(self.chain[i]):
                e = self.chain[i]
                if e is handler and (self.broken == 'the drop ends at the handler' or x.why == 'End'
                                     and self.broken != 'End drops below the handler'):
                    if x.why == 'End' and i:
                        self.count['End failed, Defers from the handler on kept'] += sum(
                            not k.handler for k in self.chain[:i])
                    break
                if e.handler:
                    if self.broken == 'the drop takes handlers' and e is not handler:
                        del self.chain[i]
                    else:
                        self.count['handler in the range of a drop'] += 1
                elif self.broken == 'dropped only when met':
                    e.doomed = True
                else:
                    self.count['Defer dropped, exit by ' + x.why] += 1
                    if handler and i < self.chain.index(handler):
                        self.count['Defer dropped from below the handler'] += 1
                    del self.chain[i]
                i -= 1
            mark = min(mark, i + 1)

    def error(self, msg):
        h = self.newest()
        if self.exits:
            for x in self.exits:
                self.count['error in a Defer run by ' + x.why] += 1
            if len(self.exits) > 1:
                self.count['error in nested exits'] += 1
                if any(x.why == 'End' for x in self.exits[1:]) and h:
                    self.count['error in an End inside another exit, a handler takes it'] += 1
                    if self.exits[0].why != 'End' and self.exits[0].inside(h):
                        self.count['... the outer exit reaches below that handler'] += 1
            if h and self.exits[-1].inside(h):
                self.count['error in a Defer, handler inside the exit: ' + self.exits[-1].why] += 1
        self.drop(h)
        self.exits = []
        if h is None:
            self.exit('an error without a handler', lambda e: True)
            self.emit('report', msg)
            raise Stop('report')
        # the place as a key: an End inside this exit can take the record of h away
        self.exit('an error', lambda e: e.P < h.P or e.P == h.P and e.d > h.d)
        if not self.broken and self.chain[-1] is not h:
            raise Crash('the unwinding did not end at the handler')
        self.chain = [e for e in self.chain if not e.doomed] if self.broken == \
            'dropped only when met' else self.chain
        self.a7 = h.P
        self.a4 = TOP
        self.mem[self.a4 - 2] = h.gosubs
        h.msg = self.last = msg
        self.count['handler started'] += 1
        self.emit('H', h.site, msg)
        raise Jump(h.pc)

    def point(self, kind, id):
        msg = self.env.error(kind, id)
        if msg:
            self.count['error at ' + kind] += 1
            if len(self.exits):
                self.count['error at %s in a deferred statement' % kind] += 1
            elif id in self.c.inhandler:
                self.count['error at %s in the body of a handler' % kind] += 1
            self.a7 -= 3                # inside a library
            self.error(msg)

    # calls
    def enter(self, pc, back):
        self.push(back)
        self.push(self.a4)
        self.a4 = self.a7
        self.token()
        self.push(0)
        self.pc = pc

    def leavecall(self, why):
        """Return and Pop Gosub: the Defers first, then the call."""
        old = self.a7
        inside = lambda e: e.P <= old
        if self.broken == 'the call is touched first':
            back = self.unlink(why)
            self.exit(why, inside)
            return back
        self.exit(why, inside)
        return self.unlink(why)

    def unlink(self, why):
        back = self.pop()
        if self.p.checked:
            if self.mem[self.a4 - 2] != self.a7:
                raise Crash('Return without Gosub')
            self.mem[self.a4 - 2] = self.pop()
        if type(back) is not tuple or back[0] != 'gosub':
            raise Crash('Return to nowhere')
        return back[1]

    def end(self, why):
        self.exit('End', lambda e: True)
        self.emit(why)
        raise Stop(why)

    def go(self):
        """The whole program; the reason of its end."""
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
                    count['Ctrl-C'] += 1
                    self.end('break')
                self.point('e:stmt', i[1])
            elif op == 'point':
                self.point(i[1], i[2])
            elif op == 'clear':
                self.clear(i[1], i[2], i[3])
            elif op == 'defer':
                count['Defer executed'] += 1
                if i[3] in self.c.inhandler:
                    count['Defer executed in the body of a handler'] += 1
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
                self.a7 += i[1]
            elif op == 'seterr':
                count['SetErr executed'] += 1
                self.seterr(*i[1:])
            elif op in ('clrerr', 'noseterr'):
                count[op] += 1
                self.noseterr(i[1], i[2], 'ClrErr or an empty SetErr')
            elif op == 'endseterr':
                self.endseterr(*i[1:])
            elif op == 'goto':
                count['Goto'] += 1
                self.emit('g', i[1])
            elif op == 'note':
                count[i[1]] += 1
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
                pc = self.leavecall('Return')
                count['Return'] += 1
                self.emit('r')
            elif op == 'popgosub':
                self.leavecall('Pop Gosub')
                count['Pop Gosub'] += 1
                self.emit('g', i[1])
            elif op == 'call':
                if env.ask('call', i[2]) and len(self.trace) < CALM:
                    count['procedure called'] += 1
                    self.emit('c', i[2])
                    self.enter(i[1], ('proc', pc))
                    pc = i[1]
            elif op == 'pret':
                base = self.a4
                self.exit('the end of a procedure', lambda e: e.P < base)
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
