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
// main program and in procedures (change scope-cleanup, #1477), and no answer
// outside a compile.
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
// PopGosub, Return, :NAME (a label), >NAME (a Goto to it), x (any other statement).
struct reader {
    struct ref {
        std::string label;
        uint32_t number, blocks;
    };
    std::list<struct scope> open;           // the compiler's nodes
    std::map<std::string, uint32_t> labels; // the blocks at each
    std::vector<ref> refs;
    std::string found;                      // the notes of the last pass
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
        errscope_passstart();
        uint16_t proc = 0, procs = 0;
        while (in >> w) {
            uint8_t kind = kindof(w);

            errscope_statement();
            if (w == "SetErr") {
                errscope_seterr();
                note(errscope_counts() ? "S" : "s", errscope_depth() * 100 + errscope_keep());
            } else if (w == "Defer") {
                errscope_defer(proc);
                note("D", errscope_depth() * 100 + errscope_keep());
            } else if (w == "Proc") {
                proc = ++procs;
            } else if (w == "EndProc") {
                proc = 0;
            } else if (w == "tests?") {
                note("t", errscope_tests(proc));
            } else if (w == "ClrErr") {
                note("c", errscope_clrerr());
            } else if (w == "EndSetErr") {
                if (errscope_open_inside())
                    note("inside", errscope_depth());
                errscope_endseterr();
            } else if (w == "Else" || w == "Case") {
                auto s = innermost(w == "Else" ? SCOPE_IF : SCOPE_SELECT);
                removal(w, errscope_removal(&*s));
                errscope_branch(&*s);
                incase.insert(&*s);
            } else if (w == "own?") {
                note("own", errscope_own(&open.front()));
            } else if (w == "PopGosub") {
                errscope_popgosub();
            } else if (w == "Return") {
                if (errscope_returns())
                    note("r", 1);
                errscope_jump();
            } else if (w.rfind("Pop", 0) == 0) {
                auto s = open.begin();
                while (s != open.end() && (s->kind != kind || s->popped))
                    ++s;
                removal(w, errscope_popremoval(&*s));
                s->popped = 1;
            } else if (kind && (w[0] == 'E' || w == "Next" || w == "Wend" || w == "Until")) {
                auto s = innermost(kind);
                removal(w, errscope_removal(&*s));
                errscope_close(&*s);
                open.erase(s);
            } else if (kind) {
                open.push_front({});
                incase.erase(&open.front());
                errscope_open(&open.front(), kind);
            } else if (w[0] == ':') {
                errscope_label(proc);
                labels[w.substr(1)] = open.empty() ? 0 : errscope.blocks;
                if (errscope.pass == ERRSCOPE_FIRST)
                    for (const auto &r : refs)
                        if (r.label == w.substr(1))
                            errscope_forward(r.number, r.blocks);
            } else if (w[0] == '>') {
                auto l = labels.find(w.substr(1));
                removal(">", errscope_goto(l != labels.end(), l != labels.end() ? l->second : 0));
                // its Pops end with it (forblockend)
                for (auto &s : open)
                    s.popped = 0;
                errscope_jump();
                refs.push_back({ w.substr(1), errscope.gotos, errscope.blocks });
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

} // namespace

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

    CHECK(compile(":a For If >b EndIf Next :b Select Case EndSelect >a") == "1 >0 EndIf0 Next0 Case0 EndSelect0 >0");
    CHECK(compile("For SetErr EndSetErr >b Next :b") == "1 s104 >0 Next0");
    CHECK(compile("Proc :a If Return EndIf >a EndProc") == "1 EndIf0 >0");
    CHECK(blocksmade == made);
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
    // without Pop For the loop and what is around it count as not left
    CHECK(compile("For SetErr >o EndSetErr Next :o") == "2 S104 >0 Next1");
    CHECK(compile("While For While SetErr >o EndSetErr Wend Next Wend :o") == "2 S304 >3 Wend3 Next2 Wend1");
    CHECK(compile("While For SetErr PopFor >o EndSetErr Next Wend :o") == "2 S204 PopFor2 >1 Next2 Wend1");
    CHECK(compile("For For SetErr PopFor >o EndSetErr Next Next :o") == "2 S208 PopFor2 >2 Next2 Next1");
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
    CHECK(compile("For Defer >o Next :o") == "2 D104 >0 Next1");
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

    for (long n = 0; n < 3; n++) {
        blocksleft = n;
        CHECK_THROWS_AS(r.compile(source), nomem);
        errscope_stop();
        CHECK(blocksheld == 0);
        CHECK(errscope.any == 0);
    }
    blocksleft = 3;
    CHECK(compile(source) == "2 S100 >1 Wend1");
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
    CHECK(errscope_goto(1, 0) == 0);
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
