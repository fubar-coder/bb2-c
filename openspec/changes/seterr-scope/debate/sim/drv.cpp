// Round 8, participant O: random programs, classes, shrinker, experiments (sim.h)
#include "sim.h"
#include <chrono>

// ---------------------------------------------------------------- generator
// class S: blocks, Gosub, On..Gosub, Return, errors; no jump
// class L: legal programs: S and Goto, Pop X, Pop Gosub; every For and every
//          Select in front of its first Case is left with its Pop
// class G: L and Goto out of a For without Pop For, back into it, Return in a For
enum Cls { S, L, G };
struct Gen {
    Rng r;
    Cls cls;
    int anylab = 0;             // percent of Gosubs to any label
    int asmpct = 0;             // subroutines that end with RTS, JSR in place of Gosub
    int runoff = 0;             // RunErrsOff sections
    int jumps = 14;             // percent of statements that are preceded by a label
    int nlab = 10, nfor = 0, nerr = 0, nsub = 2, ndepth = 3;
    Gen(u64 seed, Cls c) : r(seed), cls(c) {}

    Node mk(Kind k, int a = 0) { Node n; n.k = k; n.a = a; return n; }
    Node err() { static const int d[] = {0, 0, 4, 12, 40}; return mk(ERR, d[r.below(5)]); }
    Node gosub() {
        if (r.chance(20)) { Node n = mk(ONGOSUB); int k = 1 + r.below(3); for (int i = 0; i < k; i++) n.labs.push_back(1 + r.below(nsub)); return n; }
        if (r.chance(asmpct)) return mk(ASMJSR, 1 + r.below(nsub));
        if (cls != S && r.chance(anylab)) return mk(GOSUB, -1);
        return mk(GOSUB, 1 + r.below(nsub));
    }
    List handler(bool sub, bool infor) {
        List l;
        int k = r.below(3);
        for (int i = 0; i < k; i++) {
            int x = r.below(100);
            if (x < 20) l.push_back(mk(NOP));
            else if (x < 40) l.push_back(mk(CLRERR));
            else if (x < 55) l.push_back(mk(ERRFAIL));
            else if (x < 65) l.push_back(gosub());
            else if (x < 72) l.push_back(err());
            else if (x < 85 && cls != S) { l.push_back(mk(GOTO, -1)); break; }
            else if (x < 93 && sub && !(cls == S && infor)) { l.push_back(mk(RETURN)); break; }
            else if (sub && cls != S) { l.push_back(mk(POPGOSUB)); l.push_back(r.chance(70) ? mk(GOTO, -1) : mk(RETURN)); break; }
        }
        if (r.chance(25)) {                     // a block in the handler
            Node n;
            int y = r.below(3);
            if (y == 0) { static const int ss[] = {0, 2, 4, 8}; n = mk(FOR, ss[r.below(4)]); n.id = ++nfor; n.n = 1 + r.below(2); }
            else n = mk(y == 1 ? WHILE : IF);
            bool f = infor || y == 0;
            int q = 1 + r.below(2);
            for (int i = 0; i < q; i++) {
                int x = r.below(100);
                if (x < 25) n.body.push_back(mk(CLRERR));
                else if (x < 45) n.body.push_back(mk(ERRFAIL));
                else if (x < 60) n.body.push_back(err());
                else if (x < 70) n.body.push_back(gosub());
                else if (x < 85 && cls != S) { n.body.push_back(mk(GOTO, -1)); break; }
                else if (sub && !(cls == S && f)) { n.body.push_back(mk(RETURN)); break; }
            }
            l.insert(l.begin() + r.below((int)l.size() + 1), n);
        }
        if (cls != S && r.chance(8)) { Node n = mk(LABEL); n.id = nlab++; l.insert(l.begin() + r.below((int)l.size() + 1), n); }
        return l;
    }
    Node cond(List b) { Node n = mk(IF); n.id = 0; n.body = std::move(b); return n; }
    List list(int depth, int len, bool sub, bool infor) {
        List l;
        for (int i = 0; i < len; i++) {
            if (cls != S && r.chance(jumps)) { Node n = mk(LABEL); n.id = nlab++; l.push_back(n); }
            int x = r.below(100);
            if (x < 17) l.push_back(err());
            else if (x < 34) { Node n = mk(SETERR); n.id = ++nerr; n.body = handler(sub, infor); l.push_back(n); }
            else if (x < 41) l.push_back(mk(CLRERR));
            else if (x < 44) l.push_back(mk(ERRFAIL));
            else if (x < 57) l.push_back(gosub());
            else if (x < 78 && depth < ndepth) {
                int y = r.below(100), k = 1 + r.below(3);
                Node n;
                if (y < 45) {
                    static const int ss[] = {0, 0, 2, 4, 4, 8, 12};
                    n = mk(FOR, ss[r.below(7)]); n.id = ++nfor; n.n = r.below(4); n.body = list(depth + 1, k, sub, true);
                } else if (y < 60) { n = mk(WHILE); n.body = list(depth + 1, k, sub, infor); }
                else if (y < 70) { n = mk(REPEAT); n.body = list(depth + 1, k, sub, infor); }
                else if (y < 90) { n = mk(IF); n.body = list(depth + 1, k, sub, infor); if (r.chance(40)) { n.n = 1; n.els = list(depth + 1, 1 + r.below(2), sub, infor); } }
                else {
                    n = mk(SELECT, r.chance(70) ? 4 : 8); n.id = ++nfor;
                    if (r.chance(60)) n.body = list(depth + 1, 1 + r.below(2), sub, true);
                    int c = 1 + r.below(2);
                    for (int j = 0; j < c; j++) n.cases.push_back(list(depth + 1, 1 + r.below(2), sub, infor));
                    n.els = list(depth + 1, r.below(2), sub, infor);
                }
                l.push_back(n);
            } else if (x < 88 && cls != S) { List b; if (r.chance(20)) b.push_back(mk(NOP)); b.push_back(mk(GOTO, -1)); if (r.chance(75)) l.push_back(cond(b)); else for (auto &q : b) l.push_back(q); }
            else if (x < 92 && sub && !(cls == S && infor)) l.push_back(cond({mk(RETURN)}));
            else if (x < 96 && sub && cls != S) { List b{mk(POPGOSUB)}; if (r.chance(15)) b.push_back(mk(POPGOSUB)); int y = r.below(10); if (y < 6) b.push_back(mk(GOTO, -1)); else if (y < 9) b.push_back(mk(RETURN)); l.push_back(cond(b)); }
            else l.push_back(mk(NOP));
        }
        return l;
    }
    Program program(bool isr) {
        Program p;
        nsub = 1 + r.below(3);
        p.main = list(0, 3 + r.below(6), false, false);
        p.main.push_back(mk(END));
        for (int i = 1; i <= nsub; i++) {
            Node n = mk(LABEL); n.id = i;
            p.main.push_back(n);
            List b = list(0, 2 + r.below(5), true, false);
            for (auto &q : b) p.main.push_back(q);
            p.main.push_back(mk(r.chance(asmpct) ? ASMRTS : RETURN));
        }
        if (runoff) for (size_t i = 0; i < p.main.size(); i++) if (r.chance(runoff)) p.main.insert(p.main.begin() + i, mk(r.chance(60) ? REOFF : REON));
        if (isr) { int k = 1 + r.below(2); for (int i = 0; i < k; i++) p.isr.push_back(gosub()); if (r.chance(30)) p.isr.push_back(mk(CLRERR)); }
        return p;
    }
};

// ---------------------------------------------------------------- legaliser
struct Place { Kind k; int no; bool bytes; };           // a block around a statement
struct Legal {
    Cls cls;
    Rng &r;
    map<int, vector<Place>> lab;
    vector<int> labels;
    int no = 0, nfill = 0;
    bool ok = true;
    void walk(const List &l, vector<Place> &ch, function<void(const Node &, vector<Place> &)> f) {
        for (auto &n : l) {
            f(n, ch);
            int me = ++no;
            auto sub = [&](const List &b, Kind k, int tag, bool by) { ch.push_back({k, me * 8 + tag, by}); walk(b, ch, f); ch.pop_back(); };
            if (n.k == SETERR) walk(n.body, ch, f);
            else if (n.k == FOR) sub(n.body, FOR, 0, true);
            else if (n.k == WHILE || n.k == REPEAT) sub(n.body, n.k, 0, false);
            else if (n.k == IF) { sub(n.body, IF, 0, false); sub(n.els, IF, 1, false); }
            else if (n.k == SELECT) { sub(n.body, SELECT, 0, true); for (size_t i = 0; i < n.cases.size(); i++) sub(n.cases[i], SELECT, 2 + (int)i, false); sub(n.els, SELECT, 1, false); }
        }
    }
    static Kind pop(Kind k) { return k == FOR ? POPFOR : k == SELECT ? POPSELECT : k == WHILE ? POPWHILE : k == REPEAT ? POPREPEAT : POPIF; }
    // rebuilds the list: the Pop statements in front of Goto, Return and Pop Gosub
    List fix(const List &l, vector<Place> &ch) {
        List out;
        for (auto &n0 : l) {
            Node n = n0;
            int me = ++no;
            auto sub = [&](List &b, Kind k, int tag, bool by) { ch.push_back({k, me * 8 + tag, by}); b = fix(b, ch); ch.pop_back(); };
            if (n.k == SETERR) n.body = fix(n.body, ch);
            else if (n.k == FOR) sub(n.body, FOR, 0, true);
            else if (n.k == WHILE || n.k == REPEAT) sub(n.body, n.k, 0, false);
            else if (n.k == IF) { sub(n.body, IF, 0, false); sub(n.els, IF, 1, false); }
            else if (n.k == SELECT) { sub(n.body, SELECT, 0, true); for (size_t i = 0; i < n.cases.size(); i++) sub(n.cases[i], SELECT, 2 + (int)i, false); sub(n.els, SELECT, 1, false); }
            if (n.k == GOSUB && n.a < 0) {
                if (labels.empty()) { out.push_back(Node()); continue; }
                n.a = labels[r.below((int)labels.size())];
                bool into = false;
                for (auto &q : lab[n.a]) into |= q.bytes;
                if (cls == L && into) { out.push_back(Node()); continue; }
            }
            if (n.k == GOTO || n.k == RETURN || n.k == POPGOSUB) {
                size_t keep = 0;
                bool enters = false, leaves = false, pg = false;
                // behind a Pop Gosub the jump goes to the caller, also into its loop
                for (size_t i = out.size(); i-- > 0;) { if (out[i].k == POPGOSUB) { pg = true; break; } if (out[i].k == GOTO || out[i].k == RETURN || out[i].k == LABEL) break; }
                if (n.k == GOTO) {
                    if (labels.empty()) { n = Node(); out.push_back(n); continue; }
                    if (n.a < 0) n.a = labels[r.below((int)labels.size())];
                    if (!lab.count(n.a)) { ok = false; return out; }
                    auto &t = lab[n.a];
                    while (keep < t.size() && keep < ch.size() && t[keep].no == ch[keep].no) keep++;
                    for (size_t i = keep; i < t.size(); i++) if (t[i].bytes) enters = true;
                }
                if (pg) { enters = false; keep = ch.size(); }
                for (size_t i = keep; i < ch.size(); i++) if (ch[i].bytes) leaves = true;
                if (n.k == GOTO && ((enters && cls == L) || (enters && leaves))) { out.push_back(Node()); continue; }
                bool pops = cls == L || r.chance(35), all = r.chance(40);
                bool any = false;
                if (cls != S && pops)
                    for (size_t i = ch.size(); i-- > keep;) if (ch[i].bytes || all) { Node q; q.k = pop(ch[i].k); out.push_back(q); any = true; }
                // statements between the Pop and its jump
                if (any && r.chance(35))
                    for (int c = 1 + r.below(2); c > 0; c--) {
                        Node q; int y = r.below(10);
                        if (y < 3) q.k = CLRERR;
                        else if (y < 6) { q.k = SETERR; q.id = 900 + ++nfill; Node h; int z = r.below(4); h.k = z == 0 ? CLRERR : z == 1 ? ERRFAIL : NOP; if (z < 3) q.body.push_back(h); }
                        else if (y < 9) { q.k = ERR; q.a = r.chance(50) ? 40 : 0; }
                        else q.k = ERRFAIL;
                        out.push_back(q);
                    }
            }
            out.push_back(n);
        }
        return out;
    }
    Program run(const Program &p) {
        vector<Place> ch;
        walk(p.main, ch, [&](const Node &n, vector<Place> &c) { if (n.k == LABEL) { lab[n.id] = c; if (n.id >= 10) labels.push_back(n.id); } });
        no = 0;
        Program q;
        q.main = fix(p.main, ch);
        q.isr = p.isr;
        return q;
    }
};
static bool tiny = false;
// a legal program: every Pop stands in front of its jump, every For and every
// Select in front of its first Case is left with exactly its Pop, none is entered
static bool legal(const Program &p) {
    Rng r(1);
    Legal w{L, r, {}, {}, 0, 0, true};
    vector<Place> ch;
    w.walk(p.main, ch, [&](const Node &n, vector<Place> &c) { if (n.k == LABEL) w.lab[n.id] = c; });
    int no = 0;
    bool ok = true, gone = false;           // gone: behind a Pop Gosub, up to the jump
    function<void(const List &)> go = [&](const List &l) {
        int pf = 0, ps = 0, others = 0;     // Pops of this list since its start, a jump or a label
        for (size_t i = 0; i < l.size() && ok; i++) {
            const Node &n = l[i];
            int me = ++no;
            bool popped = pf || ps || others;
            auto sub = [&](const List &b, Kind k, int tag, bool by) { if (popped && !b.empty()) ok = false; ch.push_back({k, me * 8 + tag, by}); go(b); ch.pop_back(); };
            if (n.k == SETERR) { if (popped) { for (auto &h : n.body) if (h.k != CLRERR && h.k != ERRFAIL && h.k != NOP && h.k != ERR) ok = false; } else go(n.body); }
            else if (n.k == FOR) sub(n.body, FOR, 0, true);
            else if (n.k == WHILE || n.k == REPEAT) sub(n.body, n.k, 0, false);
            else if (n.k == IF) { sub(n.body, IF, 0, false); sub(n.els, IF, 1, false); }
            else if (n.k == SELECT) { sub(n.body, SELECT, 0, true); for (size_t j = 0; j < n.cases.size(); j++) sub(n.cases[j], SELECT, 2 + (int)j, false); sub(n.els, SELECT, 1, false); }
            if (n.k == POPFOR) pf++;
            else if (n.k == POPSELECT) ps++;
            else if (n.k == POPWHILE || n.k == POPREPEAT || n.k == POPIF) others++;
            else if (n.k == LABEL && popped) ok = false;
            // a Pop Gosub in a block is followed by a jump out of the block
            if (n.k == POPGOSUB && !ch.empty() && l.back().k != GOTO && l.back().k != RETURN && l.back().k != END) ok = false;
            if (n.k == GOTO || n.k == RETURN || n.k == POPGOSUB) {
                size_t keep = 0;
                if (gone) keep = ch.size();
                if (n.k == GOTO && !gone) {
                    if (!w.lab.count(n.a)) { ok = false; return; }
                    auto &t = w.lab[n.a];
                    while (keep < t.size() && keep < ch.size() && t[keep].no == ch[keep].no) keep++;
                    for (size_t j = keep; j < t.size(); j++) if (t[j].bytes) ok = false;
                }
                int fors = 0, sels = 0;
                for (size_t j = keep; j < ch.size(); j++) if (ch[j].bytes) (ch[j].k == FOR ? fors : sels)++;
                if (pf != fors || ps < sels) ok = false;
                if (n.k == POPGOSUB) gone = true; else gone = false;
                pf = ps = others = 0;
            }
        }
        if (pf || ps || others) ok = false;
    };
    go(p.main);
    return ok;
}
static int rich = 0, anylab = 0;
static bool introonly = false;      // SetErr only in front of the first label; the generator drops the others
// small programs: 5 to 10 statements, every kind and every jump target alike
struct Tiny {
    Rng r; Cls cls; int left, nlab = 0, nfor = 0, nerr = 0;
    vector<int> labs;
    Tiny(u64 seed, Cls c) : r(seed * 7 + 3), cls(c), left(5 + r.below(6)) {}
    List list(int d, bool top) {
        List l;
        int most = top ? 100 : 1 + r.below(4);
        while (left > 0 && most-- > 0) {
            left--;
            Node n;
            int x = r.below(100);
            if (x < 14) { n.k = ERR; n.a = r.chance(70) ? 40 : 0; }
            else if (x < 30) {
                n.k = SETERR; n.id = ++nerr;
                if (r.chance(45) && left > 0) {
                    left--; Node h; int y = r.below(6);
                    if (y < 3 && cls != S) { h.k = GOTO; h.a = -1; } else if (y == 3) h.k = RETURN; else if (y == 4) h.k = ERRFAIL; else h.k = CLRERR;
                    if (y == 5 && cls != S && r.chance(50)) { h.k = POPGOSUB; }
                    n.body.push_back(h);
                }
            }
            else if (x < 35) n.k = CLRERR;
            else if (x < 47 && cls != S) { n.k = LABEL; n.id = 1 + nlab++; labs.push_back(n.id); }
            else if (x < 57) { n.k = GOSUB; n.a = -1; }
            else if (x < 64 && cls != S) { n.k = GOTO; n.a = -1; }
            else if (x < 71) n.k = RETURN;
            else if (x < 75 && cls != S) n.k = POPGOSUB;
            else if (x < 78 && cls != S) n.k = POPFOR;
            else if (x < 81 && cls != S) { static const Kind k[] = {POPIF, POPIF, POPWHILE, POPREPEAT}; n.k = k[r.below(4)]; }
            else if (d < 3) {
                int y = r.below(10);
                if (y < 4) { static const int ss[] = {4, 4, 0, 2, 8}; n.k = FOR; n.id = ++nfor; n.a = ss[r.below(5)]; n.n = 1 + r.below(2); n.body = list(d + 1, false); }
                else if (y < 5) { n.k = WHILE; n.body = list(d + 1, false); }
                else if (y < 7) { n.k = REPEAT; n.body = list(d + 1, false); }
                else { n.k = IF; n.body = list(d + 1, false); }
            } else n.k = NOP;
            l.push_back(n);
        }
        return l;
    }
    void targets(List &l) {
        for (auto &n : l) {
            if ((n.k == GOTO || n.k == GOSUB) && n.a < 0) { if (labs.empty()) { n = Node(); continue; } n.a = labs[r.below((int)labs.size())]; }
            targets(n.body); targets(n.els);
        }
    }
    Program program() { Program p; p.main = list(0, true); targets(p.main); return p; }
};
static Program generate(u64 seed, Cls cls, bool isr, int asmpct = 0, int runoff = 0) {
    if (tiny) { Tiny t(seed, cls); return t.program(); }
    Gen g(seed, cls);
    if (rich == 1 || (rich == 2 && (seed & 1))) g.jumps = 40;
    g.asmpct = asmpct;
    g.anylab = anylab;
    g.runoff = runoff;
    Program p = g.program(isr);
    if (introonly) {
        bool seen = false;
        function<void(List &)> cut = [&](List &l) {
            for (size_t i = 0; i < l.size(); i++) {
                if (l[i].k == LABEL) seen = true;
                if (l[i].k == SETERR && seen) { l[i] = Node(); continue; }
                cut(l[i].body);
                if (l[i].k != SETERR) { for (auto &c : l[i].cases) cut(c); cut(l[i].els); }
            }
        };
        cut(p.main);
    }
    Legal l{cls, g.r, {}, {}, 0, 0, true};
    return l.run(p);
}

// ------------------------------------------------------------------- runs
struct Cfg {
    Opt o;
    int want = 0;                   // violations looked for
    int isrMode = 0, isrEvery = 0, errEvery = 0;
    int seeds = 4;
    bool cleanonly = false;         // drop programs that break themselves
    bool countExempt = false;       // the exempt kind counts as well
    bool noenter = false;           // not when a loop was entered from outside, or taken off the stack in the wrong order
    bool textok = false;            // legal at run time; a subroutine may stand inside the text of a For
    bool noodd = false;             // not when a loop end took the values of another loop off the stack
};
struct Res { Viol v; u64 seed; string why; bool left, entered, odd, broken, misused; int errors, handled, nU, nL, isrs, drops, allocs, exempt; vector<Event> ev; };

static Res runone(const Code &c, const Cfg &g, u64 seed, bool trace = false) {
    Machine m(c, g.o, seed);
    m.wantViol = g.want;
    m.isrMode = g.isrMode;
    m.isrEvery = g.isrEvery;
    m.errEvery = g.errEvery;
    if (tiny) m.maxsteps = 120;
    m.trace = trace;
    m.countExempt = g.countExempt;
    m.run();
    return Res{m.viol, seed, m.why, m.everLeft, m.entered, m.odd, m.broken, m.misused, m.nerrors, m.nhandled, m.nU, m.nL, m.nisr, m.ndrops, m.nallocs, m.nExempt, m.ev};
}
static bool fails(const Program &p, const Cfg &g, int seeds, u64 *seed, Viol *v) {
    Code c = compileProgram(p, g.o);
    if (c.bad) return false;
    for (int i = 0; i < seeds; i++) {
        Res r = runone(c, g, i + 1);
        if (r.v != V_NONE && !(g.textok && (r.left || r.misused || r.odd || r.broken)) && !(g.noodd && r.odd) && !(g.noenter && (r.entered || r.odd || r.broken)) && !(g.cleanonly && (r.left || r.entered || r.odd || r.broken))) { *seed = i + 1; *v = r.v; return true; }
    }
    return false;
}

// ---------------------------------------------------------------- shrinker
static void edits(const List &l, function<void(const List &)> f) {
    for (size_t i = 0; i < l.size(); i++) {
        { List q = l; q.erase(q.begin() + i); f(q); }
        const Node &n = l[i];
        auto lift = [&](const List &b) { List q(l.begin(), l.begin() + i); q.insert(q.end(), b.begin(), b.end()); q.insert(q.end(), l.begin() + i + 1, l.end()); f(q); };
        if (!n.body.empty()) lift(n.body);
        if (!n.els.empty()) lift(n.els);
        auto with = [&](function<void(Node &)> e) { List q = l; e(q[i]); f(q); };
        if (n.k == FOR && n.a > 4) with([](Node &x) { x.a = 4; });
        if (n.k == FOR && n.n > 1) with([](Node &x) { x.n--; });
        if (n.k == ERR && n.a) with([](Node &x) { x.a = 0; });
        if (n.k == ERR && n.a > 4) with([](Node &x) { x.a = 4; });
        if (n.k == IF && n.n) with([](Node &x) { x.n = 0; x.els.clear(); });
        if (n.k == ONGOSUB) with([](Node &x) { x.k = GOSUB; x.a = x.labs[0]; x.labs.clear(); });
        if (n.k == WHILE || n.k == REPEAT || n.k == SELECT) if (n.k != SELECT || n.body.empty()) with([](Node &x) { x.k = IF; x.n = 0; x.cases.clear(); x.els.clear(); });
        for (size_t j = 0; j < n.cases.size(); j++) { with([j](Node &x) { x.cases.erase(x.cases.begin() + j); }); lift(n.cases[j]); }
        edits(n.body, [&](const List &b) { List q = l; q[i].body = b; f(q); });
        edits(n.els, [&](const List &b) { List q = l; q[i].els = b; f(q); });
        for (size_t j = 0; j < n.cases.size(); j++) edits(n.cases[j], [&](const List &b) { List q = l; q[i].cases[j] = b; f(q); });
    }
}
static int psize(const Program &p) { return size(p.main) + size(p.isr); }
static Program shrink(Program p, function<bool(const Program &)> bad) {
    for (bool again = true; again;) {
        again = false;
        int best = psize(p);
        Program found = p;
        auto tryit = [&](const Program &q) { if (psize(q) < best && bad(q)) { best = psize(q); found = q; again = true; } };
        edits(p.main, [&](const List &m) { if (!again) { Program q = p; q.main = m; tryit(q); } });
        if (!again) edits(p.isr, [&](const List &m) { if (!again && !m.empty()) { Program q = p; q.isr = m; tryit(q); } });
        p = found;
    }
    return p;
}

// ------------------------------------------------------------- experiments
static double now() { return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count(); }
static bool verbose = true;

static void example(const Program &p0, const Cfg &g, Cls cls, int seeds = 40) {
    bool was = cls != L || legal(p0);
    if (!was) printf("  (not a legal program)\n");
    Program p = shrink(p0, [&](const Program &q) { u64 s; Viol v; return !(cls == L && was && !legal(q)) && fails(q, g, seeds, &s, &v); });
    u64 s; Viol v;
    if (!fails(p, g, seeds, &s, &v)) { printf("  (not reproduced)\n"); return; }
    printf("  smallest program (%d):\n%s", psize(p), source(p).c_str());
    if (verbose) {
        Code c = compileProgram(p, g.o);
        printf("  run (seed %llu):\n", (unsigned long long)s);
        Res r = runone(c, g, s, true);
        printf("  -> %s\n", r.why.c_str());
    }
}

// searches for violations of g.want in programs of a class; returns their number
static bool nopg = false;           // only programs without Pop Gosub
static bool haspg(const List &l) {
    for (auto &n : l) { if (n.k == POPGOSUB || haspg(n.body) || haspg(n.els)) return true; for (auto &c : n.cases) if (haspg(c)) return true; }
    return false;
}
static long search(const char *name, Cls cls, const Cfg &g, double secs, bool ex = true, bool isr = false, int asmpct = 0, int runoff = 0, u64 base = 1) {
    double t0 = now();
    long illegal = 0;
    long progs = 0, runs = 0, errs = 0, handled = 0, bad = 0, isrs = 0, drops = 0, allocs = 0, broke = 0, exempt = 0, oddruns = 0, leftruns = 0;
    map<string, long> why;
    int bestsize = 1 << 30;
    Program best, first;
    u64 firstseed = 0;
    for (u64 s = base; now() - t0 < secs; s++) {
        Program p = generate(s, cls, isr, asmpct, runoff);
        Code c = compileProgram(p, g.o);
        if (c.bad || !c.hasErr) continue;
        if (cls == L && !legal(p)) { illegal++; continue; }
        if (nopg && haspg(p.main)) continue;
        progs++;
        for (int i = 0; i < g.seeds; i++) {
            Res r = runone(c, g, s * 131 + i + 1);
            runs++; errs += r.errors; handled += r.handled; isrs += r.isrs; drops += r.drops; allocs += r.allocs; exempt += r.exempt;
            if (r.broken) broke++;
            if (r.left) leftruns++;
            if (r.v == V_NONE) { continue; }
            if (g.cleanonly && (r.left || r.entered || r.odd || r.broken)) continue;
            if (g.textok && (r.left || r.misused || r.odd || r.broken)) { oddruns++; continue; }
            if (g.noodd && r.odd) { oddruns++; continue; }
            if (g.noenter && (r.entered || r.odd || r.broken)) { oddruns++; continue; }
            bad++;
            why[vname[r.v]]++;
            if (first.main.empty() || psize(p) < psize(first)) { first = p; firstseed = s * 131 + i + 1; }
            int sz = psize(p);
            if (sz < bestsize) { u64 q; Viol v; if (fails(p, g, 80, &q, &v)) { bestsize = sz; best = p; } }
        }
    }
    printf("%-66s %8ld programs %9ld runs %9ld errors %9ld handled", name, progs, runs, errs, handled);
    if (isr) printf(" %8ld interrupts", isrs);
    if (allocs) printf(" %7ld blocks", allocs);
    if (broke) printf(" %6ld broken runs", broke);
    if (leftruns) printf(" loop left %ld", leftruns);
    if (exempt) printf(" exempt %ld", exempt);
    if (oddruns) printf(" other loop's values taken %ld", oddruns);
    printf(" drops %ld -> %ld violations", drops, bad);
    for (auto &w : why) printf("  [%s %ld]", w.first.c_str(), w.second);
    printf("\n");
    if (bad && ex && bestsize < (1 << 30)) example(best, g, cls);
    else if (bad && ex) { printf("  not found again with other seeds; the smallest failing run (seed %llu):\n%s", (unsigned long long)firstseed, source(first).c_str()); if (verbose) runone(compileProgram(first, g.o), g, firstseed, true); }
    if (illegal) printf("  (%ld generated programs are not legal)\n", illegal);
    fflush(stdout);
    return bad;
}
#define B(v) (1 << (v))

// the same program and decisions in both modes: the handlers that take the errors
struct ModeDiff { long progs = 0, runs = 0, same = 0, differ = 0; };
static bool modesdiffer(const Program &p, Opt o, u64 seed, bool legal, bool *used) {
    Cfg a, b;
    a.o = o; a.o.checked = false;
    b.o = o; b.o.checked = true;
    Code ca = compileProgram(p, a.o), cb = compileProgram(p, b.o);
    *used = false;
    if (ca.bad || cb.bad) return false;
    Res ra = runone(ca, a, seed), rb = runone(cb, b, seed);
    if (ra.entered || rb.entered) return false;
    if (legal && (ra.left || rb.left)) return false;
    *used = true;
    for (size_t i = 0; i < ra.ev.size() && i < rb.ev.size(); i++) {
        if (rb.ev[i].chk) break;                        // "Return without Gosub", "Next without For"
        if (ra.ev[i].ndec != rb.ev[i].ndec) break;
        if (ra.ev[i].src != rb.ev[i].src) return true;
    }
    return false;
}
static void modes(const char *name, Cls cls, Opt o, double secs, function<bool(const Program &)> filter = nullptr) {
    double t0 = now();
    ModeDiff d;
    int bestsize = 1 << 30;
    Program best;
    for (u64 s = 1; now() - t0 < secs; s++) {
        Program p = generate(s, cls, false);
        if (filter && !filter(p)) continue;
        d.progs++;
        for (int i = 0; i < 4; i++) {
            bool used;
            bool x = modesdiffer(p, o, s * 131 + i + 1, cls == L, &used);
            if (!used) continue;
            d.runs++;
            if (x) { d.differ++; if (psize(p) < bestsize) { bool again = false; for (int q = 1; q < 80 && !again; q++) { bool u; again = modesdiffer(p, o, q, cls == L, &u); } if (again) { bestsize = psize(p); best = p; } } }
            else d.same++;
        }
    }
    printf("%-66s %8ld programs %9ld runs: same handlers %ld, different %ld\n", name, d.progs, d.runs, d.same, d.differ);
    if (d.differ && bestsize < (1 << 30)) {
        auto bad = [&](const Program &q) { if (filter && !filter(q)) return false; for (int i = 1; i < 80; i++) { bool u; if (modesdiffer(q, o, i, cls == L, &u)) return true; } return false; };
        Program p = shrink(best, bad);
        printf("  smallest program (%d):\n%s", psize(p), source(p).c_str());
        for (int i = 1; i < 80; i++) {
            bool u;
            if (!modesdiffer(p, o, i, cls == L, &u)) continue;
            for (int m = 0; m < 2 && verbose; m++) {
                Cfg g; g.o = o; g.o.checked = m;
                Code c = compileProgram(p, g.o);
                printf("  %s checking (seed %d):\n", m ? "with" : "without", i);
                runone(c, g, i, true);
            }
            break;
        }
    }
    fflush(stdout);
}

// ---------------------------------------------------- hand-written programs
// L5 label  E40 error 40 bytes deep  H{..} SetErr  C ClrErr  X ErrFail  F4x3{..} For  W{..} While  U{..} Repeat
// I{..}{..} If/Else  S4{front}{case}..D{default}  G5 Gosub  O5,6. On..Gosub  R Return  PG PF PW PU PI PS Pop  J5 Goto
// Z End  A RTS  B5 JSR  N statement  Q0/Q1 RunErrsOff/On
struct Text {
    const char *p;
    int nfor = 0, nerr = 0;
    int num() { int v = 0; while (*p >= '0' && *p <= '9') v = v * 10 + *p++ - '0'; return v; }
    void sp() { while (*p == ' ' || *p == '\n') p++; }
    List braces() { sp(); if (*p != '{') { fprintf(stderr, "{ expected at %s\n", p); exit(1); } p++; List l = list(); sp(); if (*p != '}') { fprintf(stderr, "} expected at %s\n", p); exit(1); } p++; return l; }
    List list() {
        List l;
        for (sp(); *p && *p != '}'; sp()) {
            Node n; char c = *p++;
            switch (c) {
            case 'L': n.k = LABEL; n.id = num(); break;
            case 'E': n.k = ERR; n.a = num(); break;
            case 'H': n.k = SETERR; n.id = ++nerr; n.body = braces(); break;
            case 'C': n.k = CLRERR; break;
            case 'X': n.k = ERRFAIL; break;
            case 'F': n.k = FOR; n.id = ++nfor; n.a = num(); if (*p == 'x') p++; n.n = num(); n.body = braces(); break;
            case 'W': n.k = WHILE; n.body = braces(); break;
            case 'U': n.k = REPEAT; n.body = braces(); break;
            case 'I': n.k = IF; n.body = braces(); sp(); if (*p == '{') { n.n = 1; n.els = braces(); } break;
            case 'S': n.k = SELECT; n.id = ++nfor; n.a = num(); n.body = braces(); sp(); while (*p == '{') { n.cases.push_back(braces()); sp(); } if (*p == 'D') { p++; n.els = braces(); } break;
            case 'G': n.k = GOSUB; n.a = num(); break;
            case 'O': n.k = ONGOSUB; do n.labs.push_back(num()); while (*p++ == ','); break;
            case 'R': n.k = RETURN; break;
            case 'P': { char d = *p++; n.k = d == 'G' ? POPGOSUB : d == 'F' ? POPFOR : d == 'W' ? POPWHILE : d == 'U' ? POPREPEAT : d == 'I' ? POPIF : POPSELECT; break; }
            case 'J': n.k = GOTO; n.a = num(); break;
            case 'Z': n.k = END; break;
            case 'A': n.k = ASMRTS; break;
            case 'B': n.k = ASMJSR; n.a = num(); break;
            case 'N': n.k = NOP; break;
            case 'Q': n.k = num() ? REON : REOFF; break;
            default: fprintf(stderr, "unknown statement %c at %s\n", c, p); exit(1);
            }
            l.push_back(n);
        }
        return l;
    }
};
// all runs of a program: every sequence of decisions; prints the different results
static void every(const char *name, const Program &p, Opt o, int isrMode = 0, bool show = false) {
    printf("%s\n", name);
    if (show) printf("%s", source(p).c_str());
    for (int m = 0; m < 2; m++) {
        o.checked = m;
        Code c = compileProgram(p, o);
        if (c.bad) { printf("  %-9s compile error\n", m ? "checked" : "unchecked"); continue; }
        map<string, pair<long, vector<int>>> res;
        long runs = 0;
        vector<vector<int>> todo{{}};
        while (!todo.empty() && runs < 200000) {
            vector<int> d = todo.back(); todo.pop_back();
            long tmax = 0;
            for (long at = isrMode ? 0 : -1; at <= tmax; at++) {
                Machine x(c, o, 1);
                x.forced = d; x.countExempt = true; x.wantViol = B(V_STACK) | B(V_CORRUPT) | B(V_RETURN);
                x.maxsteps = 400; x.isrMode = isrMode; x.isrAt = at;
                x.run();
                runs++;
                if (at <= 0 && isrMode) tmax = x.ticks;
                if (at <= 0 && x.ndec > (int)d.size() && d.size() < 12) { auto a = d; a.push_back(0); auto b = d; b.push_back(1); todo.push_back(b); todo.push_back(a); break; }
                string s;
                size_t k = 0;
                for (auto &e : x.ev) { if (k++ > 6) { s += " .."; break; } s += e.src < 0 ? " none" : " " + to_string(e.src); if (e.chk) s += "(chk)"; }
                if (s.empty()) s = " no error";
                s = "handlers:" + s + " | " + x.why + (x.nL ? " | differs from L" : "") + (x.nU ? " | differs from U" : "") + (x.everLeft ? " | loop left" : "") + (x.odd ? " | other loop's values" : "");
                auto &r = res[s]; if (!r.first++) r.second = d;
            }
        }
        for (auto &r : res) { printf("  %-9s %5ld x %s   [", m ? "checked" : "unchecked", r.second.first, r.first.c_str()); for (int b : r.second.second) printf("%d", b); printf("]\n"); }
    }
}
static void setopt(Opt &o, const string &a) {
    size_t e = a.find('=');
    string k = a.substr(0, e); int v = atoi(a.c_str() + e + 1);
    map<string, int *> i{{"need", &o.need}, {"forEnd", &o.forEnd}, {"selTest", &o.selTest}, {"popBranch", &o.popBranch}, {"dropCrit", &o.dropCrit}, {"retStrict", &o.retStrict}, {"own", &o.own}, {"intr", &o.intr}, {"gotoEnd", &o.gotoEnd}, {"pgMark", &o.pgMark}, {"nb", &o.nb}, {"allocFail", &o.allocFail}};
    map<string, bool *> b{{"popAll", &o.popAll}, {"selBlock", &o.selBlock}, {"popKnown", &o.popKnown}, {"refuse", &o.refuseAfterPop}, {"retTest", &o.retTest}, {"r0", &o.r0}, {"cd", &o.cd}, {"errClear", &o.errClear}};
    if (i.count(k)) *i[k] = v; else if (b.count(k)) *b[k] = v; else { fprintf(stderr, "option %s?\n", k.c_str()); exit(1); }
}

int main(int argc, char **argv) {
    if (argc > 2 && string(argv[1]) == "try") {     // try PROGRAM [isr=PROGRAM] [stack=1|2] [trace=DECISIONS] [mode=0|1] [option=value]..
        Program p; Text t{argv[2]}; p.main = t.list();
        Opt o; int stack = 0, mode = -1; string tr; bool dotrace = false;
        for (int i = 3; i < argc; i++) {
            string a = argv[i];
            if (a.compare(0, 4, "isr=") == 0) { Text q{argv[i] + 4}; q.nerr = 50; q.nfor = 50; p.isr = q.list(); }
            else if (a.compare(0, 6, "stack=") == 0) stack = atoi(argv[i] + 6);
            else if (a.compare(0, 5, "mode=") == 0) mode = atoi(argv[i] + 5);
            else if (a.compare(0, 6, "trace=") == 0) { dotrace = true; tr = a.substr(6); }
            else setopt(o, a);
        }
        if (!dotrace) { every(argv[2], p, o, stack, true); return 0; }
        o.checked = mode > 0;
        Code c = compileProgram(p, o);
        Machine x(c, o, 1);
        for (char ch : tr) x.forced.push_back(ch == '1');
        x.trace = true; x.countExempt = true; x.wantViol = B(V_STACK) | B(V_CORRUPT) | B(V_RETURN); x.maxsteps = 60; x.isrMode = stack;
        x.run();
        printf("  -> %s\n", x.why.c_str());
        return 0;
    }
    string what = argc > 1 ? argv[1] : "help";
    double secs = argc > 2 ? atof(argv[2]) : 5;
    if (argc > 3) verbose = atoi(argv[3]) != 0;
    rich = 2;
    const int MUST = B(V_STACK) | B(V_CORRUPT) | B(V_RETURN);
    auto cfg = [&](bool checked, int want) { Cfg g; g.o.checked = checked; g.want = want; return g; };

    if (what.compare(0, 4, "tiny") == 0) {
        tiny = true;
        string w = what.substr(4);
        for (int m = 0; m < 2; m++) {
            const char *t = m ? "checked" : "unchecked";
            char b[160];
            Cfg g;
            g = cfg(m, MUST | B(V_L)); g.cleanonly = true; g.o.pgMark = 1; g.seeds = 6;
            if (w == "") {
                snprintf(b, sizeof b, "tiny: L legal programs, %s", t); search(b, L, g, secs);
                g.o.nb = 2; g.o.allocFail = 25;
                snprintf(b, sizeof b, "tiny: L, blocks of 2 records, 25%% fail, %s", t); search(b, L, g, secs);
                g = cfg(m, MUST); g.noodd = true; g.o.pgMark = 1; g.seeds = 6;
                snprintf(b, sizeof b, "tiny: G jumps out of and into For, %s", t); search(b, G, g, secs);
            }
            if (w == "rec") {          // the recommended rules; arg: 0 unchecked, 1 checked
                if (argc > 4 && !strchr(argv[4], '0' + m)) continue;
                for (int v = 0; v < 2; v++) for (Cls c : {L, G}) {
                    g = cfg(m, MUST | (c == L && !v ? B(V_L) : 0)); if (c == L) g.cleanonly = true; else g.noodd = true; g.seeds = 6;
                    g.o.need = 3; g.o.popBranch = 0; g.o.dropCrit = 3; g.o.nb = 2; g.o.allocFail = 10; g.o.pgMark = 1;
                    if (v) g.o.popAll = true; else g.o.own = 2;
                    snprintf(b, sizeof b, "tiny, recommended%s: class %c, %s", v ? ", every Pop removes, no stored K" : ", stored K", "SLG"[c], t); search(b, c, g, secs);
                }
            }
            if (w == "known") {        // does it find what is known?
                g.o.pgMark = false; snprintf(b, sizeof b, "tiny: L, Pop If behind Pop Gosub, %s", t); search(b, L, g, secs);
                g = cfg(m, MUST); g.noodd = true; g.o.need = 0; g.seeds = 6;
                snprintf(b, sizeof b, "tiny: G, tests only with a SetErr behind the first label, %s", t); search(b, G, g, secs);
                g.o.need = 3; snprintf(b, sizeof b, "tiny: G, the exact condition, %s", t); search(b, G, g, secs);
                g.countExempt = true; snprintf(b, sizeof b, "tiny: G, the exempt kind counted, %s", t); search(b, G, g, secs);
                g = cfg(m, B(V_L)); g.noodd = true; g.seeds = 6; snprintf(b, sizeof b, "tiny: G against the depth rule, %s", t); search(b, G, g, secs);
            }
        }
    }
    if (what == "stats") {              // how good the generator is: the ends of the runs per class
        for (Cls c : {S, L, G}) for (int m = 0; m < 2; m++) {
            Cfg g = cfg(m, 0);
            map<string, long> why; long n = 0, un = 0;
            double t0 = now();
            for (u64 s = 1; now() - t0 < secs; s++) { Program p = generate(s, c, false); Code k = compileProgram(p, g.o); if (k.bad) { un++; continue; } for (int i = 0; i < 4; i++) { why[runone(k, g, s * 7 + i).why]++; n++; } }
            printf("class %c, %s checking: %ld runs, %ld programs refused\n", "SLG"[c], m ? "with" : "without", n, un);
            for (auto &w : why) printf("   %6.2f%% %s\n", 100.0 * w.second / n, w.first.c_str());
        }
    }
    if (what == "full") {               // the form with every rule below
        for (int m = 0; m < 2; m++) {
            const char *t = m ? "with checking" : "without checking";
            char b[128];
            Cfg g = cfg(m, MUST | B(V_S) | B(V_L));
            snprintf(b, sizeof b, "S structured programs, %s", t); search(b, S, g, secs);
            g.o.nb = 2; g.o.allocFail = 25;
            snprintf(b, sizeof b, "S, blocks of 2 records, 25%% fail, %s", t); search(b, S, g, secs);
            g = cfg(m, MUST | B(V_L)); g.cleanonly = true;
            snprintf(b, sizeof b, "L legal programs, %s", t); search(b, L, g, secs);
            g.o.nb = 2; g.o.allocFail = 25;
            snprintf(b, sizeof b, "L, blocks of 2 records, 25%% fail, %s", t); search(b, L, g, secs);
            g = cfg(m, MUST); g.noodd = true;
            snprintf(b, sizeof b, "G jumps out of and into For, %s", t); search(b, G, g, secs);
            g.o.nb = 2; g.o.allocFail = 25;
            snprintf(b, sizeof b, "G, blocks of 2 records, 25%% fail, %s", t); search(b, G, g, secs);
        }
        Cfg g = cfg(true, MUST); g.noodd = true; search("G with RunErrsOff sections", G, g, secs, true, false, 0, 15);
        g = cfg(true, MUST | B(V_L)); g.cleanonly = true; search("L with RunErrsOff sections", L, g, secs, true, false, 0, 15);
    }
    if (what == "final") {              // two sets of rules: the brief's words, and the simplest that holds
        for (int v = 0; v < 2; v++) for (int m = 0; m < 2; m++) for (Cls c : {S, L, G}) {
            Cfg g = cfg(m, MUST | (c == G ? 0 : B(V_L)) | (c == S ? B(V_S) : 0));
            if (c == L) g.cleanonly = true; else g.noodd = true;
            if (v == 0) { g.o.need = 0; g.o.retStrict = 1; g.o.popBranch = 0; }     // the branch P < A7 with checking, "the same test" at Pop Gosub
            else { g.o.need = 3; g.o.retStrict = 0; g.o.popBranch = 0; g.o.nb = 3; g.o.allocFail = 10; g.o.pgMark = 1; }
            char b[160];
            snprintf(b, sizeof b, "%s: class %c, %s", v ? "simplest rules" : "the brief's words", "SLG"[c], m ? "checked" : "unchecked");
            search(b, c, g, secs, true, false, 0, m && c != S ? 5 : 0);
        }
    }
    if (what == "rec") {                // the rules as the report recommends them; arg: 0 unchecked, 1 checked
        for (int v = 0; v < 2; v++) for (int m = 0; m < 2; m++) for (Cls c : {S, L, G}) {
            if (argc > 4 && !strchr(argv[4], '0' + m)) continue;
            Cfg g = cfg(m, MUST | (c == G || v ? 0 : B(V_L)) | (c == S ? B(V_S) : 0));
            if (c == L) g.cleanonly = true; else g.noodd = true;
            g.o.need = 3; g.o.retStrict = 0; g.o.popBranch = 0; g.o.dropCrit = 3; g.o.nb = 3; g.o.allocFail = 10; g.o.pgMark = 1;
            if (v) g.o.popAll = true; else g.o.own = 2;
            char b[160];
            snprintf(b, sizeof b, "recommended%s: class %c, %s", v ? ", every Pop removes, no stored K" : ", stored K", "SLG"[c], m ? "checked" : "unchecked");
            search(b, c, g, secs, true, false, 0, m && c != S ? 5 : 0);
        }
    }
    if (what == "popall") {             // every Pop removes: only handlers of blocks left with a Goto go earlier than L says?
        for (int m = 0; m < 2; m++) for (int k = 0; k < 2; k++) for (int t = 0; t < 2; t++) {
            tiny = t;
            Cfg g = cfg(m, MUST | B(V_L)); g.cleanonly = true; g.o.popAll = true; g.o.pgMark = 1; g.o.need = 3; g.o.popBranch = 0; g.o.dropCrit = 3; g.o.endedOk = k;
            char b[160];
            snprintf(b, sizeof b, "%severy Pop removes, %s, %s", tiny ? "small programs, " : "", k ? "a live handler lost or an ended one kept" : "all differences from L", m ? "checked" : "unchecked");
            search(b, L, g, secs);
        }
    }
    if (what == "modes") {
        Opt o;
        modes("L legal programs: both modes", L, o, secs);
        modes("G jumps out of and into For: both modes", G, o, secs);
        // without the loops that keep nothing on the stack
        function<bool(const List &)> zero = [&](const List &l) -> bool { for (auto &n : l) { if (n.k == FOR && n.a == 0) return true; if (zero(n.body) || zero(n.els)) return true; for (auto &c : n.cases) if (zero(c)) return true; } return false; };
        modes("G, every For with values on the stack: both modes", G, o, secs, [&](const Program &p) { return !zero(p.main); });
        modes("G, only Fors without values: both modes", G, o, secs, [&](const Program &p) { function<bool(const List &)> nz = [&](const List &l) -> bool { for (auto &n : l) { if (n.k == FOR && n.a) return true; if (nz(n.body) || nz(n.els)) return true; for (auto &c : n.cases) if (nz(c)) return true; } return false; }; return !nz(p.main); });
    }
    if (what == "rule") {               // the user's rule: how far the form gives it
        for (int m = 0; m < 2; m++) for (int ow = 0; ow < 3; ow++) {
            Cfg g = cfg(m, B(V_U)); g.o.own = ow; g.noenter = true; g.o.pgMark = 1;
            char b[128];
            snprintf(b, sizeof b, "G against the user's rule, own=%s, %s", ow == 0 ? "P<=A7+K" : ow == 1 ? "P<=A7+Kin" : "both", m ? "checked" : "unchecked");
            search(b, G, g, secs, true);
        }
        for (int m = 0; m < 2; m++) for (int ow = 1; ow < 3; ow++) {
            Cfg g = cfg(m, MUST | B(V_L)); g.o.own = ow; g.cleanonly = true; g.o.pgMark = 1;
            char b[128];
            snprintf(b, sizeof b, "L legal programs, own=%s, %s", ow == 1 ? "P<=A7+Kin" : "both", m ? "checked" : "unchecked");
            search(b, L, g, secs, true);
        }
    }
    if (what == "abl") {                // what each rule is needed for
        for (int m = 0; m < 2; m++) {
            const char *t = m ? "checked" : "unchecked";
            struct { const char *name; Cls c; function<void(Opt &)> f; } tab[] = {
                {"no test in the Return", S, [](Opt &o) { o.retTest = false; }},
                {"Return: branch P < A7 in this mode", S, [](Opt &o) { o.retStrict = 2; }},
                {"no test behind Pop Gosub", L, [](Opt &o) { o.popBranch = -1; }},
                {"Pop Gosub: the Return's branch, drop with P<=A7 at its entry", L, [](Opt &o) { o.popBranch = 0; }},
                {"Pop Gosub: the Return's branch, drop with A7 of the test", L, [](Opt &o) { o.popBranch = 0; o.dropCrit = 2; }},
                {"Pop Gosub: P < A7, drop with A7 of the test", L, [](Opt &o) { o.dropCrit = 2; }},
                {"drop with P < A7 at its entry + 4", L, [](Opt &o) { o.dropCrit = 1; }},
                {"no first step (records below A7) in SetErr, ClrErr, block ends", L, [](Opt &o) { o.r0 = false; }},
                {"ErrFail's pointer not cleared", L, [](Opt &o) { o.errClear = false; }},
                {"Pop For in front of the loop's SetErr without removal", L, [](Opt &o) { o.popKnown = false; }},
                {"  the same with a stack test behind Pop For", L, [](Opt &o) { o.popKnown = false; o.forEnd = 1; o.selTest = 1; }},
                {"  removal behind Pop Gosub left out for the sub's blocks", L, [](Opt &o) { o.pgMark = 1; }},
                {"  one flag, then every Pop removes", L, [](Opt &o) { o.popAll = true; }},
                {"own call: P <= A7, without K", L, [](Opt &o) { o.own = 1; }},
                {"own call: P <= A7 or P+Kr <= A7+K", L, [](Opt &o) { o.own = 2; }},
            };
            int no = 0;
            for (auto &e : tab) {
                no++;
                if (argc > 4 && !strstr((string(",") + argv[4] + ",").c_str(), ("," + to_string(no) + ",").c_str())) continue;
                char b[160];
                Cfg g = cfg(m, MUST | B(V_L)); g.cleanonly = true; e.f(g.o);
                snprintf(b, sizeof b, "%s, %s", e.name, t);
                search(b, e.c, g, secs);
            }
        }
    }
    if (what == "goto") {               // a correct Goto and the end of a handler
        nopg = argc > 4;
        for (int m = 0; m < 2; m++) for (int ge = 0; ge < 3; ge++) {
            Cfg g = cfg(m, MUST | B(V_E)); g.cleanonly = true; g.o.gotoEnd = ge;
            char b[160];
            snprintf(b, sizeof b, "L, handler ends with a Goto out of its block: %s, %s", ge == 0 ? "the form" : ge == 1 ? "Goto removes" : "Goto removes, also behind Pop Gosub", m ? "checked" : "unchecked");
            search(b, L, g, secs);
        }
    }
    if (what == "text") {               // a subroutine inside the text of a For
        for (int t = 0; t < 2; t++) for (int m = 0; m < 2; m++) for (int ow = 0; ow < 3; ow++) {
            tiny = t; anylab = 60;
            Cfg g = cfg(m, MUST | B(V_L)); g.o.own = ow; g.textok = true; g.o.pgMark = 1;
            char b[160];
            snprintf(b, sizeof b, "%sprograms legal at run time, own %s, %s", tiny ? "small " : "", ow == 0 ? "P<=A7+K" : ow == 1 ? "P<=A7" : "P<=A7 or P+Kr<=A7+K", m ? "checked" : "unchecked");
            search(b, G, g, secs);
        }
    }
    if (what == "goto2") {              // the same without K; and against the user's rule
        for (int m = 0; m < 2; m++) for (int v = 0; v < 3; v++) {
            Cfg g = cfg(m, MUST | (v == 0 ? B(V_E) : v == 1 ? B(V_U) : 0)); g.o.gotoEnd = 1; g.o.own = 1;
            if (v == 0) g.cleanonly = true; else if (v == 1) g.noenter = true; else g.noodd = true;
            char b[160];
            snprintf(b, sizeof b, "Goto removes, own call: P <= A7 without K: %s, %s", v == 0 ? "L against E" : v == 1 ? "G against the user's rule" : "G, wrong stack", m ? "checked" : "unchecked");
            search(b, v == 0 ? L : G, g, secs);
        }
        Opt o; o.gotoEnd = 1; o.own = 1;
        modes("  both modes, G", G, o, secs);
    }
    if (what == "need") {               // the condition for the tests
        anylab = 30;
        introonly = argc > 4;
        for (int m = 0; m < 2; m++) for (int nd : {0, 1, 3}) {
            Cfg g = cfg(m, MUST); g.o.need = nd; g.noodd = true; g.o.pgMark = 1;
            char b[128];
            snprintf(b, sizeof b, "tests with a SetErr %s, %s", nd == 0 ? "behind the first label" : nd == 1 ? "behind it or in a loop" : "exact", m ? "checked" : "unchecked");
            search(b, G, g, secs);
            g.want = MUST | B(V_L); g.cleanonly = true;
            snprintf(b, sizeof b, "  L, %s", m ? "checked" : "unchecked");
            search(b, L, g, secs, true);
        }
    }
    if (what == "isr") {
        for (int m = 0; m < 2; m++) for (int im = 1; im <= 2; im++) for (int rec = 0; rec < 3; rec++) {
            if (argc > 4 && !strchr(argv[4], '0' + m * 6 + (im - 1) * 3 + rec)) continue;
            Cfg g = cfg(m, MUST | B(V_L)); g.cleanonly = true; g.o.intr = rec; g.isrMode = im; g.isrEvery = 12; g.o.pgMark = 1;
            char b[128];
            snprintf(b, sizeof b, "interrupts, stack %s, %s, %s", im == 1 ? "above" : "BELOW", rec == 0 ? "not recognised" : rec == 1 ? "A7 above the base" : "recognised exactly", m ? "checked" : "unchecked");
            search(b, L, g, secs, rec > 0, true);
        }
    }
    if (what == "async") {              // an exception in front of any instruction, also inside the sequences of the form
        for (int m = 0; m < 2; m++) for (Cls c : {S, L, G}) for (int cd = 0; cd < 2; cd++) {
            Cfg g = cfg(m, MUST); g.noodd = true; g.errEvery = 6; g.o.cd = cd;
            char b[128];
            snprintf(b, sizeof b, "exceptions anywhere, class %c%s, %s", "SLG"[c], cd ? ", CD's errtraplib" : "", m ? "checked" : "unchecked");
            search(b, c, g, secs);
        }
    }
    if (what == "cd") {
        for (int m = 0; m < 2; m++) for (Cls c : {S, L, G}) {
            Cfg g = cfg(m, MUST); g.o.cd = true; g.noodd = true;
            char b[128];
            snprintf(b, sizeof b, "CD's errtraplib (newest record), class %c, %s", "SLG"[c], m ? "checked" : "unchecked");
            search(b, c, g, secs);
        }
    }
    if (what == "asm") {
        for (int m = 0; m < 2; m++) for (int cd = 0; cd < 2; cd++) {
            Cfg g = cfg(m, MUST); g.o.cd = cd;
            char b[128];
            snprintf(b, sizeof b, "subroutines with RTS, JSR%s, %s", cd ? ", CD's errtraplib" : "", m ? "checked" : "unchecked");
            search(b, S, g, secs, true, false, 40);
        }
    }
    if (what == "oneisr") {             // seed s of the generator, run seed, stack, recognition, checked
        Cfg g = cfg(atoi(argv[8]), MUST | B(V_L)); g.cleanonly = true; g.o.pgMark = 1; g.isrMode = atoi(argv[6]); g.isrEvery = 12; g.o.intr = atoi(argv[7]);
        Program p = generate(atoll(argv[4]), L, true);
        printf("%s", source(p).c_str()); fflush(stdout);
        Res r = runone(compileProgram(p, g.o), g, atoll(argv[5]), true);
        printf("%s\n", r.why.c_str());
    }
    if (what == "one") {                // a program of the generator: seed, class, checked
        u64 s = atoll(argv[4]);
        Cfg g = cfg(atoi(argv[6]), 0);
        Program p = generate(s, (Cls)atoi(argv[5]), false);
        printf("%s", source(p).c_str());
        runone(compileProgram(p, g.o), g, 1, true);
    }
    return 0;
}
