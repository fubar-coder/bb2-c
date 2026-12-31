"""python3 -I run.py scenarios | random | broken | rts [programs [first seed]] -
see model.md."""
import os
import sys
import multiprocessing
from collections import Counter

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.setrecursionlimit(20000)

from program import Body, Invalid, Program, generate, listing, shrink, size, LIMIT  # noqa: E402
from chain import Chain, Crash                                                     # noqa: E402
from reference import Excluded, Mismatch, Reference                                 # noqa: E402

BROKEN = [
    'Defer above the handler',
    'the place is not used',
    'the call is touched first',
    'ClrErr removes the Defers',
    'ClrErr runs the Defers',
    'SetErr removes the Defers',
    'a running entry is run again',
    'no search',
    'reached again moves',
    'the drop takes handlers',
    'the drop ends at the handler',
    'End drops below the handler',
    'only the topmost running entry drops',
    'all from the topmost to the lowest place is dropped',
    'everything from the top is dropped',
    'dropped only when met',
    'an empty chain as a place means End',
    'an emptied Defer counts as waiting',
    'End leaves the running entries in the chain',
]


def compare(p, broken=None, mode=None):
    """(result, chain, reference): None: alike; ('excluded', why); ('differs', text)."""
    c = Chain(p, broken)
    crash = None
    try:
        end = c.go()
    except Crash as x:
        crash = end = str(x)
    r = Reference(p, c, mode == 'limits')
    try:
        rend = r.go()
    except Mismatch as m:
        have = c.trace[r.at] if r.at < len(c.trace) else crash or end
        return ('differs', 'event %d: the decisions %s, the chain %s' % (r.at, m, have)), c, r
    except Excluded as x:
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
        p = generate(seed, mode == 'limits', mode == 'rts')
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
    p = generate(seed, mode == 'limits', mode == 'rts')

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
    return scenarios(compare)


def agree(pool, n, first, mode=None):
    total, found = many(pool, first, n, None, mode)
    print('The chain against the reference, seeds %d to %d' % (first, first + n - 1))
    for k in sorted(total):
        print('  %-82s %12d' % (k, total[k]))
    report(pool, found, None, mode)
    return total['differs']


def broken(pool, n, first):
    from scenarios import wrong
    bad = 0
    print('A rule broken on purpose, seeds %d to %d' % (first, first + n - 1))
    for b in BROKEN:
        total, found = many(pool, first, n, b)
        by_hand = wrong(compare, b)
        print('\n%s: found in %d programs and %d scenarios' % (b, total['differs'], by_hand))
        report(pool, found, b)
        bad += not found and not by_hand
    total, found = many(pool, first, n, None, 'limits')
    print('\nWhat the comparison leaves out, compared all the same: %d of %d programs differ'
          % (total['differs'], total['programs']))
    report(pool, found, None, 'limits')
    return bad


def rts(pool, n, first):
    return agree(pool, n, first, 'rts')


def main():
    what = {'scenarios': (scenes, 0), 'random': (agree, 300000), 'broken': (broken, 20000),
            'rts': (rts, 100000)}
    a = sys.argv[1:]
    if not a or a[0] not in what:
        sys.exit('run.py scenarios | random | broken | rts [programs [first seed]]')
    sys.stdout.reconfigure(line_buffering=True)
    todo, n = what[a[0]]
    with multiprocessing.Pool(max(1, os.cpu_count() // 2)) as pool:
        bad = todo(pool, int(a[1]) if len(a) > 1 else n, int(a[2]) if len(a) > 2 else 1)
    print('\n' + ('FAILED' if bad else 'OK'))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
