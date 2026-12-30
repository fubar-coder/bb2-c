// Round 8, participant O: a host model of form "Gr" (the test in the Return).
// Written new (the round 7 files are gone).  Throw-away analysis code.
//
// Parts: AST of a small Blitz-like language, a compiler that places the code
// where programs/blitz2/src/{tokens1,tokens2,stmts}.c place it (both modes,
// RunErrsOff, the marks of Pop For), a stack machine, the runtime of the form in
// micro-steps (tick() between them: an interrupt can come there) and reference
// models with exact identities.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>
using namespace std;
typedef uint32_t u32;
typedef int32_t i32;
typedef uint64_t u64;

struct Rng {
    u64 s;
    explicit Rng(u64 seed) : s(seed * 0x9E3779B97F4A7C15ull + 0x1234567ull) { if (!s) s = 1; next(); next(); }
    u32 next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (u32)(s >> 32); }
    int below(int n) { return (int)(next() % (u32)n); }
    bool chance(int pct) { return below(100) < pct; }
};

// ------------------------------------------------------------------ AST
enum Kind : uint8_t {
    NOP, ERR, SETERR, CLRERR, ERRFAIL, FOR, WHILE, REPEAT, IF, SELECT, GOSUB, ONGOSUB,
    RETURN, POPGOSUB, POPFOR, POPWHILE, POPREPEAT, POPIF, POPSELECT, GOTO, LABEL, END,
    REOFF, REON, ASMRTS, ASMJSR
};
struct Node {
    Kind k = NOP;
    int id = 0;             // FOR, SETERR, LABEL: number in the source
    int a = 0;              // FOR: bytes of values S; ERR: bytes below; GOTO/GOSUB: label; SELECT: bytes of the value
    int n = 0;              // FOR: passes; IF: 1 = with Else
    vector<int> labs;       // ONGOSUB
    vector<Node> body, els; // SELECT: body = statements in front of the first Case, els = Default
    vector<vector<Node>> cases;
};
typedef vector<Node> List;

struct Program {
    List main;              // main program, End, subroutines
    List isr;               // the SetInt routine
};

// -------------------------------------------------------------- options
struct Opt {
    bool checked = false;   // runtime error checking
    // compile time
    int need = 2;           // the tests are in: 0 "SetErr behind the first label", 1 or in a loop, 2 always, 3 exact
    int forEnd = 0;         // test behind a For end: 0 none, 1 loops with a label in the body, 2 all; Pop For: 0 none, else all
    int selTest = 0;        // the same behind the pull of a Select's value and Pop Select
    int pgMark = 0;         // behind Pop Gosub, up to the next jump or label, no removal for the blocks open there: 1 at Pop If/While/Repeat/Select, 2 also at block ends
    int gotoEnd = 0;        // 1: the repeated pass knows the labels' blocks: a Goto ends the handlers of the blocks it leaves; 2: also behind Pop Gosub, by depth
    bool selBlock = true;   // the part of a Select in front of its first Case is a block with a removal at its end
    bool popAll = false;    // instead: one flag "a SetErr stands behind a Pop of its block", then every Pop removes
    bool popKnown = true;   // a Pop knows a SetErr that follows in its block (repeated pass)
    bool refuseAfterPop = false; // SetErr behind a Pop For of its loop: compile error
    // run time
    bool retTest = true;    // the test in the Return
    int popBranch = 1;      // Pop Gosub: -1 no test, 0 "the same test" (P <= A7), 1 P < A7
    int dropCrit = 0;       // 0: P <= A7 at drop's entry, 1: P < A7 at drop's entry + 4, 2: P <= A7 at the test, 3: as 0, but with checking the Return's drop is the end of a copy of gosubret (A7 = the slot)
    int retStrict = 0;      // branch at the Return: 0 P <= A7 in both modes, 1 P < A7 with checking (the brief), 2 always P < A7
    bool r0 = true;         // every operation first drops the records with P < A7
    int own = 0;            // 0: P <= A7+K, 1: P <= A7 + bytes inside the block meant, 2: P <= A7 or P+Kr <= A7+K
    int intr = 2;           // SetInt recognised: 0 never, 1 A7 above the base, 2 exactly
    bool cd = false;        // the CD's errtraplib: the newest record, A7 of the error is not known
    bool errClear = true;   // ErrFail's pointer cleared when its record goes
    int nb = 8;             // records per block
    int allocFail = 0;      // percent of allocations of a further block that fail
    bool endedOk = false;   // no violation of L if the handler L still has belongs to a block left with a Goto (reference E ended it)
};

// ------------------------------------------------------------- compiler
enum Op : uint8_t {
    O_NOP, O_ERR, O_DEC, O_JMP, O_GOTO, O_FOR, O_NCHK, O_STEP, O_FEND, O_GOSUB, O_ONGOSUB, O_GRET, O_RINL,
    O_RTEST, O_RTS, O_GPOP, O_PINL, O_PTEST, O_SETERR, O_REMOVE, O_ERRFAIL, O_SPUSH, O_SPULL, O_ATEST,
    O_END, O_ENTER, O_LEAVE, O_ASMRTS, O_ASMJSR, O_HSTART, O_ISREND, O_REFREM
};
struct Ins { Op op; int a = 0, b = 0, c = 0, d = 0, e = 0, f = 0; };

struct BI { Kind k; int id, bytes, dbody, no; bool err, lab, pre, everPopped; int popped; int gone = 0; };

struct Code {
    vector<Ins> code;
    vector<vector<int>> opens;      // source loops open at a statement (outer to inner)
    map<int, int> labpc, labopen;
    int isrpc = -1;
    bool want = false;              // the program needs the tests (rule need)
    bool bad = false;               // compile error
    bool hasErr = false;
    bool popFlag = false;           // a SetErr stands behind a Pop of its block
    vector<vector<int>> chains{{}}; // the blocks open at a place, outer to inner
    map<int, int> labchain, labK;
    set<int> errBlocks;             // blocks with a SetErr in them
    vector<int> ltargets;           // the lists of On..Gosub
};

struct Comp {
    const Opt &o;
    bool need;                      // emit the tests
    const set<int> *known;          // blocks with a SetErr, from the pass before
    Code c;
    vector<BI> blk;
    bool dbg = true;
    int inerr = 0;
    bool popFlag = false;           // from the pass before (popAll)
    const Code *before = nullptr;   // the pass before (gotoEnd)
    bool pgBefore = false;          // a Pop Gosub stands in front, no jump or label since
    int blkno = 0;
    bool labelSeen = false;
    vector<pair<int, int>> fix;     // code index -> label

    Comp(const Opt &op, bool n, const set<int> *k) : o(op), need(n), known(k) {}

    int K() { int s = 0; for (auto &b : blk) if (!b.popped) s += b.bytes; return s; }
    int Kin(size_t at) { int s = 0; for (size_t i = at + 1; i < blk.size(); i++) if (!blk[i].popped) s += blk[i].bytes; return s; }
    int chain() { vector<int> v; for (auto &b : blk) v.push_back(b.no); c.chains.push_back(v); return (int)c.chains.size() - 1; }
    int depth() { return (int)blk.size(); }
    int mark() { int n = inerr + 1; for (auto &b : blk) if (b.k != FOR) n++; return n; }
    void unmark() { int n = mark(); for (auto &b : blk) { if (b.popped >= n) b.popped = 0; if (b.gone >= n) b.gone = 0; } }
    void back() { for (auto &b : blk) b.gone = 0; }      // a jump or a label: the code behind belongs to the call again
    int open() {
        vector<int> v;
        for (auto &b : blk) if (!b.popped && (b.k == FOR || b.pre)) v.push_back(b.id);
        c.opens.push_back(v);
        return (int)c.opens.size() - 1;
    }
    int emit(Op op, int a = 0, int b = 0, int cc = 0, int d = 0, int e = 0, int f = 0) {
        c.code.push_back(Ins{op, a, b, cc, d, e, f});
        return (int)c.code.size() - 1;
    }
    int pc() { return (int)c.code.size(); }
    bool hasErr(const BI &b) { return !(o.pgMark && b.gone && (!b.bytes || o.pgMark == 2)) && (b.err || (o.popAll ? popFlag : o.popKnown && known && known->count(b.no))); }
    bool refErr(const BI &b) { return b.err || (known && known->count(b.no)); }

    BI &push(Kind k, int id, int bytes, bool pre = false) {
        blk.push_back(BI{k, id, bytes, depth() + 1, ++blkno, false, false, pre, false, 0});
        return blk.back();
    }
    // the end of the innermost block: its removal, then the marks
    void endblock() {
        BI &b = blk.back();
        if (b.err && !(o.pgMark == 2 && b.gone))
            emit(O_REMOVE, 1, b.dbody, K(), b.no, open(), 0);
        unmark();
    }
    void atest(int flag) { if (need && flag) emit(O_ATEST); }

    void list(const List &l) { for (auto &n : l) if (!c.bad) stmt(n); }

    void branch(const List &l, Kind k, int id) {    // a branch of If, Case, Default
        int no = blkno + 1;
        emit(O_ENTER, no);
        push(k, id, 0);
        list(l);
        endblock();
        blk.pop_back();
        emit(O_LEAVE, no);
    }

    void popbytes(BI &b, int S, bool isfor) {       // Pop For, Pop Select in front of the first Case
        if (hasErr(b))
            emit(O_REMOVE, 2, b.dbody, K(), b.no, open(), Kin(&b - &blk[0]));
        if (refErr(b)) emit(O_REFREM, 2, b.dbody, 0, b.no, open());
        if (isfor) emit(O_FEND, S, b.id, 1); else emit(O_SPULL, b.bytes, b.id, 1);
        b.popped = mark();
        b.everPopped = true;
        atest(isfor ? o.forEnd : o.selTest);
    }

    void stmt(const Node &n) {
        if (c.bad) return;
        switch (n.k) {
        case NOP: emit(O_NOP); break;
        case ERR: emit(O_ERR, n.a, 0, 0, 0, open()); break;
        case FOR: {
            int S = n.a, no = blkno + 1;
            emit(O_ENTER, no);
            int at = emit(O_FOR, n.id, S, n.n, 0);
            BI &b0 = push(FOR, n.id, S + (o.checked ? 4 : 0));
            (void)b0;
            int body = pc();
            list(n.body);
            if (o.checked && dbg) emit(O_NCHK, S);
            c.code[at].d = emit(O_STEP, n.id, S, body, n.n);
            endblock();
            BI b = blk.back();
            blk.pop_back();
            emit(O_FEND, S, n.id, 0);
            if (need && (o.forEnd == 2 || (o.forEnd == 1 && b.lab))) emit(O_ATEST);
            emit(O_LEAVE, no);
            break;
        }
        case WHILE: {
            int no = blkno + 1;
            emit(O_ENTER, no);
            int top = emit(O_DEC);
            push(WHILE, n.id, 0);
            list(n.body);
            emit(O_JMP, top);
            c.code[top].a = pc();
            endblock();
            blk.pop_back();
            emit(O_LEAVE, no);
            break;
        }
        case REPEAT: {
            int no = blkno + 1;
            emit(O_ENTER, no);
            int top = pc();
            push(REPEAT, n.id, 0);
            list(n.body);
            emit(O_DEC, top);
            endblock();
            blk.pop_back();
            emit(O_LEAVE, no);
            break;
        }
        case IF: {
            int at = emit(O_DEC);
            branch(n.body, IF, n.id);
            if (n.n) {
                int j = emit(O_JMP);
                c.code[at].a = pc();
                branch(n.els, IF, n.id);
                c.code[j].a = pc();
            } else
                c.code[at].a = pc();
            break;
        }
        case SELECT: {
            if (!n.body.empty()) {
                int no = blkno + 1;
                emit(O_ENTER, no);
                emit(O_SPUSH, n.a, 1000 + n.id);
                push(SELECT, 1000 + n.id, n.a, true);
                list(n.body);
                if (o.selBlock) endblock(); else unmark();
                blk.pop_back();
                emit(O_SPULL, n.a, 1000 + n.id, 0);
                atest(o.selTest);
                emit(O_LEAVE, no);
            }
            vector<int> js;
            for (auto &cs : n.cases) {
                int at = emit(O_DEC);
                branch(cs, SELECT, 1000 + n.id);
                js.push_back(emit(O_JMP));
                c.code[at].a = pc();
            }
            branch(n.els, SELECT, 1000 + n.id);
            for (int j : js) c.code[j].a = pc();
            break;
        }
        case SETERR: {
            if (inerr) { c.bad = true; return; }    // no SetErr in a handler
            bool loop = false;
            for (auto &b : blk) {
                b.err = true;
                b.gone = 0;
                c.errBlocks.insert(b.no);
                if (b.k == FOR || b.k == WHILE || b.k == REPEAT) loop = true;
                if (b.everPopped) c.popFlag = true;
                if (b.k == FOR && b.everPopped && o.refuseAfterPop) { c.bad = true; return; }
            }
            c.hasErr = true;
            if (labelSeen || (o.need == 1 && loop)) c.want = true;
            int at = emit(O_SETERR, 0, depth(), K(), n.id, open(), chain());
            int j = emit(O_JMP);
            c.code[at].a = pc();
            emit(O_HSTART);
            inerr = 1;
            list(n.body);
            unmark();
            inerr = 0;
            c.code[j].a = pc();
            break;
        }
        case CLRERR: emit(O_REMOVE, 0, depth(), K(), 0, open()); break;
        case ERRFAIL: emit(O_ERRFAIL); break;
        case GOSUB: fix.push_back({emit(O_GOSUB), n.a}); break;
        case ONGOSUB: {
            int at = emit(O_ONGOSUB, (int)c.ltargets.size(), (int)n.labs.size());
            (void)at;
            for (int l : n.labs) c.ltargets.push_back(l);
            break;
        }
        case GOTO:
            if (o.gotoEnd && before && before->labchain.count(n.a)) {
                const vector<int> &T = before->chains[before->labchain.at(n.a)];
                if (!pgBefore) {
                    size_t k = 0;
                    while (k < T.size() && k < blk.size() && T[k] == blk[k].no) k++;
                    for (size_t i = k; i < blk.size(); i++) if (refErr(blk[i])) { emit(O_REMOVE, 3, blk[i].dbody, K(), 0, open(), 0); break; }
                } else if (o.gotoEnd == 2)
                    emit(O_REMOVE, 3, (int)T.size() + 1, before->labK.at(n.a), 0, open(), 0);
            }
            pgBefore = false;
            fix.push_back({emit(O_GOTO, 0, 0, 0, 0, 0), n.a}); unmark(); back(); break;
        case RETURN:
            unmark();
            if (o.checked) emit(dbg ? O_GRET : O_RINL);
            if (need && o.retTest) emit(O_RTEST, o.checked ? 1 : 0, dbg ? 1 : 0);
            emit(O_RTS);
            back();
            break;
        case POPGOSUB:
            emit(o.checked ? (dbg ? O_GPOP : O_PINL) : O_PINL);
            if (need && o.popBranch >= 0) emit(O_PTEST, o.popBranch);
            { int n = mark(); for (auto &b : blk) b.gone = n; }
            pgBefore = true;
            break;
        case POPFOR: {
            BI *f = nullptr;
            for (size_t i = blk.size(); i-- > 0;) if (blk[i].k == FOR && !blk[i].popped) { f = &blk[i]; break; }
            if (!f) { c.bad = true; return; }
            int S = f->bytes - (o.checked ? 4 : 0);
            if (o.checked && dbg) emit(O_NCHK, S);
            popbytes(*f, S, true);
            break;
        }
        case POPSELECT: case POPWHILE: case POPREPEAT: case POPIF: {
            Kind k = n.k == POPSELECT ? SELECT : n.k == POPWHILE ? WHILE : n.k == POPREPEAT ? REPEAT : IF;
            BI *f = nullptr;
            for (size_t i = blk.size(); i-- > 0;) if (blk[i].k == k && !blk[i].popped) { f = &blk[i]; break; }
            if (!f) { c.bad = true; return; }
            if (f->pre) { popbytes(*f, f->bytes, false); break; }
            if (hasErr(*f)) emit(O_REMOVE, 2, f->dbody, K(), f->no, open(), Kin(f - &blk[0]));
            if (refErr(*f)) emit(O_REFREM, 2, f->dbody, 0, f->no, open());
            f->popped = mark();
            f->everPopped = true;
            break;
        }
        case LABEL:
            if (c.labpc.count(n.id)) { c.bad = true; return; }
            labelSeen = true;
            for (auto &b : blk) {
                b.lab = true;
                if (o.need == 3 && b.err && (b.k == FOR || b.k == WHILE || b.k == REPEAT)) c.want = true;
            }
            back();
            c.labpc[n.id] = pc();
            c.labopen[n.id] = open();
            c.labchain[n.id] = chain();
            c.labK[n.id] = K();
            pgBefore = false;
            break;
        case END: emit(O_END); unmark(); break;
        case REOFF: dbg = false; break;
        case REON: dbg = true; break;
        case ASMRTS: emit(O_ASMRTS); break;
        case ASMJSR: fix.push_back({emit(O_ASMJSR), n.a}); break;
        }
    }
    void program(const Program &p) {
        list(p.main);
        emit(O_END);
        if (!p.isr.empty()) {
            c.isrpc = pc();
            dbg = true;
            list(p.isr);
            emit(O_ISREND);
        }
        for (auto &f : fix) {
            if (!c.labpc.count(f.second)) { c.bad = true; return; }
            c.code[f.first].a = c.labpc[f.second];
            c.code[f.first].e = c.labopen[f.second];
            c.code[f.first].f = c.labchain[f.second];
        }
        for (int l : c.ltargets) if (!c.labpc.count(l)) { c.bad = true; return; }
    }
};

// the passes: the first finds out whether the tests are needed, a further one has them
inline Code compileProgram(const Program &p, const Opt &o) {
    Comp a(o, o.need == 2, nullptr);
    a.program(p);
    if (a.c.bad) return a.c;
    bool need = a.c.want || o.need == 2;
    Comp b(o, need, &a.c.errBlocks);
    b.popFlag = a.c.popFlag;
    b.before = &a.c;
    b.program(p);
    b.c.want = need;
    return b.c;
}

// -------------------------------------------------------------- machine
static const u32 NONE = 0xffffffffu;
static const u32 LOWMEM = 0x1000, BASE = 0x1800;        // the user stack, 2 KB
static const u32 ISRB = 0x0800, ISRA = 0x2000;          // a supervisor stack below or above it (tops)
static const u32 MEMSIZE = 0x2000;
static const u32 RETTAG = 0x40000000u;

struct Fld { u32 v = 0; int uid = -1; };
struct Rec { Fld h, P, d, K, hg, hf; };
struct RBlk { int prev = -1; Rec r[8]; bool used = false; };

struct UInfo { u32 P, h; int depth, src, call, instMark; size_t scope; bool intr, popped; vector<int> leftAt; bool exempt = false; int blk = 0; };
struct SCall { int id; u32 slot; size_t scopeBase; int ret; vector<int> entry; vector<int> ent = {}; };     // entry: the loops whose text the call was entered in
struct SLoop { int inst, src, call; u32 E; int bytes; };
struct Ctx { u32 A7, hg, hf; int pc; bool intr, ended; };

enum Viol { V_NONE, V_STACK, V_CORRUPT, V_S, V_L, V_U, V_RETURN, V_E };
static const char *const vname[] = {"none", "WRONG STACK", "CORRUPT RECORD", "differs from S (structured)",
                                    "differs from L (depth rule)", "differs from U (user's rule)", "RETURN to a wrong place", "differs from E (ends with a Goto too)"};

struct Event { int src; int ndec; bool chk; };

struct Machine {
    const Code &c;
    const Opt &o;
    Rng dec, idec;
    Rng misc;
    // memory
    uint8_t mem[MEMSIZE];
    // the runtime of the form
    vector<RBlk> pool;
    int cur = 0, n = 0, spare = -1;
    u32 topsp = NONE;
    int errblk = -1, erridx = -1;           // ErrFail's pointer
    bool errtext = false;
    // references
    vector<UInfo> ui;
    vector<SCall> calls;
    vector<SLoop> loops;
    vector<size_t> scopes;
    vector<int> rS, rL, rU, rE;             // live records (uid), oldest first
    int eS = -1, eL = -1, eU = -1, eE = -1; // the record that took the last error
    int nextcall = 1, nextinst = 1;
    // state of the run
    map<int, i32> cnt, icnt;
    Ctx m;
    bool misused = false, running = true, broken = false, structured = true, everLeft = false, entered = false, odd = false;
    int steps = 0, ndec = 0, maxsteps = 1500;
    int isrMode = 0;                        // 0 no interrupts, 1 stack above, 2 below
    long ticks = 0, isrAt = -1;             // the tick of the interrupt; -1: none
    int isrEvery = 0;                       // or a chance of 1/isrEvery at each tick
    int errEvery = 0;                       // a chance of 1/errEvery for an exception in front of each instruction
    bool inIsr = false, isrDead = false, behindPG = false;
    vector<int> pgSet;                      // the blocks the subroutine ended by Pop Gosub had opened
    int pgUid = 0;                          // records registered behind the last Pop Gosub have a number from here on
    int wantViol = 0;                       // bit set of violations that end the run
    Viol viol = V_NONE;
    int nerrors = 0, nhandled = 0, nisr = 0, ndrops = 0, nallocs = 0;
    int nU = 0, nL = 0;                     // differences seen (not ending the run)
    int downs = 0;
    int nExempt = 0;                        // wrong stacks of the exempt kind: registered while the loop was left, then the loop ended
    vector<Event> ev;
    bool trace = false, countExempt = false;
    vector<int> forced;                     // decisions given; then from dec
    string why;

    Machine(const Code &cc, const Opt &oo, u64 seed) : c(cc), o(oo), dec(seed), idec(seed ^ 77), misc(seed ^ 991) {
        memset(mem, 0, sizeof mem);
        pool.resize(1);
        m = Ctx{BASE, 0, 0, 0, false, false};
        calls.push_back(SCall{0, BASE + 64, 0, 0, {}});
        scopes.push_back(0);
    }
    u32 rd(u32 a) { if (a > MEMSIZE - 4) { stop("read outside"); return 0; } return (u32)mem[a] << 24 | mem[a + 1] << 16 | mem[a + 2] << 8 | mem[a + 3]; }
    void wr(u32 a, u32 v) { if (a > MEMSIZE - 4) { stop("write outside"); return; } mem[a] = v >> 24; mem[a + 1] = v >> 16; mem[a + 2] = v >> 8; mem[a + 3] = v; }
    void stop(const char *w) { if (running) { running = false; why = w; } }
    void hit(Viol v) { if (running && viol == V_NONE && (wantViol >> v & 1)) { viol = v; running = false; why = vname[v]; } }

    void setA7(Ctx &x, u32 v) {
        if (v > x.A7)
            for (auto &u : ui) if (u.intr == x.intr && !u.popped && u.P < v) u.popped = true;
        x.A7 = v;
        if (!x.intr) {
            if (v > BASE) { broken = true; stop("the main program's stack is popped"); }
            if (v < LOWMEM + 256) stop("stack full");
        } else {
            u32 top = (isrMode == 1 ? ISRA : ISRB) - 64;
            if (v > top) { stop("the interrupt routine's stack is popped"); x.A7 = top; }
            if (v < top - 0x700) { stop("the interrupt routine's stack is full"); x.A7 = top; }
        }
    }
    void push(Ctx &x, u32 v) { setA7(x, x.A7 - 4); if (running) wr(x.A7, v); }
    u32 pull(Ctx &x) { u32 v = rd(x.A7); setA7(x, x.A7 + 4); return v; }

    bool decision(Ctx &x) {
        if (x.intr) return idec.chance(50);
        ndec++;
        if ((size_t)ndec <= forced.size()) return forced[ndec - 1];
        return dec.chance(50);
    }

    // ---- interrupts
    void tick() {
        ticks++;
        if (inIsr || isrDead || !isrMode || c.isrpc < 0 || !running) return;
        if (isrAt == ticks || (isrEvery && misc.below(isrEvery) == 0)) isr();
    }
    void isr() {
        inIsr = true;
        nisr++;
        Ctx x{(isrMode == 1 ? ISRA : ISRB) - 64, 0, 0, c.isrpc, true, false};
        int s = 0;
        if (trace) printf("      -- interrupt, A7 %s the user stack\n", isrMode == 1 ? "above" : "below");
        while (running && !x.ended && s++ < 300) exec(x);
        if (s >= 300) stop("interrupt routine too long");
        for (auto &u : ui) if (u.intr) u.popped = true;
        if (trace) printf("      -- interrupt ends, %d records\n", count());
        inIsr = false;
    }
    bool isint(const Ctx &x) { return o.intr == 2 ? x.intr : o.intr == 1 ? x.A7 > BASE : false; }

    // ---- the runtime of the form
    Rec *at(int b, int i) { return &pool[b].r[i]; }
    int count() { int k = n, g = 0; for (int b = cur; pool[b].prev >= 0 && g++ < 1000; b = pool[b].prev) k += o.nb; return k; }
    // one record down in the registers (b, i); a block left empty becomes the spare
    void down(int &b, int &i) {
        if (o.errClear && errblk == b && erridx == i - 1) errblk = erridx = -1;
        tick();
        i--;
        if (i < 0 || !running || ++downs > 20000) { i = 0; if (running) { hit(V_CORRUPT); stop("the record stack is corrupt"); } return; }
        if (i == 0 && pool[b].prev >= 0) {
            int p = pool[b].prev;
            if (spare >= 0) pool[spare].used = false;       // FreeMem
            spare = b;
            tick();
            b = p;
            i = o.nb;
        }
    }
    void store(int b, int i) {
        cur = b; tick();
        n = i; tick();
        topsp = i ? at(b, i - 1)->P.v : NONE;
        tick();
    }
    bool below(int b, int i) { return i > 0 || pool[b].prev >= 0; }
    bool own(const Rec &r, u32 A7, int K, int Kr, int Kin) {
        (void)Kr;
        if (o.own == 0) return r.P.v <= A7 + K;
        if (o.own == 1) return r.P.v <= A7 + Kin;
        return r.P.v <= A7 + Kin || r.P.v + r.K.v <= A7 + K;
    }
    void rtDrop(Ctx &x, u32 limit) {        // every record with P < limit
        tick();
        if (isint(x)) return;
        ndrops++;
        int b = cur, i = n;
        tick();
        while (i > 0 && at(b, i - 1)->P.v < limit) down(b, i);
        store(b, i);
    }
    void rtRemove(Ctx &x, int d, int K, int Kin) {
        tick();
        if (isint(x)) return;
        int b = cur, i = n;
        tick();
        if (o.r0) while (i > 0 && at(b, i - 1)->P.v < x.A7) down(b, i);
        while (i > 0 && own(*at(b, i - 1), x.A7, K, 0, Kin) && (int)at(b, i - 1)->d.v >= d) down(b, i);
        store(b, i);
    }
    bool rtSetErr(Ctx &x, u32 h, int d, int K, int uid) {
        tick();
        if (isint(x)) return true;
        int b = cur, i = n;
        tick();
        if (o.r0) while (i > 0 && at(b, i - 1)->P.v < x.A7) down(b, i);
        while (i > 0 && own(*at(b, i - 1), x.A7, K, 0, 0) && (int)at(b, i - 1)->d.v >= d) down(b, i);
        if (i == o.nb) {
            int nw = spare;
            if (nw < 0) {
                nallocs++;
                if (o.allocFail && misc.chance(o.allocFail)) return false;
                nw = (int)pool.size();
                for (size_t q = 1; q < pool.size(); q++) if (!pool[q].used) { nw = (int)q; break; }
                if (nw == (int)pool.size()) pool.push_back(RBlk());
                pool[nw].used = true;
            } else
                spare = -1;
            tick();
            pool[nw].prev = b;
            b = nw;
            i = 0;
        }
        Rec *r = at(b, i);
        r->h = {h, uid}; tick(); r = at(b, i);
        r->P = {x.A7, uid}; tick(); r = at(b, i);
        r->d = {(u32)d, uid}; tick(); r = at(b, i);
        r->K = {(u32)K, uid}; tick(); r = at(b, i);
        r->hg = {x.hg, uid}; tick(); r = at(b, i);
        r->hf = {x.hf, uid}; tick();
        store(b, i + 1);
        return true;
    }

    // ---- references
    void exempt(const SLoop &l, u32 to) {
        for (auto &u : ui) if (!u.intr && !u.popped && u.P < to) for (int i : u.leftAt) if (i == l.inst) u.exempt = true;
    }
    int curcall() { return calls.back().id; }
    void cutloops(int call) { loops.erase(remove_if(loops.begin(), loops.end(), [&](const SLoop &l) { return l.call == call; }), loops.end()); }
    void endcall() {                        // Return or Pop Gosub
        int id = curcall();
        auto gone = [&](int u) { return ui[u].call == id; };
        rL.erase(remove_if(rL.begin(), rL.end(), gone), rL.end());
        rU.erase(remove_if(rU.begin(), rU.end(), gone), rU.end());
        rE.erase(remove_if(rE.begin(), rE.end(), gone), rE.end());
        scopes.resize(calls.back().scopeBase);
        size_t sc = scopes.size();
        rS.erase(remove_if(rS.begin(), rS.end(), [&](int u) { return ui[u].scope > sc; }), rS.end());
        cutloops(id);
        calls.pop_back();
    }
    // the loops of the running call that no loop open in the source stands for
    vector<int> left(int e) {
        vector<int> v;
        const vector<int> &O = c.opens[e];
        size_t k = O.size();
        for (size_t i = loops.size(); i-- > 0;) {
            if (loops[i].call != curcall()) break;
            if (k > 0 && O[k - 1] == loops[i].src) k--;
            else v.push_back(loops[i].inst);
        }
        return v;
    }
    bool unmatched(int e) {
        const vector<int> &O = c.opens[e];
        size_t k = O.size();
        for (size_t i = loops.size(); i-- > 0;) {
            if (loops[i].call != curcall()) break;
            if (k > 0 && O[k - 1] == loops[i].src) k--;
        }
        return k > 0;
    }
    // a loop is open in the source that is neither open in this call nor one whose text the call was entered in
    bool misfit(int e) {
        vector<int> O = c.opens[e];
        for (size_t i = loops.size(); i-- > 0;) {
            if (loops[i].call != curcall()) break;
            auto at = find(O.begin(), O.end(), loops[i].src);
            if (at != O.end()) O.erase(at);
        }
        for (int l : O) { auto &en = calls.back().entry; if (find(en.begin(), en.end(), l) == en.end()) return true; }
        return false;
    }
    void refRemove(int d, int e, int blk = 0) {      // blk: the block of a block end or Pop; behind Pop Gosub the sub's blocks are not the caller's
        int from = blk && behindPG && find(pgSet.begin(), pgSet.end(), blk) != pgSet.end() ? pgUid : 0;
        vector<int> lf = left(e);
        if (!lf.empty()) everLeft = true;           // also behind Pop Gosub in a sub called from a loop
        if (misfit(e)) misused = true;
        int id = curcall();
        auto deep = [&](int u) { return u >= from && ui[u].call == id && ui[u].depth >= d; };
        rL.erase(remove_if(rL.begin(), rL.end(), deep), rL.end());
        rE.erase(remove_if(rE.begin(), rE.end(), deep), rE.end());
        rU.erase(remove_if(rU.begin(), rU.end(), [&](int u) {
            if (u < from || ui[u].call != id || ui[u].depth < d) return false;
            for (int l : lf) if (l >= ui[u].instMark) return false;     // installed before a loop that is still open
            return true;
        }), rU.end());
    }
    void refScope() { size_t s = scopes.size(); rS.erase(remove_if(rS.begin(), rS.end(), [&](int u) { return ui[u].scope == s; }), rS.end()); }
    int popped(vector<int> &r, int u) {     // ErrFail: u and everything above it
        for (size_t i = 0; i < r.size(); i++) if (r[i] == u) { r.resize(i); return 1; }
        return 0;
    }

    // ---- an error with the stack pointer A7e; chk: one only a checked program raises
    void raise(Ctx &x, u32 A7e, bool chk) {
        if (!running) return;
        if (x.intr) {
            if (o.checked) x.ended = true; else stop("error in an interrupt");
            return;
        }
        nerrors++;
        errtext = true;
        int b = cur, i = n;
        int guard = 0;
        if (!o.cd) while (i > 0 && at(b, i - 1)->P.v < A7e && guard++ < 5000) {
            i--;
            if (i == 0 && pool[b].prev >= 0) { b = pool[b].prev; i = o.nb; }
        }
        int uid = -1;
        if (i > 0) {
            Rec &r = *at(b, i - 1);
            uid = r.P.uid;
            if (r.h.uid != uid || r.d.uid != uid || r.hg.uid != uid || r.hf.uid != uid) hit(V_CORRUPT);
            if (ui[uid].popped || r.P.v < A7e) { if (ui[uid].exempt && !countExempt) { nExempt++; stop("exempt: wrong stack"); return; } hit(V_STACK); }
        }
        ev.push_back(Event{uid >= 0 ? ui[uid].src : -1, ndec, chk});
        int s = rS.empty() ? -1 : rS.back(), l = rL.empty() ? -1 : rL.back(), u = rU.empty() ? -1 : rU.back(), ee = rE.empty() ? -1 : rE.back();
        if (trace) printf("      ERROR at A7=%s -> handler %d (S %d, L %d, U %d)\n", lev(A7e).c_str(), uid < 0 ? -1 : ui[uid].src,
                          s < 0 ? -1 : ui[s].src, l < 0 ? -1 : ui[l].src, u < 0 ? -1 : ui[u].src);
        if (viol != V_NONE) return;
        if (structured && uid != s) hit(V_S);
        if (uid != l) {
            nL++;
            auto in = [](const vector<int> &r, int q) { return find(r.begin(), r.end(), q) != r.end(); };
            if (!o.endedOk || (uid >= 0 && !in(rL, uid)) || (l >= 0 && in(rE, l))) hit(V_L);
        }
        if (uid != u) { nU++; hit(V_U); }
        if (uid != ee) hit(V_E);
        if (!running) return;
        if (uid < 0) { stop("no handler"); return; }
        nhandled++;
        behindPG = false;                       // the handler is code of the record's call
        Rec r = *at(b, i - 1);
        // the runtime: everything above goes, ErrFail's pointer
        { int bb = cur, ii = n; while (running && !(bb == b && ii == i)) down(bb, ii); store(bb, ii); }
        errblk = b; erridx = i - 1;
        eS = s; eL = l; eU = u; eE = ee;
        if (uid != ee) { follow(rE); eE = uid; }
        if (uid != l) { follow(rL); eL = uid; }         // a counted difference: the reference goes on as the form
        if (uid != u) { follow(rU); eU = uid; }
        if (structured && uid != s) { follow(rS); eS = uid; }
        auto after = [&](vector<int> &r) { r.erase(remove_if(r.begin(), r.end(), [&](int q) { return q > uid; }), r.end()); };
        after(rL); after(rU); after(rS); after(rE);                // what was installed later has gone
        // the references: the calls, loops and scopes opened since
        while (calls.size() > 1 && calls.back().slot < r.P.v) { cutloops(calls.back().id); calls.pop_back(); }
        int im = ui[uid].instMark, cid = curcall();
        loops.erase(remove_if(loops.begin(), loops.end(), [&](const SLoop &q) { return q.inst >= im || (q.call != cid && false); }), loops.end());
        if (scopes.size() > ui[uid].scope) scopes.resize(ui[uid].scope);
        setA7(x, r.P.v);
        x.hg = r.hg.v; x.hf = r.hf.v;
        x.pc = (int)r.h.v;
    }
    void follow(vector<int> &r) {
        r.clear();
        vector<int> bl;
        for (int b = cur; b >= 0 && bl.size() < 1000; b = pool[b].prev) bl.push_back(b);
        reverse(bl.begin(), bl.end());
        for (int b : bl) for (int i = 0; i < (b == cur ? n : o.nb); i++) r.push_back(at(b, i)->P.uid);
    }
    string lev(u32 a) { char t[32]; snprintf(t, sizeof t, "base-%d", (int)(BASE - a)); return a > BASE ? "above" : t; }

    void test(Ctx &x, bool strict, bool jsr, bool tail = false) {      // cmpa.l topsp,a7 and the branch
        u32 t = topsp;
        tick();
        bool take = strict ? x.A7 > t : x.A7 >= t;
        if (!take) return;
        u32 in = x.A7 - (jsr || tail ? 4 : 0);              // A7 at drop's entry
        rtDrop(x, o.dropCrit == 1 ? in + 4 : o.dropCrit == 2 ? x.A7 + 1 : in + 1);
    }

    void exec(Ctx &x) {
        const Ins &q = c.code[x.pc];
        int pc0 = x.pc;
        x.pc++;
        if (trace && !x.intr && q.op != O_ENTER && q.op != O_LEAVE && q.op != O_REFREM) show(x, q, pc0);
        switch (q.op) {
        case O_NOP: case O_HSTART: break;
        case O_ERR: raise(x, x.A7 - q.a, false); break;
        case O_DEC: if (!decision(x)) x.pc = q.a; break;
        case O_JMP: x.pc = q.a; break;
        case O_GOTO:
            if (!x.intr) {
                behindPG = false;
                {
                    const vector<int> &T = c.chains[q.f];
                    int id = curcall();
                    rE.erase(remove_if(rE.begin(), rE.end(), [&](int u) { return ui[u].call == id && ui[u].blk && find(T.begin(), T.end(), ui[u].blk) == T.end(); }), rE.end());
                }
                structured = false;
                if (!left(q.e).empty()) everLeft = true;
                if (unmatched(q.e)) entered = true;
                if (misfit(q.e)) misused = true;
            }
            x.pc = q.a;
            break;
        case O_FOR: {
            u32 E = x.A7;
            if (o.checked) push(x, x.hf);
            int S = q.b;
            u32 below = x.A7;
            if (S == 2) { setA7(x, x.A7 - 2); mem[x.A7] = 0; mem[x.A7 + 1] = q.c; }
            else if (S == 4) push(x, q.c);
            else if (S == 8) { push(x, q.c); push(x, 1); }
            else if (S == 12) { push(x, 0x5555); push(x, q.c); push(x, 1); }
            if (o.checked) x.hf = below;
            if (!x.intr) loops.push_back(SLoop{nextinst++, q.a, curcall(), E, S + (o.checked ? 4 : 0)});
            (x.intr ? icnt : cnt)[q.a] = 0;
            x.pc = q.d;
            break;
        }
        case O_NCHK: if (x.A7 + q.a != x.hf) raise(x, x.A7 - 4, true); break;
        case O_STEP: {      // the counter plus step against the end value on the stack
            i32 end = q.d, st = 1;
            if (q.b == 2) end = (int16_t)(mem[x.A7] << 8 | mem[x.A7 + 1]);
            else if (q.b == 4) end = (i32)rd(x.A7);
            else if (q.b >= 8) { st = (i32)rd(x.A7); end = (i32)rd(x.A7 + 4); }
            i32 &v = (x.intr ? icnt : cnt)[q.a];
            v = (i32)((u32)v + (u32)st);
            if (v <= end) x.pc = q.c;
            break;
        }
        case O_FEND: {
            if (!x.intr) {
                if (loops.empty() || loops.back().call != curcall()) { broken = true; stop("Next without For"); return; }
                if (loops.back().src != q.b) odd = true;
                exempt(loops.back(), x.A7 + q.a + (o.checked ? 4 : 0));
                loops.pop_back();
            }
            if (o.checked) { u32 h = rd(x.A7 + q.a); setA7(x, x.A7 + q.a + 4); x.hf = h; }
            else setA7(x, x.A7 + q.a);
            if (q.c) structured = false;
            break;
        }
        case O_SPUSH: {
            u32 E = x.A7;
            for (int i = 0; i < q.a; i += 4) push(x, 7);
            if (!x.intr) loops.push_back(SLoop{nextinst++, q.b, curcall(), E, q.a});
            break;
        }
        case O_SPULL:
            if (!x.intr) {
                if (loops.empty() || loops.back().call != curcall()) { broken = true; stop("Select without its value"); return; }
                if (loops.back().src != q.b) odd = true;
                exempt(loops.back(), x.A7 + q.a);
                loops.pop_back();
            }
            setA7(x, x.A7 + q.a);
            if (q.c) structured = false;
            break;
        case O_ATEST: test(x, true, true); break;
        case O_GOSUB: gosub(x, q.a, q.e); break;
        case O_ONGOSUB: {
            int k = x.intr ? idec.below(q.b + 1) : (decision(x) ? 1 + (int)(ndec % q.b) : 0);
            if (k == 0) break;
            int l = c.ltargets[q.a + k - 1];
            gosub(x, c.labpc.at(l), c.labopen.at(l));
            break;
        }
        case O_GRET:
            if (x.hg != x.A7 + 4) { raise(x, x.A7 - 4, true); break; }
            x.hg = rd(x.A7 + 4);
            wr(x.A7 + 4, rd(x.A7));
            setA7(x, x.A7 + 4);
            break;
        case O_RINL:
            x.hg = rd(x.A7 + 4);
            wr(x.A7 + 4, rd(x.A7));
            setA7(x, x.A7 + 4);
            break;
        case O_RTEST: test(x, o.retStrict == 2 || (o.retStrict == 1 && q.a == 1), false, o.dropCrit == 3 && q.a && q.b); break;
        case O_RTS: case O_ASMRTS: {
            if (!x.intr && calls.size() <= 1) { broken = true; stop("Return in the main program"); return; }
            u32 slot = x.intr ? 0 : calls.back().slot;
            u32 top = x.A7;
            u32 v = pull(x);
            if (!running) return;
            if (q.op == O_ASMRTS) structured = false;
            if (!x.intr) {
                // the slot's place: with checking the address has moved up one long
                if (top != slot + (o.checked && q.op == O_RTS ? 4 : 0) || (v & 0xf0000000u) != RETTAG) { broken = true; stop("the return address is not on top"); return; }
                if ((int)(v & 0xffffff) != calls.back().ret) { hit(V_RETURN); stop("wrong return address"); return; }
                endcall();
                behindPG = false;
            } else if ((v & 0xf0000000u) != RETTAG) { stop("interrupt: the return address is not on top"); return; }
            x.pc = (int)(v & 0xffffff);
            break;
        }
        case O_GPOP: case O_PINL:
            if (q.op == O_GPOP && x.hg != x.A7 + 4) { raise(x, x.A7 - 4, true); break; }
            if (!x.intr) {
                if (calls.size() <= 1 || calls.back().slot != x.A7) { broken = true; stop("Pop Gosub without its address"); return; }
                structured = false;
            }
            if (o.checked) { x.hg = rd(x.A7 + 4); setA7(x, x.A7 + 8); }
            else setA7(x, x.A7 + 4);
            if (!x.intr && running) { pgSet = calls.back().ent; endcall(); behindPG = true; pgUid = (int)ui.size(); }
            break;
        case O_PTEST: test(x, q.a == 1, true); break;
        case O_SETERR: {
            int uid = (int)ui.size();
            ui.push_back(UInfo{x.A7, (u32)q.a, q.b, q.d, x.intr ? -1 : curcall(), nextinst, scopes.size(), x.intr, false, x.intr ? vector<int>() : left(q.e), false});
            if (!rtSetErr(x, (u32)q.a, q.b, q.c, uid)) { raise(x, x.A7 - 12, false); break; }
            if (!x.intr) {
                refRemove(q.b, q.e);
                refScope();
                rS.push_back(uid); rL.push_back(uid); rU.push_back(uid); rE.push_back(uid);
                ui[uid].blk = c.chains[q.f].empty() ? 0 : c.chains[q.f].back();
            }
            break;
        }
        case O_REMOVE:
            rtRemove(x, q.b, q.c, q.f);
            if (!x.intr && q.a < 2) {
                refRemove(q.b, q.e, q.a == 1 ? q.d : 0);
                if (q.a == 0) refScope();
            }
            break;
        case O_REFREM: if (!x.intr) { refRemove(q.b, q.e, q.d); structured = false; } break;
        case O_ERRFAIL: {
            if (x.intr) break;              // the text: nothing in a SetInt routine
            if (!errtext) break;
            if (errblk >= 0) {
                int b = cur, i = n, eb = errblk, ei = erridx;
                bool there = false;
                { int bb = b, ii = i; int g = 0; while ((ii > 0 || pool[bb].prev >= 0) && g++ < 5000) { if (ii == 0) { bb = pool[bb].prev; ii = o.nb; continue; } if (bb == eb && ii - 1 == ei) { there = true; break; } ii--; } }
                if (there) { while (running && !(b == eb && i == ei + 1)) down(b, i); down(b, i); store(b, i); }
                errblk = erridx = -1;
            }
            popped(rS, eS); popped(rL, eL); popped(rU, eU); popped(rE, eE);
            eS = eL = eU = eE = -1;
            raise(x, x.A7, false);
            break;
        }
        case O_END: stop("End"); break;
        case O_ENTER: if (!x.intr) { scopes.push_back(0); calls.back().ent.push_back(q.a); if (behindPG) pgSet.erase(remove(pgSet.begin(), pgSet.end(), q.a), pgSet.end()); } break;
        case O_LEAVE:
            if (!x.intr) {
                if (scopes.size() > calls.back().scopeBase + 1) scopes.pop_back();
                { auto &en = calls.back().ent; for (size_t i = en.size(); i-- > 0;) if (en[i] == q.a) { en.erase(en.begin() + i); break; } }
                size_t sc = scopes.size();
                rS.erase(remove_if(rS.begin(), rS.end(), [&](int u) { return ui[u].scope > sc; }), rS.end());
            }
            break;
        case O_ASMJSR:
            push(x, RETTAG | (u32)x.pc);
            if (!x.intr) { calls.push_back(SCall{nextcall++, x.A7, scopes.size(), x.pc, {}}); scopes.push_back(0); structured = false; }
            x.pc = q.a;
            break;
        case O_ISREND: x.ended = true; break;
        }
    }
    void gosub(Ctx &x, int to, int e) {
        if (!x.intr) behindPG = false;
        if (o.checked) { push(x, x.hg); x.hg = x.A7; }
        push(x, RETTAG | (u32)x.pc);
        if (!x.intr) {
            calls.push_back(SCall{nextcall++, x.A7, scopes.size(), x.pc, c.opens[e]});
            scopes.push_back(0);
            if (unmatched(e)) entered = true;
        }
        x.pc = to;
    }
    void show(const Ctx &x, const Ins &q, int at) {
        static const char *const nm[] = {"nop", "Error", "If?", "bra", "Goto", "For", "nextchk", "step/compare", "loop off the stack", "Gosub", "On..Gosub",
            "gosubret", "Return inline", "test in the Return", "rts", "gosubpop", "Pop Gosub", "test behind Pop Gosub", "SetErr", "remove", "ErrFail", "Select value",
            "Select value off", "test (P < A7)", "End", "enter", "leave", "RTS (asm)", "JSR (asm)", "handler", "isr end", "(reference)"};
        printf("  %3d %-22s A7=%-9s topsp=%-9s records %d", at, nm[q.op], lev(x.A7).c_str(), topsp == NONE ? "none" : lev(topsp).c_str(), count());
        if (q.op == O_SETERR) printf("  handler %d, depth %d, K %d", q.d, q.b, q.c);
        if (q.op == O_REMOVE) printf("  %s, depth >= %d, K %d", q.a == 0 ? "ClrErr" : q.a == 1 ? "block end" : q.a == 2 ? "Pop" : "Goto", q.b, q.c);
        printf("\n");
    }
    void run() {
        while (running && steps++ < maxsteps) {
            tick();
            if (running && errEvery && misc.below(errEvery) == 0) raise(m, m.A7, false);
            if (running) exec(m);
        }
        if (running) stop("step limit");
    }
};

// ----------------------------------------------------------- the source
inline void ind(string &s, int d) { s.append(d * 2, ' '); }
inline void print(string &s, const List &l, int d) {
    for (auto &n : l) {
        if (n.k == LABEL) { s += ".l" + to_string(n.id) + "\n"; continue; }
        ind(s, d);
        switch (n.k) {
        case NOP: s += "<statement>\n"; break;
        case ERR: s += n.a ? "<error in a library command, " + to_string(n.a) + " bytes deep>\n" : "<error>\n"; break;
        case SETERR: s += "SetErr            ; handler " + to_string(n.id) + "\n"; print(s, n.body, d + 1); ind(s, d); s += "End SetErr\n"; break;
        case CLRERR: s += "ClrErr\n"; break;
        case ERRFAIL: s += "ErrFail\n"; break;
        case FOR: s += "For i" + to_string(n.id) + "=1 To " + to_string(n.n) + "     ; " + to_string(n.a) + " bytes of values\n"; print(s, n.body, d + 1); ind(s, d); s += "Next\n"; break;
        case WHILE: s += "While ?\n"; print(s, n.body, d + 1); ind(s, d); s += "Wend\n"; break;
        case REPEAT: s += "Repeat\n"; print(s, n.body, d + 1); ind(s, d); s += "Until ?\n"; break;
        case IF: s += "If ?\n"; print(s, n.body, d + 1); if (n.n) { ind(s, d); s += "Else\n"; print(s, n.els, d + 1); } ind(s, d); s += "EndIf\n"; break;
        case SELECT:
            s += "Select ?          ; " + to_string(n.a) + " bytes in front of the first Case\n";
            print(s, n.body, d + 1);
            for (auto &c : n.cases) { ind(s, d); s += "Case ?\n"; print(s, c, d + 1); }
            ind(s, d); s += "Default\n"; print(s, n.els, d + 1); ind(s, d); s += "End Select\n"; break;
        case GOSUB: s += "Gosub l" + to_string(n.a) + "\n"; break;
        case ONGOSUB: { s += "On ? Gosub"; for (size_t i = 0; i < n.labs.size(); i++) s += (i ? ",l" : " l") + to_string(n.labs[i]); s += "\n"; break; }
        case RETURN: s += "Return\n"; break;
        case POPGOSUB: s += "Pop Gosub\n"; break;
        case POPFOR: s += "Pop For\n"; break;
        case POPWHILE: s += "Pop While\n"; break;
        case POPREPEAT: s += "Pop Repeat\n"; break;
        case POPIF: s += "Pop If\n"; break;
        case POPSELECT: s += "Pop Select\n"; break;
        case GOTO: s += "Goto l" + to_string(n.a) + "\n"; break;
        case END: s += "End\n"; break;
        case REOFF: s += "RunErrsOff\n"; break;
        case REON: s += "RunErrsOn\n"; break;
        case ASMRTS: s += "RTS               ; assembler\n"; break;
        case ASMJSR: s += "JSR l" + to_string(n.a) + "            ; assembler\n"; break;
        default: break;
        }
    }
}
inline string source(const Program &p) {
    string s;
    print(s, p.main, 1);
    if (!p.isr.empty()) { s += "  ; SetInt routine\n"; print(s, p.isr, 2); }
    return s;
}
inline int size(const List &l) {
    int k = 0;
    for (auto &n : l) { k += 1 + size(n.body) + size(n.els); for (auto &c : n.cases) k += 1 + size(c); if (n.k == FOR) k += n.a / 4 + (n.n > 1); if (n.k == ERR && n.a) k++; if (n.k == ONGOSUB) k++; }
    return k;
}
