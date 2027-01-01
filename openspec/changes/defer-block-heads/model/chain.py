"""The chain as designed: one stack of entries, the newest last; an entry has the stack
pointer P and the depth d of its statement.  The program is compiled to flat code; what
the compiler knows at a place (d, and K, the cells the open blocks have on the stack) is an
operand, everything else has to come from the stack pointer and the chain.

The stack is real memory: addresses fall, a push writes, so a return address that was
given up is overwritten by the next deferred statement.
"""
from program import FOR, WHILE, REPEAT, IF, HEAD, CASE, ROOT, LIMIT, CALM, Env, Stop, Invalid, bodies_of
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


# the stack is wrong by the program itself: nothing behind it can be compared
WRONG = 'Return to nowhere', 'Return without Gosub', 'a value of a block that is none'


class Jump(Exception):
    """A handler takes an error: everything nested is left."""


# ----------------------------------------------------------------- compiler

def around(p):
    """label -> ids of the blocks around it, from the outside in."""
    out = {}

    def walk(b, ids):
        for s in b.stmts:
            if s[0] == 'label':
                out[s[1]] = ids
            for c in bodies_of(s):
                walk(c, ids if s[0] == 'seterr' else ids + [c.id])
    for b in [p.main] + [b for b, _ in p.subs.values()] + list(p.procs.values()):
        walk(b, [])
    return out


class Code:
    def __init__(self, p):
        self.p, self.code, self.at = p, [], {}
        self.nested, self.inhandler = 0, set()      # the statements in the body of a handler
        self.around = around(p)
        self.unit(p.main, None, 'end')
        for name, (b, proc) in p.subs.items():
            self.at[name] = len(self.code)
            self.unit(b, proc, 'return')
        for name, b in p.procs.items():
            self.at[name] = len(self.code)
            self.unit(b, name, 'pret')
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
        if l not in self.around:
            raise Invalid('goto')
        depth = 0
        for o, number in zip(self.open[1:], self.around[l]):
            if o[0].id != number:
                break
            depth += 1
        if self.open[depth][2]:
            raise Invalid('goto')       # in a block a Pop has removed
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

    def x_ongoto(self, id, l, m):
        """On x Goto l, m.  The compiler leaves every block as it is."""
        self.closed()
        self.emit('on', id, ('L', l), ('L', m))

    def away(self):
        for o in self.open:
            o[2] = False

    def x_gosub(self, id, name):
        self.emit('point', 'e:gosub', id)
        self.emit('gosub', name, id)

    def outer(self):
        if self.K() and not self.p.inside:
            raise Invalid('values of a block above the return address')

    def x_return(self, id):
        self.outer()
        self.emit('return')
        self.away()

    def x_popgosub(self, id, l):
        self.outer()
        self.emit('popgosub', id)
        self.emit('jmp', ('L', l))
        self.away()

    def x_call(self, id, name):
        self.emit('point', 'e:call', id)
        self.emit('call', name, id)

    def x_pret(self, id):
        self.emit('pret')
        self.away()

    def x_rts(self, id):
        self.emit('rts')
        self.away()

    def x_end(self, id):
        self.emit('end')
        self.away()


# ------------------------------------------------------------------ runtime

class Entry:
    """A record.  empty: a Defer without a routine: its statement runs already, or an error has
    dropped it; it only goes.

    Records are used again as in the runtime: the one that became free last is taken first.
    serial tells the uses of a record apart; it, runs and why serve only the checks, the counts
    and the reference."""
    __slots__ = ('P', 'd', 'site', 'handler', 'what', 'number', 'msg', 'pc', 'a4', 'token',
                 'gosubs', 'empty', 'serial', 'runs', 'why')

    def __init__(self):
        self.serial = 0


ALL = 0                                 # the key of End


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
        self.allocs = None              # every new entry can need memory
        self.c = Code(p)
        self.mem = {}
        self.a7 = TOP
        self.chain, self.free, self.serials = [], [], 0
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

    def record(self):
        e = self.free.pop() if self.free else Entry()
        self.serials += 1
        if e.serial:
            self.count['record used again'] += 1
        e.serial = self.serials
        e.empty, e.runs, e.why = False, False, None
        return e

    def take(self, e=None):
        """Takes the newest entry off, or e."""
        e = e or self.chain[-1]
        self.chain.remove(e)
        if not self.broken:
            self.count['entry taken off while a running one stays'] += any(x.runs for x in self.chain)
        self.free.append(e)

    def stale(self):
        """What a call has left that ended with an assembler RTS goes without running."""
        while self.chain and self.chain[-1].P < self.a7:
            self.count['stale entry taken off'] += 1
            self.take()

    def exit(self, why, key):
        """The end of a block or a call, key = (limit, d), or End: takes the entries from the
        top down to the one that stays and runs the Defers."""
        self.stale()
        stay = None
        if key is not ALL:
            for e in reversed(self.chain):
                if not (e.P <= key[0] and e.d >= key[1]):
                    stay = e
                    break
        self.unwind(why, stay)

    def unwind(self, why, stay, error=False):
        """Down to the entry stay, None: all."""
        n = 0
        unwinding = False
        while (self.chain[-1] if self.chain else None) is not stay:
            if not self.chain:
                raise Crash('the entry that stays has gone')
            e = self.chain[-1]
            if e.handler:
                self.count['handler ended by ' + why] += 1
                self.take(e)
                if unwinding:
                    self.count['End removed the handler an unwinding went to'] += 1
                    unwinding = False
            elif e.empty:
                if why != 'End' and not error:
                    raise Crash('a removal met an entry without a routine')
                if error and self.broken == 'dropped only when met':
                    for x in self.siblings(e):
                        x.empty = True
                if why == 'End' and e.runs:
                    self.count['End took a running entry off'] += 1
                    unwinding = unwinding or e.why == 'an error'
                self.take(e)                        # its statement does not come back
                if self.broken == 'a running entry is run again' and e.runs:
                    self.running_defer(self.again(e), why)
            else:
                n += 1
                self.running_defer(e, why)
        if n > 1:
            self.count['exit with several Defers'] += 1

    def again(self, old):                           # only for the rule broken on purpose
        e = self.record()
        for k in ('P', 'd', 'site', 'handler', 'what', 'number', 'a4', 'token'):
            setattr(e, k, getattr(old, k))
        self.chain.append(e)
        return e

    def running_defer(self, e, why):
        self.count['Defer run by ' + why] += 1
        e.empty, e.runs, e.why = True, True, why
        serial = e.serial
        self.run(e.site, e.number, e.what, e)
        self.stale()
        if not self.chain or self.chain[-1] is not e or e.serial != serial:
            raise Crash('an entry lies above the one that has run')
        self.take(e)

    def run(self, site, number, what, e=None):
        self.moment[len(self.trace)] = (sum(x.handler for x in self.chain), self.env.asked,
                                        len(self.registered),
                                        KIND.get(e.why, 'block') if e else None)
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
        self.exit(why, (self.a7 + K, d))

    def defer(self, d, K, site, what):
        self.emit('d', site)
        self.stale()
        self.number += 1
        number = self.number
        if self.broken != 'a Defer leaves deeper entries':
            self.clear(d + 1, K, 'the next Defer')
        if self.broken != 'no search':
            for e in reversed(self.chain):
                if not self.running(e, K) or e.d != d:
                    break
                if not e.handler and e.site == site:
                    if e.empty:
                        raise Crash('reached again while it runs')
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
        e = self.record()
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
            self.take()
        if self.broken == 'ClrErr removes the Defers':
            while self.chain and self.running(self.chain[-1], K) and self.chain[-1].d == d:
                self.take()

    def seterr(self, pc, d, K, site):
        self.emit('h', site)
        self.stale()
        self.clear(d + 1, K, 'the next SetErr')
        old = self.ownhandler(d, K)
        if old:
            self.count['handler replaced'] += 1
            self.take()
            if self.broken == 'SetErr removes the Defers':
                while self.chain and self.running(self.chain[-1], K) and self.chain[-1].d == d:
                    self.take()
        else:
            msg = self.env.error('e:nomem-seterr', site)
            if msg:
                self.count['error at e:nomem-seterr'] += 1
                self.error(msg)
        e = self.record()
        e.P, e.d, e.site, e.handler, e.msg, e.pc = self.a7, d, site, True, None, pc
        e.gosubs = self.mem[self.a4 - 2]
        self.chain.append(e)
        self.sorted()

    def endseterr(self, d, K, site):
        if self.last is None:
            return                      # before the first error it does nothing
        self.clear(d + 1, K, 'End SetErr')
        msg = self.last
        h = self.ownhandler(d, K)
        if h:
            if h.site == site:
                msg = h.msg             # None: a Goto has led here, and it took no error
            self.take()
        self.count['End SetErr reached'] += 1
        if msg:
            self.error(msg)

    def newest(self):
        for e in reversed(self.chain):
            if e.handler and e.P >= self.a7:
                return e
        return None

    def siblings(self, e):
        """The Defers of the block of e that wait.  They lie directly below it, with its P and
        d, and so does no handler: that of the block has gone before its Defers run."""
        out = []
        for x in reversed(self.chain[:self.chain.index(e)]):
            if x.handler:
                break
            elif x.d != e.d and self.broken != 'the depth is not compared':
                break
            elif x.P != e.P and self.broken != 'the call is not compared':
                break
            elif not x.empty:
                out.append(x)
        return out

    def waiting(self, x):
        return not x.handler and not x.empty

    def drop(self, handler):
        """An error, the first step: a Defer whose statement runs has failed, and the other ones of
        its block lose their routine.  Nothing runs before that."""
        now = [e for e in reversed(self.chain) if e.runs]
        if self.broken in ('an error drops nothing', 'dropped only when met'):
            return
        if self.broken == 'only the topmost running entry drops':
            now = now[:1]
        for e in now:
            if self.broken == 'the whole exit is dropped':
                todo = [x for x in self.chain[:self.chain.index(e)] if self.waiting(x)]
            else:
                todo = self.siblings(e)
            for x in todo:
                self.count['Defer dropped, exit by ' + e.why] += 1
                if handler in self.chain and self.chain.index(x) < self.chain.index(handler):
                    if not self.broken:
                        raise Crash('a Defer dropped below the handler')
                x.empty = True

    def error(self, msg):
        h = self.newest()
        self.reached(h)
        # the second step, from the top to the handler or to the end of the chain
        if h is None:
            self.unwind('an error without a handler', None, True)
            self.emit('report', msg)
            raise Stop('report')
        self.unwind('an error', h, True)
        self.a7 = h.P
        self.a4 = TOP
        self.mem[self.a4 - 2] = h.gosubs
        h.msg = self.last = msg
        self.count['handler started'] += 1
        self.emit('H', h.site, msg)
        raise Jump(h.pc)

    def reached(self, h):
        """Counts the places an error comes from."""
        count = self.count
        now = [e for e in reversed(self.chain) if e.runs]
        for e in now:
            count['error in a Defer run by ' + e.why] += 1
        if not now or self.broken:
            return
        if len(now) > 1:
            count['error in nested exits'] += 1
        if any(map(self.waiting, self.chain[self.chain.index(now[-1]):])):
            count['error with waiting Defers above a running entry'] += 1
        for e in now:
            same = len(self.siblings(e))
            count['error, a running entry without others of its block'] += not same
            i = self.chain.index(e)
            low = self.chain.index(h) if h and h in self.chain[:i] else 0
            count['error, a Defer of an outer block waits and runs'] += \
                sum(map(self.waiting, self.chain[low:i])) > same

    def point(self, kind, id):
        msg = self.env.error(kind, id)
        if msg:
            self.count['error at ' + kind] += 1
            if any(e.runs for e in self.chain):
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
        place = old, 0
        if self.broken == 'the call is touched first':
            back = self.unlink(why)
            self.exit(why, place)
            return back
        self.exit(why, place)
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
        if any(e.runs for e in self.chain):
            self.count[('End' if why == 'end' else 'Ctrl-C') + ' in a deferred statement'] += 1
            if any(e.why == 'an error' for e in self.chain):
                self.count['End or Ctrl-C while an error unwinds to a handler'] += 1
        self.exit('End', ALL)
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
                for _ in range(i[1]):
                    if self.pop() != 'value':
                        raise Crash('a value of a block that is none')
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
            elif op == 'on':
                if env.ask('on', i[1]):
                    count['On..Goto'] += 1
                    self.emit('g', i[1])
                    pc = i[2] if env.ask('which', i[1]) else i[3]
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
            elif op in ('pret', 'rts'):
                base = self.a4
                if op == 'pret':
                    self.exit('the end of a procedure', (base - 1, 0))
                else:
                    self.count['procedure left by RTS'] += 1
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
