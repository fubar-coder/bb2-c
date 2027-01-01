// test_errscope - the open blocks of the source and what the first pass of
// a compile leaves behind for its SetErr (programs/blitz2/src/errscope.c;
// change seterr-scope, design D1, D2 and D4).  A small reader stands for the
// compiler: it goes over a source of one word per statement in two passes, as
// compile.c does, and notes in the second one what the functions answer.
// Tested: which SetErr count, the depth and the bytes on the stack at each,
// which ends of blocks, Pops and Gotos remove handlers and from which depth,
// which programs get the tests of design D3, a second pass only for a
// program with a SetErr that counts, no memory for one without, a source
// with thousands of blocks, SetErr and Goto, out of memory at every block
// of memory, passes that differ, blocks that end in a handler or are open at
// its end, the ClrErr and Return with a warning (design D8), a Defer in the
// main program and in procedures (change scope-cleanup, #1477), no answer
// outside a compile, and the places (change defer-block-heads, design, decisions 1
// to 5): each row and point of decision 2, both kinds of code of decision 3, each
// point of decision 4, and the limits of their numbers.  Built a second time with BLITZ2_SIZECHECK, where every
// pass gives out the places and compares them (errscopecheck).
#include <cstdint>
#include <cstdlib>
#include <list>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include <snitch/snitch.hpp>
extern "C" {
#include "errscope.h"
}

namespace {

long blocksleft = -1;           // blocks of memory the system still has (-1: any)
long blocksheld = 0;            // given and not back
long blocksmade = 0;
struct nomem {};                // thrown through errscope.c (-fexceptions)
struct crossed {};              // the same
std::set<const struct scope *> incase;  // the open Selects behind their first Case

} // namespace

extern "C" {

void *errscope_getblock(void)
{
    if (blocksleft == 0)
        return nullptr;
    if (blocksleft > 0)
        blocksleft--;
    blocksheld++;
    blocksmade++;
    return std::malloc(sizeof(struct wordblock));
}

void errscope_freeblock(void *block)
{
    blocksheld--;
    std::free(block);
}

void errscope_nomem(void)
{
    throw nomem{};
}

void errscope_crossed(void)
{
    throw crossed{};
}

// a For has 4 bytes on the stack, the part of a Select in front of its first Case 2
uint16_t errscope_bytes(const struct scope *s)
{
    return s->kind == SCOPE_FOR ? 4 : s->kind == SCOPE_SELECT && !incase.count(s) ? 2 : 0;
}

} // extern "C"

namespace {

// The words: For While Repeat If Select, Next Wend Until EndIf EndSelect,
// Else Case, SetErr EndSetErr ClrErr, Defer, Proc EndProc, PopFor PopIf ...,
// PopGosub, Return, End, :NAME (a label), >NAME (a Goto to it), *NAME,NAME (an
// On..Goto), Gosub, ? (?label or assembler), SetInt EndSetInt, bygosub? (asks for it), x (any
// other statement).
struct reader {
    struct ref {
        std::string label;
        struct errjump g;
    };
    std::list<struct scope> open;           // the compiler's nodes
    std::map<std::string, struct spot> labels;
    std::vector<ref> refs;
    std::string found;                      // the notes of the last pass
    std::string given;                      // the places the last pass got (place)
    std::string depths;                     // what errscope_goto gives in the last pass
    int lefts = 0;                          // the Gotos that leave a For without Pop For, in the first
    bool tests = false;                     // note the removals that expect no handler

    static uint8_t kindof(const std::string &w)
    {
        static const char *const names[] = { "For", "While", "Repeat", "If", "Select" };
        static const char *const ends[] = { "Next", "Wend", "Until", "EndIf", "EndSelect" };

        for (int i = 0; i < 5; i++)
            if (w == names[i] || w == ends[i] || w == std::string("Pop") + names[i])
                return (uint8_t)(i + 1);
        return 0;
    }
    void note(const std::string &w, long n)
    {
        found += (found.empty() ? "" : " ") + w + std::to_string(n);
    }
    // a note of the places; @: found by the stack pointer
    void place(const std::string &s)
    {
        given += (given.empty() ? "" : " ") + s;
    }
    // }2-4 h1: the places and the handlers that end, !: a handler can stand between them
    void endplaces(const struct scope *s)
    {
        struct endplaces e;

        if (!errscope_endplaces(s, &e))
            return;
        place("}" + std::to_string(e.first) + "-" + std::to_string(e.end) +
              (e.handler != ERRSCOPE_NONE ? "h" + std::to_string(e.handler) : "") + (e.between ? "!" : ""));
    }
    struct spot *labelat(const std::string &l)
    {
        auto i = labels.find(l);
        return i != labels.end() ? &i->second : nullptr;
    }
    void unpop()                            // its Pops end with a jump (forblockend)
    {
        for (auto &s : open)
            s.popped = 0;
        errscope_jump();
    }
    void removal(const std::string &w, uint16_t d)
    {
        note(w, d);
        if (tests && d && !errscope_expects(d))
            found += "t";
    }
    std::list<struct scope>::iterator innermost(uint8_t kind)
    {
        auto s = open.begin();
        while (s != open.end() && s->kind != kind)
            ++s;
        return s;
    }

    bool pass(const std::string &source)
    {
        std::istringstream in(source);
        std::string w;

        open.clear();
        incase.clear();
        labels.clear();
        refs.clear();
        found.clear();
        given.clear();
        depths.clear();
        errscope_passstart();
        uint16_t proc = 0, procs = 0;
        while (in >> w) {
            uint8_t kind = kindof(w);

            errscope_statement();
            if (w == "SetErr") {
                errscope_seterr();
                note(errscope_counts() ? "S" : "s", errscope_depth() * 100 + errscope_keep());
                // H1/3: its place, the first one behind the Defers of its block
                uint16_t behind = 0, h = errscope_handlerplace(&behind);
                if (errscope_counts())
                    place((errscope_bygosub() ? "@H" : "H") + std::to_string(h) + "/" + std::to_string(behind));
            } else if (w == "Defer") {
                errscope_defer(proc);
                note("D", errscope_depth() * 100 + errscope_keep());
                // D1, or D?1-3: the first free one of 1 and 2
                if (errscope_defers()) {
                    struct deferplace p;
                    errscope_deferplace(&p);
                    place((errscope_bygosub() ? "@D" : "D") +
                          (p.search ? "?" + std::to_string(p.first) + "-" + std::to_string(p.end)
                                    : std::to_string(p.place)));
                }
            } else if (w == "Proc") {
                proc = ++procs;
                errscope_proc(proc);
                place("P" + std::to_string(errscope_places(proc)));
            } else if (w == "EndProc") {
                proc = 0;
                errscope_endproc();
            } else if (w == "SetInt") {
                errscope_setint();
            } else if (w == "EndSetInt") {
                errscope_endsetint();
            } else if (w == "Gosub") {
                errscope_gosub();
            } else if (w == "?") {
                errscope_callable();
            } else if (w == "End") {
                unpop();
            } else if (w == "tests?") {
                note("t", errscope_tests(proc));
            } else if (w == "ClrErr") {
                note("c", errscope_clrerr());
                uint16_t h = errscope_handlerplace(nullptr);
                if (h != ERRSCOPE_NONE)
                    place("c" + std::to_string(h));
            } else if (w == "EndSetErr") {
                if (errscope_open_inside())
                    note("inside", errscope_depth());
                errscope_endseterr();
            } else if (w == "Else" || w == "Case") {
                auto s = innermost(w == "Else" ? SCOPE_IF : SCOPE_SELECT);
                removal(w, errscope_removal(&*s));
                endplaces(&*s);
                errscope_branch(&*s);
                incase.insert(&*s);
            } else if (w == "bygosub?") {
                place(errscope_bygosub() ? "@1" : "@0");
            } else if (w == "own?") {
                note("own", errscope_own(&open.front()));
            } else if (w == "PopGosub") {
                place(errscope_waits() ? "r1" : "r0");
                errscope_popgosub();
            } else if (w == "Return") {
                if (errscope_returns())
                    note("r", 1);
                place(errscope_waits() ? "r1" : "r0");
                unpop();
            } else if (w.rfind("Pop", 0) == 0) {
                auto s = open.begin();
                while (s != open.end() && (s->kind != kind || s->popped))
                    ++s;
                removal(w, errscope_popremoval(&*s));
                s->popped = 1;
            } else if (kind && (w[0] == 'E' || w == "Next" || w == "Wend" || w == "Until")) {
                auto s = innermost(kind);
                removal(w, errscope_removal(&*s));
                endplaces(&*s);
                errscope_close(&*s);
                open.erase(s);
            } else if (kind) {
                open.push_front({});
                incase.erase(&open.front());
                errscope_open(&open.front(), kind);
            } else if (w[0] == ':') {
                struct spot *l = &labels[w.substr(1)];
                errscope_label(l);
                if (errscope_judged())
                    for (const auto &r : refs)
                        if (r.label == w.substr(1) && errscope_forward(&r.g, l) && errscope.pass == ERRSCOPE_FIRST)
                            lefts++;
            } else if (w[0] == '>') {
                struct errjump g;
                uint8_t left;
                // the outermost block it leaves, if something ends with it
                uint16_t d = errscope_goto(labelat(w.substr(1)), &g, &left), n = errscope_depth();
                depths += std::to_string(d);
                lefts += left && errscope.pass == ERRSCOPE_FIRST;
                const struct scope *s = errscope.open;
                for (; d && n > d; n--)
                    s = s->outer;
                removal(">", d ? errscope_removal(s) : 0);
                unpop();
                if (!labelat(w.substr(1)))
                    refs.push_back({ w.substr(1), g });
            } else if (w[0] == '*') {
                std::istringstream to(w.substr(1));
                std::string l;
                while (std::getline(to, l, ',')) {
                    struct errjump g;
                    errscope_ongoto(labelat(l), &g);
                    if (!labelat(l))
                        refs.push_back({ l, g });
                }
            }
        }
        return errscope_passend();
    }

    // a compile: the notes of its last pass, with a letter in front: 1 one
    // pass, 2 two, t with the tests of design D3
    std::string compile(const std::string &source)
    {
        std::string how = "1";

        errscope_start();
        if (!pass(source))
            return "differs";
        if (errscope.again) {
            how = errscope.tests ? "t" : "2";
            if (!pass(source))
                return "differs";
        }
        return how + " " + found;
    }
};

std::string compile(const std::string &source, bool tests = false)
{
    reader r;

    r.tests = tests;
    std::string s = r.compile(source);

    errscope_stop();
    CHECK(blocksheld == 0);
    return s;
}

// The notes of the places in the last pass of a compile, then N of the main program
// and, if there are any, M: its handlers, S: the places of a block of the store and its
// handlers
std::string places(const std::string &source)
{
    reader r;

    CHECK(r.compile(source) != "differs");
    const struct errplaces &p = errscope.given;
    std::string s = r.given + (r.given.empty() ? "N" : " N") + std::to_string(p.places);
    if (p.handlers)
        s += " M" + std::to_string(p.handlers);
    if (p.storeplaces || p.storehandlers)
        s += " S" + std::to_string(p.storeplaces) + "," + std::to_string(p.storehandlers);
#ifdef BLITZ2_SIZECHECK
    CHECK(!errscopecheck.bad);
#endif
    errscope_stop();
    CHECK(blocksheld == 0);
    return s;
}

} // namespace

TEST_CASE("places: a Goto out of a block without an entry, in a loop with one and a label")
{
    // a Gosub to l runs through the Next into the next pass and to this Goto
    CHECK(places("For If bygosub? >o EndIf Defer :l Next :o Gosub") == "@1 @D0 }0-1 N1 S1,0");
    CHECK(places("For If bygosub? >o EndIf Defer Next :o Gosub") == "@0 D0 }0-1 N1");
    CHECK(places("For If bygosub? >o EndIf Defer :l Next :o") == "@0 D0 }0-1 N1");
}

TEST_CASE("the frame of a procedure")
{
    for (int pass = 0; pass < 2; pass++) {
        if (!pass)
            errscope_start();
        errscope_passstart();
        for (uint16_t proc = 1; proc <= 2; proc++) {
            errscope_proc(proc);
            errscope_statement();
            errscope_defer(proc);
            errscope_setframe(proc * 8);
            errscope_endproc();
        }
        CHECK(errscope_passend());
    }
    CHECK(errscope_frame(1) == 8);
    CHECK(errscope_frame(2) == 16);
    CHECK(errscope_places(2) == 1);
#ifdef BLITZ2_SIZECHECK
    CHECK(!errscopecheck.bad);
    // another frame in a later pass is found
    errscope_passstart();
    errscope_proc(1);
    errscope_statement();
    errscope_defer(1);
    errscope_setframe(12);
    errscope_endproc();
    errscope_passend();
    CHECK(errscopecheck.bad);
#endif
    errscope_stop();
    CHECK(blocksheld == 0);
}

TEST_CASE("which SetErr count")
{
    CHECK(compile("SetErr x EndSetErr") == "2 S0");
    CHECK(compile("SetErr :l EndSetErr") == "2 S0");
    CHECK(compile("SetErr >l EndSetErr :l") == "2 S0 >0");
    CHECK(compile("SetErr EndSetErr") == "1 s0");
    // an empty one beside one that counts
    CHECK(compile("If SetErr EndSetErr Else SetErr x EndSetErr EndIf") == "2 s100 Else0 S100 EndIf1");
    // a block as the only statement: it is in the handler, not around it
    CHECK(compile("While SetErr If x EndIf EndSetErr Wend") == "2 S100 EndIf0 Wend1");
}

TEST_CASE("a loop with a SetErr of its own")
{
    // up to the place, not further down
    CHECK(compile("For own? SetErr x EndSetErr own? Next") == "2 own0 S104 own1 Next1");
    // only in a block inside it
    CHECK(compile("While If SetErr x EndSetErr own? EndIf own? Wend") == "2 S200 own1 EndIf2 own0 Wend1");
    // each branch and each new loop begins without one
    CHECK(compile("If SetErr x EndSetErr Else own? EndIf Repeat own? Until") == "2 S100 Else1 own0 EndIf0 own0 Until0");
}

TEST_CASE("a program without a SetErr that counts has one pass and no memory")
{
    long made = blocksmade;

    CHECK(compile(":a While If >b EndIf Wend :b Select Case EndSelect >a") == "1 >0 EndIf0 Wend0 Case0 EndSelect0 >0");
    CHECK(compile("For SetErr EndSetErr PopFor >b Next :b") == "1 s104 PopFor0 >0 Next0");
    CHECK(compile("Proc :a If Return EndIf >a EndProc") == "1 EndIf0 >0");
    CHECK(blocksmade == made);
    // but a word for a Goto further down out of a For without Pop For: an entry can still come
    CHECK(compile("For If >b EndIf Next :b") == "1 >0 EndIf0 Next0");
    CHECK(blocksmade == made + 1);
}

TEST_CASE("the ends of blocks")
{
    // only the blocks around it, and each branch for itself
    CHECK(compile("While If x Else SetErr x EndSetErr EndIf If EndIf Wend Repeat Until") ==
          "2 Else0 S200 EndIf2 EndIf0 Wend1 Until0");
    CHECK(compile("Select SetErr x EndSetErr Case x Case SetErr x EndSetErr EndSelect") ==
          "2 S102 Case1 Case0 S100 EndSelect1");
    // behind the SetErr of its loop, in the source in front of it
    CHECK(compile("For If PopFor >o EndIf SetErr x EndSetErr Next :o") == "2 PopFor1 >1 EndIf0 S104 Next1");
    // several Pops from the inside out
    CHECK(compile("For For SetErr x EndSetErr If PopFor PopFor >o EndIf Next Next :o") ==
          "2 S208 PopFor2 PopFor1 >1 EndIf0 Next2 Next1");
    // blocks that do not nest: "For : If : Next : End If"
    CHECK(compile("For If SetErr x EndSetErr Next SetErr x EndSetErr EndIf") == "2 S204 Next1 S100 EndIf1");
}

TEST_CASE("a removal that expects no handler")
{
    const std::string s = " SetErr x EndSetErr ";

    // the block has a SetErr of its own, or only one inside it that has ended
    CHECK(compile("While" + s + "Wend", true) == "2 S100 Wend1");
    CHECK(compile("While If" + s + "EndIf Wend", true) == "2 S200 EndIf2 Wend1t");
    // one behind the place does not count, an empty one does
    CHECK(compile("While If x >o EndIf" + s + "Wend :o", true) == "2 >1t EndIf0 S100 Wend1");
    CHECK(compile("While SetErr EndSetErr If" + s + "EndIf Wend", true) == "2 s100 S200 EndIf2 Wend1");
    // each branch for itself
    CHECK(compile("If" + s + "Else If" + s + "EndIf EndIf", true) == "2 S100 Else1 S200 EndIf2 EndIf1t");
    // a Goto: any of the blocks it leaves; behind the Pop of the block none
    CHECK(compile("While If" + s + ">o EndIf Wend :o", true) == "2 S200 >1 EndIf2 Wend1t");
    CHECK(compile("While" + s + "If >o EndIf Wend :o", true) == "2 S100 >1 EndIf0 Wend1");
    CHECK(compile("For" + s + "PopFor >o Next :o", true) == "2 S104 PopFor1 >1t Next1");
    // blocks that do not nest
    CHECK(compile("For If" + s + "Next EndIf", true) == "2 S204 Next1 EndIf1");
}

TEST_CASE("the bytes on the stack")
{
    CHECK(compile("For For SetErr x EndSetErr PopFor SetErr x EndSetErr PopFor SetErr x EndSetErr") ==
          "2 S208 PopFor2 S204 PopFor1 S200");
    CHECK(compile("For Select If SetErr x EndSetErr") == "2 S306");
}

TEST_CASE("a Pop and a Goto behind a Pop Gosub")
{
    // S: a SetErr that counts, in each block
    const std::string s = " SetErr x EndSetErr ";

    // the records of the call have gone: no removal
    CHECK(compile("If" + s + "PopGosub PopIf >b EndIf :b") == "2 S100 PopIf0 >0 EndIf1");
    CHECK(compile("If" + s + "PopGosub If PopIf PopIf >b EndIf EndIf :b") == "2 S100 PopIf0 PopIf0 >0 EndIf0 EndIf1");
    // but of a block with something on the stack
    CHECK(compile("For" + s + "PopGosub PopFor >b Next :b") == "2 S104 PopFor1 >0 Next1");
    // a Goto without a Pop, one in a deeper block and one up; only up to the next jump
    CHECK(compile("If" + s + "PopGosub If >b EndIf >b >b EndIf :b") == "2 S100 >0 EndIf0 >0 >1 EndIf1");
    CHECK(compile(":s If" + s + "PopGosub >s >s EndIf") == "t S100 >0 >1 EndIf1");
    // up to a jump beside it, not to one in a deeper block
    CHECK(compile("If" + s + "PopGosub >b PopIf EndIf :b") == "2 S100 >0 PopIf1 EndIf1");
    CHECK(compile("If" + s + "PopGosub Return PopIf EndIf") == "2 S100 PopIf1 EndIf1");
    CHECK(compile("If" + s + "PopGosub If Return EndIf PopIf EndIf") == "2 S100 EndIf0 PopIf0 EndIf1");
    // up to a label, a SetErr, the end of its branch, the end of a handler
    CHECK(compile("If" + s + "PopGosub :l PopIf EndIf") == "2 S100 PopIf1 EndIf1");
    CHECK(compile("If PopGosub" + s + "PopIf EndIf") == "2 S100 PopIf1 EndIf1");
    CHECK(compile("While" + s + "If PopGosub EndIf PopWhile Wend") == "2 S100 EndIf0 PopWhile1 Wend1");
    CHECK(compile("While" + s + "If PopGosub Else PopWhile EndIf Wend") == "2 S100 Else0 PopWhile1 EndIf0 Wend1");
    CHECK(compile("If SetErr PopGosub EndSetErr PopIf EndIf") == "2 S100 PopIf1 EndIf1");
    // outside every block
    CHECK(compile("PopGosub If" + s + "Return EndIf Return If" + s + "PopIf EndIf") ==
          "2 S100 EndIf1 S100 PopIf1 EndIf1");
    // the next pass begins without
    CHECK(compile("If" + s + "PopIf EndIf PopGosub") == "2 S100 PopIf1 EndIf1");
}

TEST_CASE("a block that ends in a handler it began in front of")
{
    const char *const crossing[] = {
        "While SetErr x Wend EndSetErr",        "For SetErr x Next EndSetErr",
        "If SetErr x EndIf EndSetErr",          "If SetErr x Else EndIf EndSetErr",
        "Select SetErr x Case EndSetErr",       "While If SetErr If EndIf x Wend EndSetErr",
        "If Else SetErr x EndIf EndSetErr",     "While Wend Repeat SetErr Until EndSetErr",
    };
    const char *const fine[] = {
        "If SetErr x EndSetErr EndIf",          "SetErr If x Else x EndIf EndSetErr",
        "SetErr Select Case Case EndSelect EndSetErr", "While SetErr For If EndIf Next EndSetErr Wend",
        "While SetErr EndSetErr Wend SetErr While Wend EndSetErr",
    };
    reader r;

    for (const char *s : crossing) {
        CHECK_THROWS_AS(r.compile(s), crossed);
        errscope_stop();
        CHECK(blocksheld == 0);
        // the next compile starts without a handler
        CHECK(compile("If EndIf") == "1 EndIf0");
    }
    for (const char *s : fine)
        CHECK_NOTHROW(compile(s));
}

TEST_CASE("a block that is open at the End SetErr of its handler")
{
    CHECK(compile("SetErr While EndSetErr Wend") == "2 S0 inside1 Wend0");
    CHECK(compile("If SetErr While EndSetErr Wend EndIf") == "2 S100 inside2 Wend0 EndIf1");
    CHECK(compile("If SetErr If EndIf While Wend EndSetErr EndIf") == "2 S100 EndIf0 Wend0 EndIf1");
    // the second branch began in the handler, the If around it did not
    CHECK(compile("If If EndIf SetErr If Else EndSetErr EndIf EndIf") == "2 EndIf0 S100 Else0 inside2 EndIf0 EndIf1");
}

TEST_CASE("a ClrErr in a block without a SetErr")
{
    CHECK(compile("ClrErr While ClrErr Wend") == "1 c0 c1 Wend0");
    // the SetErr of its own block, not one inside it or around it
    CHECK(compile("While SetErr EndSetErr ClrErr If ClrErr EndIf ClrErr Wend") == "1 s100 c0 c1 EndIf0 c0 Wend0");
    CHECK(compile("While If SetErr EndSetErr EndIf ClrErr Wend") == "1 s200 EndIf0 c1 Wend0");
    // each branch for itself
    CHECK(compile("If SetErr EndSetErr Else ClrErr EndIf") == "1 s100 Else0 c1 EndIf0");
    CHECK(compile("Select SetErr EndSetErr Case ClrErr EndSelect") == "1 s102 Case0 c1 EndSelect0");
}

TEST_CASE("a Return behind the SetErr of its subroutine")
{
    CHECK(compile("SetErr x EndSetErr Return") == "2 S0 r1");
    CHECK(compile("SetErr x EndSetErr x Return") == "2 S0");
    CHECK(compile("SetErr x EndSetErr Return Return") == "2 S0 r1");
    CHECK(compile("SetErr x EndSetErr :l Return") == "2 S0");
    // in a block, and an empty SetErr
    CHECK(compile("If SetErr x EndSetErr Return EndIf Return") == "2 S100 EndIf1");
    CHECK(compile("SetErr x EndSetErr If Return EndIf") == "2 S0 EndIf0");
    CHECK(compile("SetErr EndSetErr Return") == "1 s0");
    CHECK(compile("Return") == "1 ");
}

TEST_CASE("a Goto down")
{
    CHECK(compile("While SetErr >o EndSetErr Wend :o") == "2 S100 >1 Wend1");
    CHECK(compile("While SetErr >i EndSetErr :i Wend") == "t S100 >0 Wend1");
    CHECK(compile("While Repeat SetErr >m EndSetErr If >m EndIf >i :i Until :m Wend") ==
          "t S200 >2 >2 EndIf0 >0 Until2 Wend1");
    // out of one branch into the next
    CHECK(compile("If SetErr >e EndSetErr Else :e EndIf") == "2 S100 >1 Else1 EndIf0");
    // a block without a SetErr, and one that gets it behind the Goto
    CHECK(compile("If >o EndIf While If >o EndIf SetErr x EndSetErr Wend :o") == "2 >0 EndIf0 >1 EndIf0 S100 Wend1");
    // into a block
    CHECK(compile("SetErr >i EndSetErr While :i Wend") == "2 S0 >0 Wend0");
}

TEST_CASE("a Goto up")
{
    CHECK(compile(":s While :i Repeat SetErr >s >i >r EndSetErr :r >r Until Wend") ==
          "t S200 >1 >2 >0 >0 Until2 Wend1");
    CHECK(compile("While :i If SetErr >i EndSetErr Else >i EndIf Wend") == "t S200 >2 Else2 >0 EndIf0 Wend1");
}

TEST_CASE("a Goto out of a For")
{
    // with or without Pop For the loop ends, and what is around it
    CHECK(compile("For SetErr >o EndSetErr Next :o") == "2 S104 >1 Next1");
    CHECK(compile("While For While SetErr >o EndSetErr Wend Next Wend :o") == "2 S304 >1 Wend3 Next2 Wend1");
    CHECK(compile("While For SetErr PopFor >o EndSetErr Next Wend :o") == "2 S204 PopFor2 >1 Next2 Wend1");
    CHECK(compile("For For SetErr PopFor >o EndSetErr Next Next :o") == "2 S208 PopFor2 >1 Next2 Next1");
}

TEST_CASE("a Goto out of a For without Pop For")
{
    // the compiler writes the missing one: errscope_goto's depth, also for a loop without an
    // entry in front of the first one, and where the first pass finds that it leaves one
    for (const char *source : { "While For If >o EndIf Next :m Wend :o Defer", ":o While For If >o EndIf Next :m Wend Defer",
                                "While For If >m EndIf Next :m Wend :o Defer" }) {
        reader r;
        bool inner = std::string(source).find(">m") != std::string::npos;
        CHECK(r.compile(source) != "differs");
        CHECK(r.depths == (inner ? "2" : "1"));
        CHECK(r.lefts == 1);
        errscope_stop();
    }
    // with a Pop For, in the loop, out of another block
    for (const char *source : { "For If PopFor >o EndIf Next :o Defer", "For If >m EndIf :m Next Defer",
                                "While If >o EndIf Wend :o Defer" }) {
        reader r;
        CHECK(r.compile(source) != "differs");
        CHECK(r.lefts == 0);
        errscope_stop();
    }
    CHECK(blocksheld == 0);
}

TEST_CASE("the programs with the tests in Return")
{
    CHECK(compile(":l SetErr x EndSetErr")[0] == 't');
    CHECK(compile("SetErr x EndSetErr :l")[0] == '2');
    CHECK(compile("SetErr x :l EndSetErr SetErr x EndSetErr")[0] == 't');
    // a label in a loop, behind the SetErr
    CHECK(compile("Repeat SetErr x EndSetErr :l Until")[0] == 't');
    CHECK(compile("Repeat SetErr :l EndSetErr Until")[0] == 't');
    CHECK(compile("While If SetErr x EndSetErr EndIf If :l EndIf Wend")[0] == 't');
    CHECK(compile("For SetErr x EndSetErr Next :l")[0] == '2');
    CHECK(compile("If SetErr x EndSetErr :l EndIf")[0] == '2');
    CHECK(compile("SetErr x EndSetErr For :l Next")[0] == '2');
    // an empty SetErr does not count
    CHECK(compile("SetErr x EndSetErr For SetErr EndSetErr :l Next")[0] == '2');
}

TEST_CASE("a Defer ends like a handler")
{
    // a second pass, and the depth and bytes of its place
    CHECK(compile("Defer") == "2 D0");
    CHECK(compile("For If Defer EndIf Next") == "2 D204 EndIf2 Next1");
    // each branch for itself, and the ends in front of it in the source
    CHECK(compile("If x Else Defer EndIf Select Defer Case Case Defer EndSelect") ==
          "2 Else0 D100 EndIf1 D102 Case1 Case0 D100 EndSelect1");
    CHECK(compile("While If PopWhile >o EndIf Defer Wend :o") == "2 PopWhile1 >1 EndIf0 D100 Wend1");
    // a Goto down and up, one out of a For without a Pop For
    CHECK(compile(":s While If Defer >o >s EndIf Wend :o") == "t D200 >1 >1 EndIf2 Wend1");
    CHECK(compile("For Defer >o Next :o") == "2 D104 >1 Next1");
    // directly in the body of its loop, or only in a block inside it
    CHECK(compile("While own? Defer own? If own? EndIf own? Wend") ==
          "2 own0 D100 own1 own0 EndIf0 own1 Wend1");
    CHECK(compile("While If Defer EndIf own? Wend", true) == "2 D200 EndIf2 own0 Wend1t");
    CHECK(compile("While Defer If >o EndIf Wend :o", true) == "2 D100 >1 EndIf0 Wend1");
    // behind a Pop Gosub it is one of the caller's, as a SetErr is
    CHECK(compile("If Defer PopGosub PopIf EndIf") == "2 D100 PopIf0 EndIf1");
    CHECK(compile("If PopGosub Defer PopIf EndIf") == "2 D100 PopIf1 EndIf1");
}

TEST_CASE("a Defer beside a SetErr")
{
    // in a handler: it belongs to the block of the SetErr, which counts by it
    CHECK(compile("If SetErr Defer EndSetErr EndIf") == "2 S100 D100 EndIf1");
    // an empty SetErr does not count because of it, a ClrErr and a Return
    // have the warnings of a program without it
    CHECK(compile("Defer SetErr EndSetErr") == "2 D0 s0");
    CHECK(compile("While Defer ClrErr Wend") == "2 D100 c1 Wend1");
    CHECK(compile("SetErr x EndSetErr Defer Return") == "2 S0 D0");
    CHECK(compile("Defer Return") == "2 D0");
}

TEST_CASE("the calls that can run a Defer")
{
    // in the main program: the Returns in front of it too
    CHECK(compile(":l tests? Return Defer tests?") == "t t1 D0 t1");
    CHECK(compile("Defer :l tests?") == "2 D0 t0");
    CHECK(compile("While Defer :l Wend tests?") == "t D100 Wend1 t1");
    CHECK(compile("While Defer Wend :l tests?") == "2 D100 Wend1 t0");
    // each procedure for itself, and the main program without them
    CHECK(compile(":m tests? Proc :l tests? Defer EndProc Proc :l tests? EndProc tests?") ==
          "2 t0 t1 D0 t0 t0");
    CHECK(compile("Proc Defer :l tests? EndProc Proc Defer tests? EndProc") == "2 D0 t0 D0 t0");
    CHECK(compile("Proc :l EndProc Proc Defer tests? EndProc") == "2 D0 t0");
    CHECK(compile("Proc Repeat Defer :l Until tests? EndProc tests?") == "2 D100 Until1 t1 t0");
    // a label of the main program is none of a procedure's and the other way round
    CHECK(compile(":m Proc Defer tests? EndProc") == "2 D0 t0");
    CHECK(compile("Proc :l EndProc Defer tests?") == "2 D0 t0");
    CHECK(compile(":m Proc EndProc Defer tests?") == "t D0 t1");
    // the SetErr of the main program gives a procedure none
    CHECK(compile(":m SetErr x EndSetErr Proc :l tests? EndProc tests?") == "t S0 t0 t1");
    // the Gotos of a procedure
    CHECK(compile("Proc If >o Defer EndIf :o EndProc") == "2 >1 D100 EndIf1");
}

// The notes of the places (reader::place): D1 a Defer with place 1, D?1-3 one that takes
// the first free one of 1 and 2, H0/2 a SetErr with its place and the first one behind the Defers of
// its block, @ in front of both: found by the stack pointer; }0-2h1! the end of a block with its
// places, its handlers and a handler between them; c0 a ClrErr that clears 0; r1, r0 a Return or Pop
// Gosub with and without a test; P2 a procedure with N; then N, M and S (places).  The numbers
// are those of the change's model (model/model.md).

TEST_CASE("places: blocks beside one another and inside one another")
{
    // the row "beside one another": they share, also branches and Cases
    CHECK(places("If Defer EndIf If Defer Defer EndIf") == "D0 }0-1 D0 D1 }0-2 N2");
    CHECK(places("If Defer Else Defer EndIf Select Defer Case Defer Case Defer EndSelect") ==
          "D0 }0-1 D0 }0-1 D0 }0-1 D0 }0-1 D0 }0-1 N1");
    // further in, further up: behind all Defers of the block around it, also those that follow
    CHECK(places("Defer While Defer If Defer EndIf Defer Wend Defer") == "D0 D2 D4 }4-5 D3 }2-4 D1 N5");
    // a block without an entry of its own; one without any has no end
    CHECK(places("While If Defer EndIf If EndIf Wend") == "D0 }0-1 N1");
    // the most that one of them needs
    CHECK(places("If Defer If Defer Defer EndIf EndIf If Defer EndIf") == "D0 D1 D2 }1-3 }0-1 D0 }0-1 N3");
}

TEST_CASE("places: a block left without its end")
{
    // an On..Goto: its own, and they run with the block around it
    CHECK(places("While For Defer *o Next :o If Defer EndIf Wend") == "D?0-1 }0-1 D1 }1-2 }0-1 N2");
    // a Goto ends what it leaves, a For too, with and without Pop For: shared
    CHECK(places("While For Defer >o Next :o If Defer EndIf Wend") == "D0 }0-1 D0 }0-1 N1");
    CHECK(places("For Defer PopFor >o Next :o If Defer EndIf") == "D0 }0-1 D0 }0-1 N1");
    CHECK(places("While Defer >o Wend :o If Defer EndIf") == "D0 }0-1 D0 }0-1 N1");
    // the blocks that the On..Goto leaves, not one it stays in
    CHECK(places("While While Defer For If Defer *o EndIf Next Wend :o If Defer EndIf Wend") ==
          "D?0-1 D?1-2 }1-2 }1-2 }0-2 D2 }2-3 }0-2 N3");
    // it stays in the For
    CHECK(places("For Defer If Defer *i EndIf :i Next") == "D0 D?1-2 }1-2 }0-2 N2");
    // in front of the Defers of its blocks, and up
    CHECK(places("For If *o EndIf Defer Next :o If Defer EndIf") == "D?0-1 }0-1 D1 }1-2 N2");
    CHECK(places(":s For Defer *s Next If Defer EndIf") == "D?0-1 }0-1 D1 }1-2 N2");
    CHECK(places(":s For Defer >s Next If Defer EndIf") == "D0 }0-1 D0 }0-1 N1");
    // two, one to a label in the loop around it, one out of both
    CHECK(places("While For Defer If *i EndIf *o Next :i If Defer EndIf Wend :o If Defer EndIf") ==
          "D?0-1 }0-1 D1 }1-2 }0-1 D2 }2-3 N3");
    // each branch for itself
    CHECK(places("For If Defer >o Else Defer EndIf Next :o") == "D0 }0-1 D0 }0-1 N1");
}

TEST_CASE("places: an On..Goto")
{
    // it leaves every block open, and ends nothing
    CHECK(places("If Defer *o,o EndIf :o If Defer EndIf") == "D?0-1 }0-1 D1 }1-2 N2");
    CHECK(places("While If Defer *i,o EndIf :i Wend :o If Defer EndIf") == "D?0-1 }0-1 }0-1 D1 }1-2 N2");
    CHECK(places(":s If Defer *s EndIf If Defer EndIf") == "D?0-1 }0-1 D1 }1-2 N2");
    // one that stays in the block
    CHECK(places("If Defer *i,i :i EndIf If Defer EndIf") == "D0 }0-1 D0 }0-1 N1");
    // it connects, and the text goes on behind it
    CHECK(places("End :a Defer *b,c Return :b Defer Return :c Defer Return") == "D0 r1 D1 r1 D2 r1 N3");
    CHECK(places("End :a Defer Return :b Defer *c Return :c Return") == "D0 r1 D0 r1 r1 N1");
}

TEST_CASE("places: subroutines")
{
    // a label directly behind a jump: another subroutine, whose Defers share
    for (const char *jump : { "Return", "End", ">o" })
        CHECK(places(std::string("End :a Defer Defer ") + jump + " :b Defer End :o End") ==
              std::string("D0 D1 ") + (jump[0] == 'R' ? "r1 " : "") + "D0 N2");
    // not behind another statement, and not a label or jump in a block
    CHECK(places("End :a Defer Return x :b Defer End") == "D0 r1 D1 N2");
    CHECK(places("End :a Defer If Return EndIf :b Defer End") == "D0 r1 D1 N2");
    CHECK(places("End :a Defer Return If :b EndIf Defer End") == "D0 r1 D1 N2");
    // two labels in a row are one
    CHECK(places("Defer End :a :b Defer End") == "D0 D0 N1");
    // connected by a Goto down or up (back over a Defer: the first free place), also in a block, and by way of a third one
    CHECK(places("End :a Defer >b :b Defer End") == "D0 D1 N2");
    CHECK(places("End :a Defer End :b Defer If >a EndIf End") == "D?0-2 D?0-2 N2");
    CHECK(places("End :a Defer >c :b Defer >c :c End :d Defer End") == "D0 D1 D0 N2");
    // two that are connected in front of the first entry of the source, with a third one
    CHECK(places("End :a >b :b Return :c Defer >a :d Defer Return") == "r1 D?0-1 D0 r1 N1");
    // the blocks lie behind the Defers of all subroutines
    CHECK(places("End :a If Defer EndIf End :b Defer Defer End") == "D2 }2-3 D0 D1 N3");
}

TEST_CASE("places: a label in a handler or a SetInt routine begins no subroutine")
{
    // the text behind it goes on in front of it
    CHECK(places("Defer SetErr End :l x EndSetErr Defer") == "D?0-2 H0/2 D?0-2 N2 M1");
    CHECK(places("Gosub End :u Defer SetErr Return :l x EndSetErr Return") == "@D?0-1 @H0/1 r1 r1 N1 M1 S1,1");
    CHECK(places("Defer SetInt >b :a End :b >a EndSetInt Defer") == "D0 D1 N2");
    // a jump in front of it and a label behind it: not directly
    CHECK(places("Defer End SetInt x EndSetInt :a Defer") == "D0 D1 N2");
    // behind both as everywhere
    CHECK(places("SetErr End :l x EndSetErr Defer End :a Defer") == "H0/1 D?0-1 D0 N1 M1");
}

TEST_CASE("places: a Pop Gosub")
{
    // outside every block no subroutine shares with another one
    CHECK(places("Defer End :a Defer Return :b PopGosub >c :c End") == "D?0-2 D?0-2 r1 r1 N2");
    // a block with a Gosub can be left: an inner one and the one around it, not one beside it
    CHECK(places("If Gosub If Defer Gosub EndIf EndIf If Defer EndIf :c End :b PopGosub >c") ==
          "D?0-1 }0-1 }0-1 D1 }1-2 r1 N2");
    CHECK(places("If Defer EndIf If Defer EndIf End :b PopGosub >c :c End") == "D0 }0-1 D0 }0-1 r1 N1");
    // its Goto connects, and leaves no block of its own subroutine
    CHECK(places("End :a For If Defer PopGosub >c EndIf Next Return :c If Defer EndIf Return :d Return") ==
          "D0 r1 }0-1 r1 D0 }0-1 r1 r0 N1");
    // each procedure and the main program for itself
    CHECK(places("Proc Defer End :a Defer PopGosub >c :c EndProc Defer End :b Defer End") ==
          "P2 D?0-2 D?0-2 r1 D0 D0 N1");
}

TEST_CASE("places: a Defer that takes the first free place")
{
    // a Goto back over a Defer of the same block
    CHECK(places("While :l Defer If >l EndIf Defer Wend") == "D?0-2 D?0-2 }0-2 N2");
    CHECK(places("While :l If Defer EndIf If >l EndIf Defer Wend") == "D1 }1-2 D0 }0-1 N2");
    // over none: in front of the label, or only down
    CHECK(places("While Defer :l If >l EndIf Wend") == "D0 }0-1 N1");
    CHECK(places("While If >l EndIf Defer :l Wend") == "D0 }0-1 N1");
    // the block of the SetErr, by a SetErr in front of it or behind it, not that of an empty one
    CHECK(places("If Defer SetErr x EndSetErr If Defer EndIf EndIf") == "D?0-1 H0/1 D1 }1-2 }0-1h0 N2 M1");
    CHECK(places("If Defer SetErr EndSetErr EndIf") == "D0 }0-1 N1");
    // in its handler too
    CHECK(places("If SetErr Defer EndSetErr Defer EndIf") == "H0/2 D?0-2 D?0-2 }0-2h0 N2 M1");
    // outside every block: for all connected subroutines, and not for others
    CHECK(places("End :a Defer >b :b Defer If >a EndIf End :c Defer End") == "D?0-2 D?0-2 D0 N2");
    CHECK(places("End :a SetErr x EndSetErr >b :b Defer End :c Defer End") == "H0/1 D?0-1 D0 N1 M1");
}

TEST_CASE("places: directly or by the stack pointer")
{
    // in front of the first label directly, behind it by the stack pointer
    CHECK(places("Defer If Defer EndIf Gosub :l Defer If Defer EndIf") == "D0 D2 }2-3 @D1 @D2 }2-3 N3 S3,0");
    CHECK(places("SetErr x EndSetErr Gosub :l SetErr x EndSetErr") == "H0/0 @H0/0 N0 M1 S0,1");
    // in a loop that contains a label, also further in and further down; an If is no loop
    CHECK(places("Gosub While Defer If Defer EndIf If :l EndIf Wend") == "@D0 @D1 }1-2 }0-1 N2 S2,0");
    CHECK(places("Gosub If Defer :l EndIf") == "D0 }0-1 N1");
    CHECK(places("Gosub While Defer Wend While :l Wend") == "D0 }0-1 N1");
    // without a Gosub, On..Gosub (the same word here), ?label or assembler all directly
    CHECK(places(":l Defer While :m Defer Wend") == "D0 D1 }1-2 N2");
    CHECK(places(":l Defer ?") == "@D0 N1 S1,0");
    // each procedure and the main program for itself, a label and a Gosub of another one do not count
    CHECK(places("Gosub :l Proc Defer Gosub EndProc Proc :m Defer EndProc Proc :n Defer Defer ? EndProc Defer") ==
          "P1 D0 P1 D0 P2 @D0 @D1 @D0 N1 S2,0");
    // the store: no body whose entries no Gosub can run
    CHECK(places("Defer Defer Defer Gosub End :l Return Proc Gosub :n Defer EndProc") == "D0 D1 D2 r0 P1 @D0 N3 S1,0");
}

TEST_CASE("places: a Return")
{
    // a Defer or SetErr in front of it, outside every block or in one around it
    CHECK(places("Return Defer Return") == "r0 D0 r1 N1");
    CHECK(places("SetErr x EndSetErr Return") == "H0/0 r1 N0 M1");
    CHECK(places("If Return Defer If Return EndIf EndIf If Return EndIf Return") == "r0 D0 r1 }0-1 r0 r0 N1");
    CHECK(places("If SetErr x EndSetErr Return EndIf") == "H0/0 r1 }0-0h0 N0 M1");
    CHECK(places("SetErr EndSetErr If Defer EndIf Return") == "D0 }0-1 r0 N1");
    // a Goto back over one
    CHECK(places("End :a If Return EndIf Defer If >a EndIf End") == "r1 D?0-1 N1");
    CHECK(places("While :l If Return EndIf Defer If >l EndIf Wend Return") == "r1 D?0-1 }0-1 r0 N1");
    // a block with an entry, also further in, that can be left without its end
    CHECK(places("Return For If Defer EndIf *o Next :o Return") == "r1 D0 }0-1 r1 N1");
    CHECK(places("Return For If EndIf *o Next :o If Defer EndIf Return") == "r0 D0 }0-1 r0 N1");
    CHECK(places("Return For If Defer EndIf >o Next :o Return") == "r0 D0 }0-1 r0 N1");
    // a Pop Gosub, if an entry is there at all
    CHECK(places("End :a Return PopGosub End :b Return If Defer EndIf") == "r1 r1 r0 D0 }0-1 N1");
    CHECK(places("End :a Return PopGosub End Proc Defer EndProc") == "r0 r0 P1 D0 N0");
    // all connected ones together, no other one
    CHECK(places("End :a Return :b Defer >a :c Return") == "r1 D?0-1 r0 N1");
    // behind it in the source and not connected
    CHECK(places("End :a Defer Return :b Return") == "D0 r1 r0 N1");
}

TEST_CASE("places: the handlers")
{
    // one for a block, its place by the nesting; the first place behind the Defers of its block
    CHECK(places("SetErr x EndSetErr If Defer SetErr x EndSetErr If SetErr x EndSetErr EndIf SetErr x EndSetErr EndIf") ==
          "H0/0 D?0-1 H1/1 H2/1 }1-1h2 H1/1 }0-1h1 N1 M3");
    // beside one another the same place; one of a block that has none
    CHECK(places("If SetErr x EndSetErr Else SetErr x EndSetErr EndIf While If SetErr x EndSetErr EndIf Wend") ==
          "H0/0 }0-0h0 H0/0 }0-0h0 H0/0 }0-0h0 N0 M1");
    // a ClrErr and an empty SetErr
    CHECK(places("ClrErr If ClrErr SetErr x EndSetErr SetErr EndSetErr EndIf ClrErr") == "c0 H0/0 }0-0h0 N0 M1");
    // that of a block left without its end goes with the block around it, and it can stand
    // between the Defers of the two
    CHECK(places("While Defer For SetErr x EndSetErr Defer *o Next :o Wend") == "D0 H0/2 D?1-2 }1-2h0 }0-2h0! N2 M1");
    CHECK(places("While SetErr x EndSetErr For Defer *o Next :o Wend") == "H0/0 D?0-1 }0-1 }0-1h0! N1 M1");
    CHECK(places("While Defer For SetErr x EndSetErr Defer >o Next :o Wend") == "D0 H0/2 D?1-2 }1-2h0 }0-1 N2 M1");
}

TEST_CASE("places: procedures in the text of the main program")
{
    // the main program goes on behind one as if it were not there
    CHECK(places("Defer Proc Defer Defer EndProc Defer") == "D0 P2 D0 D1 D1 N2");
    CHECK(places("Defer End Proc If Defer EndIf EndProc :a Defer") == "D0 P1 D0 }0-1 D0 N1");
    CHECK(places("Defer Proc End EndProc :a Defer") == "D0 P0 D1 N2");
    // subroutines of a procedure, and the blocks of several
    CHECK(places("Proc Gosub Defer If Defer EndIf End :a Defer Return EndProc If Defer EndIf Proc If Defer EndIf EndProc") ==
          "P2 D0 D1 }1-2 @D0 r1 D0 }0-1 P1 D0 }0-1 N1 S2,0");
}

TEST_CASE("places: memory")
{
    // jumps in a subroutine and blocks, an empty SetErr, and no entry
    long made = blocksmade;
    CHECK(compile("Gosub :a While >b Wend >b If >a EndIf *a,b SetErr EndSetErr :b ? Return :c x :d >c Return")[0] == '1');
    CHECK(blocksmade == made);
    // but the connection of two subroutines: an entry can still come
    CHECK(compile("Gosub End :a >b Return :b Return")[0] == '1');
    CHECK(blocksmade == made + 1);

    // a large source: blocks inside one another and beside one another, and subroutines
    std::string source, want, end;
    for (int i = 0; i < 300; i++) {
        source += "While Defer ";
        want += "D" + std::to_string(i + 2) + " ";
        end = "}" + std::to_string(i + 2) + "-" + std::to_string(i + 3) + " " + end;
    }
    want += end;
    for (int i = 0; i < 300; i++)
        source += "Wend ";
    for (int i = 0; i < 2000; i++) {
        source += "End :l" + std::to_string(i) + " Defer Defer If Defer EndIf Return ";
        want += "D0 D1 D2 }2-3 r1 ";
    }
    bool same = places(source) == want + "N302";
    CHECK(same);
}

TEST_CASE("places: more subroutines than regions")
{
    // the main program itself is the first region: the last label that gets one is REGION_MOST - 2
    std::string source, want;
    for (int i = 0; i < REGION_MOST + 1; i++) {
        source += "End :l" + std::to_string(i) + " Defer ";
        want += i < REGION_MOST - 1 ? "D0 " : i == REGION_MOST - 1 ? "D1 " : "D2 ";
    }
    bool same = places(source) == want + "N3";
    CHECK(same);

    // the last procedure has none: it can have a Defer in a block only
    std::string procs;
    for (int i = 0; i < REGION_MOST; i++)
        procs += "Proc EndProc ";
    CHECK(compile(procs + "Proc x End :a >a EndProc") == "1 >0");
    CHECK(places(procs + "Proc End :a If Defer EndIf EndProc").ends_with(" P1 D0 }0-1 N0"));
    reader r;
    CHECK_THROWS_AS(r.compile(procs + "Proc Defer EndProc"), nomem);
    errscope_stop();
    CHECK(blocksheld == 0);
}

TEST_CASE("places: more blocks with an entry than have a number")
{
    std::string source;
    for (int i = 0; i < 0xffff; i++)
        source += "If Defer EndIf ";
    CHECK(places(source).ends_with(" D0 }0-1 N1"));
    reader r;
    CHECK_THROWS_AS(r.compile(source + "If Defer EndIf"), nomem);
    errscope_stop();
    CHECK(blocksheld == 0);
}

#ifdef BLITZ2_SIZECHECK
TEST_CASE("places: passes that give out different ones")
{
    reader r;

    for (const char *s : { "If Defer EndIf", "x" }) {
        errscopecheck.placeskew = 1;    // a Gosub more behind the first pass
        CHECK(r.compile(s) != "differs");
        CHECK(errscopecheck.bad == (s[0] == 'I'));
        errscopecheck.placeskew = 0;
        errscope_stop();
        CHECK(r.compile(s) != "differs");
        CHECK(!errscopecheck.bad);
        errscope_stop();
    }
}
#endif

TEST_CASE("a large source")
{
    std::string source = ":s ", want = "t";

    for (int i = 0; i < 3000; i++) {
        std::string l = "l" + std::to_string(i);
        source += "While SetErr >" + l + " EndSetErr If >" + l + " EndIf Wend :" + l + " ";
        want += " S100 >1 >1 EndIf0 Wend1";
    }
    CHECK(compile(source) == want);
}

TEST_CASE("words by number")
{
    struct wordmap m = { nullptr };
    long held = blocksheld;

    for (uint32_t n = 0; n < 200000; n += 997)
        wordmap_or(&m, n, (uint16_t)(n | 1));
    bool same = true;
    for (uint32_t n = 0; n < 200000; n++)
        same = same && wordmap_get(&m, n) == (n % 997 ? 0 : (uint16_t)(n | 1));
    CHECK(same);
    // only the blocks that hold one
    CHECK(blocksheld - held == 200000 / 997 + 1);
    wordmap_or(&m, 997, 0x8000);
    CHECK(wordmap_get(&m, 997) == (uint16_t)(997 | 0x8000));
    wordmap_kill(&m);
    CHECK(blocksheld == held);
}

TEST_CASE("out of memory")
{
    const std::string source = "While SetErr >o EndSetErr Wend :o";
    reader r;

    // blocks, SetErrs, Gotos, and of the places those of blocks and of regions; the check
    // gives the last two out once more
    long needed = blocksmade;
    CHECK(compile(source) == "2 S100 >1 Wend1");
    needed = blocksmade - needed;
    CHECK(needed >= 5);
    for (long n = 0; n < needed; n++) {
        blocksleft = n;
        CHECK_THROWS_AS(r.compile(source), nomem);
        errscope_stop();
        CHECK(blocksheld == 0);
        CHECK(errscope.any == 0);
    }
    blocksleft = needed;
    CHECK(compile(source) == "2 S100 >1 Wend1");
    // the connection of two subroutines
    blocksleft = 0;
    CHECK_THROWS_AS(r.compile("End :a >b Return :b Return"), nomem);
    errscope_stop();
    CHECK(blocksheld == 0);
    blocksleft = -1;
}

TEST_CASE("passes that differ")
{
    const char *const sources[] = {
        "While SetErr x EndSetErr Wend If EndIf >o :o",             // a block more
        "While SetErr x EndSetErr Wend SetErr EndSetErr >o :o",     // a SetErr more
        "While SetErr x EndSetErr Wend >o >o :o",                   // a Goto more
        "While SetErr x EndSetErr Wend",                            // one less
        "While SetErr x EndSetErr Wend Defer >o :o",                // a Defer more
    };
    reader r;

    for (const char *s : sources) {
        errscope_start();
        CHECK(r.pass("While SetErr x EndSetErr Wend >o :o"));
        REQUIRE(errscope.again);
        CHECK(!r.pass(s));
        errscope_stop();
    }
    // without a SetErr that counts nothing depends on it
    errscope_start();
    CHECK(r.pass("While Wend"));
    CHECK(!errscope.again);
    CHECK(r.pass("While Wend >o :o"));
    errscope_stop();
}

TEST_CASE("a retry keeps the data of the first pass")
{
    const std::string source = "While SetErr >o EndSetErr Wend :o";
    reader r;

    errscope_start();
    for (int i = 0; i < 4; i++) {
        CHECK(r.pass(source));
        CHECK(errscope.again == (i == 0));
    }
    CHECK(r.found == "S100 >1 Wend1");
    errscope_stop();
}

TEST_CASE("outside a compile")
{
    // a line of direct mode: no depth, no bytes, nothing removed
    struct scope s = {}, t = {};

    errscope_stop();
    errscope.open = nullptr;
    errscope_open(&s, SCOPE_FOR);
    errscope_open(&t, SCOPE_IF);
    CHECK(errscope_depth() == 0);
    CHECK(errscope_keep() == 0);
    CHECK(errscope_removal(&t) == 0);
    struct spot l = {};
    struct errjump g;
    errscope_label(&l);
    uint8_t left;
    CHECK(errscope_goto(&l, &g, &left) == 0);
    CHECK(errscope_goto(nullptr, &g, &left) == 0);
    errscope_ongoto(nullptr, &g);
    errscope_gosub();
    errscope_popgosub();
    CHECK(!errscope_waits());
    CHECK(!errscope_bygosub());
    struct endplaces e;
    CHECK(!errscope_endplaces(&t, &e));
    CHECK(errscope_handlerplace(nullptr) == ERRSCOPE_NONE);
    CHECK(!errscope_counts());
    CHECK(!errscope_clrerr());
    CHECK(!errscope_tests(0));
    CHECK(!errscope_tests(1));
    CHECK(!errscope_defers());
    errscope_statement();
    CHECK(!errscope_returns());
    errscope_close(&t);
    errscope_close(&s);
    CHECK(errscope.open == nullptr);
}
