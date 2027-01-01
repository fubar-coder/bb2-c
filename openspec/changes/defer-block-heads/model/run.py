"""python3 -I run.py scenarios | random | sparse | jumps | ons | wild | flat | broken
[programs [first seed]] - see model.md.  today in front of the first word: chain.py, the runtime of today, in place of
places.py, the new structure."""
import os
import sys
import multiprocessing
from collections import Counter

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.setrecursionlimit(20000)

from program import Body, Invalid, Program, generate, listing, shrink, size, LIMIT  # noqa: E402
from chain import Chain, Crash, WRONG                                              # noqa: E402
from reference import Excluded, Mismatch, Reference                                 # noqa: E402
from places import Places                                                          # noqa: E402
import wild as wildly                                                               # noqa: E402

IMPL = Places

BROKEN = (
    'no search where a Goto leads back',
    'no search beside a handler',
    'no search in a block left open',
    'no search with a Pop Gosub',
    'a Goto connects nothing',
    'with a Pop Gosub regions share',
    'a block left open shares',
    'a block left by Pop Gosub shares',
    'an On..Goto leaves nothing open',
    'the end of a block forgets those left in it',
    'Return asks only for blocks',
    'Return does not ask for blocks left open',
    'Return does not ask behind a jump back',
    'Return does not ask behind a Pop Gosub',
    'a Return in a For of the caller',
    'a stale block hides the others',
    'the handler goes first',
)


def compare(p, broken=None, mode=None):
    """(result, chain, reference): None: alike; ('excluded', why); ('differs', text)."""
    c = IMPL(p, broken)
    crash = None
    try:
        end = c.go()
    except Crash as x:
        crash = end = str(x)
    except (RecursionError, IndexError, AttributeError, KeyError, AssertionError) as x:
        if not broken:
            raise
        crash = end = 'broken: ' + type(x).__name__
    r = Reference(p, c, mode == 'limits')
    try:
        rend = r.go()
    except Mismatch as m:
        have = c.trace[r.at] if r.at < len(c.trace) else crash or end
        return ('differs', 'event %d: the decisions %s, the chain %s' % (r.at, m, have)), c, r
    except Excluded as x:
        if crash and crash not in WRONG:
            return ('differs', 'the chain: ' + crash), c, r
        return ('excluded', str(x)), c, r
    if rend != end or r.at != len(c.trace):
        return ('differs', 'end: the decisions %s, the chain %s' % (rend, end)), c, r
    if c.count['chain out of order']:
        return ('differs', 'the entries are out of order'), c, r
    return None, c, r


def batch(a):
    first, n, broken, mode = a
    total, found = Counter(), []
    for seed in range(first, first + n):
        p = generate(seed, mode == 'limits', mode)
        res, c, r = compare(p, broken, mode)
        total['programs'] += 1
        if res is None:
            total['compared to the end'] += 1
            total['ended by: ' + c.trace[-1][0] if len(c.trace) < LIMIT else 'cut off'] += 1
        elif res[0] == 'excluded':
            total['compared up to: ' + res[1]] += 1
        else:
            total['differs'] += 1
            found.append((size(p), seed))
        total['events compared'] += r.at
        if broken is None:
            for k, v in c.count.items():
                total['# ' + k] += v
            for k, v in r.count.items():
                total['reference: ' + k] += v
    return total, sorted(found)[:4]


def many(pool, first, n, broken=None, mode=None):
    step = 500
    jobs = [(s, min(step, first + n - s), broken, mode) for s in range(first, first + n, step)]
    total, found = Counter(), []
    for t, f in pool.imap(batch, jobs):
        total += t
        found += f
    return total, found


def smallest(a):
    seed, broken, mode = a
    p = generate(seed, mode == 'limits', mode)

    tries = [1200]

    def still(q):
        tries[0] -= 1
        if tries[0] < 0:                # small enough
            return None
        try:
            res, c, r = compare(q, broken, mode)
        except (Invalid, ValueError):
            return None
        return c.env.fired if res and res[0] == 'differs' else None
    fired = shrink(p, still)
    res, c, r = compare(p, broken, mode)
    text = lambda e: ''.join(str(x) for x in e[:2]) + ('(%s)' % e[2] if e[0] == 'H' else '')
    return size(p), len(c.trace), seed, '%s\n; chain:     %s\n; %s' % (
        listing(p, fired), ' '.join(map(text, c.trace[:40])), res[1])


def report(pool, found, broken=None, mode=None):
    if found:
        n, _, seed, text = min(pool.imap(smallest, [(s, broken, mode) for _, s in sorted(found)[:16]]))
        print('  smallest of %d shrunk ones (seed %d, %d statements):'
              % (min(16, len(found)), seed, n))
        print('    ' + text.replace('\n', '\n    '))


def scenes(pool, n, first):
    from scenarios import scenarios
    return scenarios(compare, IMPL)


def agree(pool, n, first, mode=None):
    total, found = many(pool, first, n, None, mode)
    print('%s against the reference, %s, seeds %d to %d' % (IMPL.__name__, mode or 'random', first, first + n - 1))
    for k in sorted(total):
        print('  %-82s %12d' % (k, total[k]))
    report(pool, found, None, mode)
    return total['differs']


def one(a):
    seed, broken, kind = a
    try:
        p = getattr(wildly, kind)(seed)
    except Invalid:
        return 'no program', seed
    return wildly.compare(p, broken)[0], seed


def today(pool, n, first, broken=None, kind='wild'):
    """Against the runtime of today."""
    total, bad = Counter(), []
    for what, seed in pool.imap(one, [(s, broken, kind) for s in range(first, first + n)], 200):
        total[what] += 1
        if what == 'differs':
            bad.append(seed)
    if broken is None:
        print('Places against the runtime of today, %s, seeds %d to %d' % (kind, first, first + n - 1))
        for k, v in total.most_common():
            print('  %-82s %12d' % (k, v))
        if bad:
            print('  seeds that differ: %s' % ' '.join(map(str, bad)))
    return len(bad)


def wild(pool, n, first):
    return today(pool, n, first)


def flat(pool, n, first):
    return today(pool, n, first, None, 'flat')


def broken(pool, n, first):
    from scenarios import wrong
    bad = 0
    kinds = None, 'sparse', 'jumps', 'ons'
    print('A rule broken on purpose: how many programs show it, of %d of each kind (flat: of %d) and of the'
          ' scenarios' % (n, 5 * n))
    print('  %-46s' % '' + ''.join('%8s' % x for x in ('random',) + kinds[1:] + ('wild', 'flat', 'by hand')))
    for b in BROKEN:
        x = [many(pool, first, n, b, k)[0]['differs'] for k in kinds] \
            + [today(pool, n, first, b), today(pool, 5 * n, first, b, 'flat'), wrong(compare, IMPL, b)]
        print('  %-46s' % b + ''.join('%8d' % v for v in x))
        bad += not any(x)
    return bad


def jumps(pool, n, first):
    return agree(pool, n, first, 'jumps')


def ons(pool, n, first):
    return agree(pool, n, first, 'ons')


def sparse(pool, n, first):
    return agree(pool, n, first, 'sparse')


def main():
    global IMPL
    what = {'scenarios': (scenes, 0), 'random': (agree, 40000), 'jumps': (jumps, 30000), 'sparse': (sparse, 40000),
            'ons': (ons, 30000), 'wild': (wild, 40000), 'flat': (flat, 40000), 'broken': (broken, 4000)}
    a = sys.argv[1:]
    if a and a[0] == 'today':
        IMPL = Chain
        os.environ['IMPL'] = 'today'
        a = a[1:]
    if not a or a[0] not in what:
        sys.exit(__doc__)
    sys.stdout.reconfigure(line_buffering=True)
    todo, n = what[a[0]]
    with multiprocessing.Pool(max(1, os.cpu_count() // 2)) as pool:
        bad = todo(pool, int(a[1]) if len(a) > 1 else n, int(a[2]) if len(a) > 2 else 1)
    print('\n' + ('FAILED' if bad else 'OK'))
    return 1 if bad else 0


if os.environ.get('IMPL') == 'today':   # a worker
    IMPL = Chain
if __name__ == '__main__':
    sys.exit(main())
