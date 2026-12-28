// test_exprread - the strings an expression reads in their own memory
// (programs/blitz2/src/exprtree.c: exprtree_strleaf, exprtree_direct,
// exprtree_canwrite, exprtree_pointer, exprtree_samevar; OpenSpec change
// string-direct-paths).  The hooks of the walk are a reader of Blitz
// expressions that makes the nodes and notes the facts as eval.c and
// parse.c do, without any code:
//   "text"          a literal
//   a$ rr\s$ *p\s$  a path: a name (* before it: a pointer variable),
//   a$(i,j) ll()\s$ an array's indexes or a List's current element, fields
//   rr\*n\s$        after \ (* before the name: a pointer field), the index
//   rr\t[i]\s$      of a field array in [ ]; it is a string if it ends in $
//   f{a,b}  L(a,b)  a call of a Function of the program, of a library
//                   function (a name in capital letters)
//   O_(a)           an OS call
//   L(@a$)          a parameter that takes a variable by its address
//   12              a number
//   + * =           operators, ( ) brackets, - a minus sign, ~ NOT
#include <cctype>
#include <cstdlib>
#include <map>
#include <stdexcept>
#include <string>
#include <snitch/snitch.hpp>
extern "C" {
#include "exprtree.h"
}

namespace {

const char *src;                    // the text not read yet
exprnode *elem;                     // eval.c's elemnode

exprnode *evaluation();
exprnode *path(std::string n, bool ptr);

[[noreturn]] void bad()
{
    throw std::runtime_error("syntax");
}

void expect(char c)
{
    if (*src++ != c)
        bad();
}

// the variables, by their name (a pointer's, an array's is another one)
exprnode *variable(const std::string &name)
{
    static std::map<std::string, exprnode> vars;

    return &vars[name];
}

// the offset of a field: 4 for each letter of the alphabet
unsigned short offset(const std::string &name)
{
    return static_cast<unsigned short>(4 * (name[0] - 'a' + 1));
}

std::string name()
{
    std::string s;

    while (std::isalpha(static_cast<unsigned char>(*src)) || *src == '_' || *src == '$')
        s += *src++;
    if (s.empty())
        bad();
    return s;
}

void parameters(char end)
{
    if (*src != end)
        for (;;) {
            if (*src == '@') {          // asmlibs.c handlevara
                src++;
                path(name(), false);
                exprtree_readfact(EXR_CANWRITE);
            } else if (*src == '#') {   // asmlibs.c handlearr: a whole array or List
                src++;
                name();
                expect('(');
                expect(')');
                exprtree_readfact(EXR_CANWRITE);
            } else
                evaluation();
            if (*src != ',')
                break;
            src++;
        }
    expect(end);
}

// parse.c varparse: the path that begins with the name n
exprnode *path(std::string n, bool ptr)
{
    unsigned outer = exprtree_readbegin(), facts = 0;
    unsigned short sum = 0;
    std::string base = (ptr ? "*" : "") + n;

    if (*src == '(') {
        base += "()";
        src++;
        parameters(')');
    }
    while (*src == '\\') {
        if (ptr)
            facts = EXR_PTR;
        src++;
        ptr = *src == '*';
        if (ptr)
            src++;
        n = name();
        sum = static_cast<unsigned short>(sum + offset(n));
        if (*src == '[') {
            src++;
            evaluation();
            expect(']');
        }
    }
    exprnode *v = exprtree_new(EXN_VAR);
    v->right = variable(base);
    v->prec = sum;
    if (n.back() == '$' && !ptr)
        facts |= EXR_STRING;
    v->reg = static_cast<unsigned char>(facts | exprtree_readend(outer));
    return v;
}

exprnode *leaf(unsigned op)
{
    exprnode *l = exprtree_new(EXN_LEAF);

    l->op = static_cast<unsigned short>(op);
    return elem = l;
}

// eval.c callnode, callcont
void call(unsigned kind, char end)
{
    exprnode *n = exprtree_new(EXN_CALL);

    n->op = static_cast<unsigned short>(kind);
    exprtree_readfact(kind != CLK_LIB ? EXR_CALL | EXR_CANWRITE : EXR_CALL);
    src++;
    parameters(end);
    leaf(0)->reg = EXR_CALL | EXR_CANWRITE;
}

void subexpression(unsigned kind)
{
    unsigned op;
    exprnode *last;

    exprtree_push(exprtree_new(kind), 0xffff, 1);
    if (exprtree_climb(nullptr, &op, &last))
        bad();
    exprtree_release(exprtree_top());
}

void element()
{
    char c = *src;

    elem = nullptr;
    if (c == '(') {
        src++;
        subexpression(EXN_BRACKET);
        expect(')');
    } else if (c == '-') {
        src++;
        element();
        elem = nullptr;
    } else if (c == '~') {
        src++;
        subexpression(EXN_NOT);
        elem = nullptr;
    } else if (c == '"') {
        exprnode *l = leaf(ELK_STRING);

        for (src++; *src != '"'; src++)
            l->aux++;
        src++;
    } else if (std::isdigit(static_cast<unsigned char>(c))) {
        while (std::isdigit(static_cast<unsigned char>(*src)))
            src++;
        leaf(ELK_CONST);
    } else {
        bool ptr = c == '*';

        if (ptr)
            src++;
        std::string n = name();
        if (*src == '{')
            call(CLK_PROC, '}');
        else if (std::isupper(static_cast<unsigned char>(n[0]))) {
            if (*src != '(')
                bad();
            call(n.back() == '_' ? CLK_OS : CLK_LIB, ')');
        } else {
            exprnode *v = path(n, ptr);

            v->kind = EXN_LEAF;
            v->op = ELK_VAR;
            elem = v;
        }
    }
}

// eval.c evalbuild
exprnode *evaluation()
{
    exprnode *e = exprtree_new(EXN_EVAL);

    e->reg = static_cast<unsigned char>(exprtree_readbegin());
    subexpression(EXN_EXPR);
    e->reg = static_cast<unsigned char>(exprtree_readend(e->reg));
    e->right = elem;
    return e;
}

} // namespace

extern "C" {

unsigned exprtree_operand(void *, exprnode *, unsigned *op)
{
    element();
    *op = static_cast<unsigned char>(*src);
    switch (*src) {
    case '=': src++; return 5;
    case '+': src++; return 10;
    case '*': src++; return 20;
    default: return 0;
    }
}

void exprtree_left(void *, exprnode *l, unsigned)
{
    l->left = elem;
}

void exprtree_done(void *, exprnode *l)
{
    elem = l->left;
}

void exprtree_pre(void *, exprnode *) {}
void exprtree_enter(void *, exprnode *) {}
void exprtree_emit(void *, exprnode *) {}
void exprtree_runact(expract *) {}

void exprtree_overflow(void)
{
    std::abort();
}

void exprtree_nomem(void)
{
    std::abort();
}

void *exprtree_getblock(void)
{
    return std::malloc(EXPRTREE_BLOCK);
}

void exprtree_freeblock(void *block)
{
    std::free(block);
}

} // extern "C"

namespace {

// the texts read into one unit; the nodes stay until the object goes
struct reader {
    struct exprunit outer;

    reader()
    {
        exprtree_reset();
        exprtree_begin(&outer);
    }
    ~reader()
    {
        exprtree_end(&outer);
        exprtree_reset();
    }
    reader(const reader &) = delete;
    reader &operator=(const reader &) = delete;

    const exprnode *eval(const std::string &text)
    {
        src = text.c_str();
        const exprnode *e = evaluation();
        if (*src)
            bad();
        return e;
    }
    // the left side of an assignment (tokens2.c dolet2)
    const exprnode *target(const std::string &text)
    {
        src = text.c_str();
        bool ptr = *src == '*';
        if (ptr)
            src++;
        std::string n = name();
        const exprnode *v = path(n, ptr);
        if (*src)
            bad();
        return v;
    }
};

// what the tree says of an expression, in letters: L a literal, P a path,
// - no such string; d read directly; f a call in it that can write a
// variable; p a pointer
std::string facts(const exprnode *n)
{
    const exprnode *l = exprtree_strleaf(n), *d = exprtree_direct(n);
    std::string s = !l ? "-" : l->op == ELK_STRING ? "L" : "P";

    if (d) {
        CHECK(d == l);
        s += 'd';
    }
    if (exprtree_canwrite(n))
        s += 'f';
    if (exprtree_pointer(n))
        s += 'p';
    return s;
}

std::string facts(const std::string &text)
{
    reader r;

    return facts(r.eval(text));
}

bool same(const std::string &target, const std::string &operand)
{
    reader r;
    const exprnode *t = r.target(target), *o = r.eval(operand);

    CHECK(exprtree_samevar(t, o) == exprtree_samevar(o, t));
    return exprtree_samevar(t, o);
}

} // namespace

TEST_CASE("exprread: the strings read without a call", "[exprread]")
{
    CHECK(facts("\"text\"") == "Ld");
    CHECK(facts("\"\"") == "Ld");
    CHECK(facts("a$") == "Pd");
    CHECK(facts("rr\\s$") == "Pd");
    CHECK(facts("rr\\q\\s$") == "Pd");
    CHECK(facts("a$(i)") == "Pd");
    CHECK(facts("a$(i,j+1)") == "Pd");
    CHECK(facts("v(i)\\s$") == "Pd");
    CHECK(facts("ll()\\s$") == "Pd");
    CHECK(facts("rr\\t$[i]") == "Pd");
    CHECK(facts("rr\\t[i]\\s$") == "Pd");
    // brackets around it make no difference
    CHECK(facts("(a$)") == "Pd");
    CHECK(facts("((\"text\"))") == "Ld");
}

TEST_CASE("exprread: the leaf of a literal and of a path", "[exprread]")
{
    reader r;
    const exprnode *l = exprtree_direct(r.eval("\"text\""));

    REQUIRE(l != nullptr);
    CHECK(l->op == ELK_STRING);
    CHECK(l->aux == 4u);
    l = exprtree_direct(r.eval("a$"));
    REQUIRE(l != nullptr);
    CHECK(l->kind == EXN_LEAF);
    CHECK(l->op == ELK_VAR);
    // the target of an assignment is its variable node
    const exprnode *t = r.target("rr\\s$");
    CHECK(t->kind == EXN_VAR);
    CHECK(exprtree_direct(t) == t);
    CHECK(facts(t) == "Pd");
    CHECK(facts(r.target("*p\\s$")) == "Pdp");
    CHECK(facts(r.target("a$(f{})")) == "Pf");
    CHECK(facts(r.target("n")) == "-p");
}

TEST_CASE("exprread: what is no string of its own", "[exprread]")
{
    CHECK(facts("a$+b$") == "-p");
    CHECK(facts("(a$+b$)") == "-p");
    CHECK(facts("a$=b$") == "-p");
    CHECK(facts("a$+b$+c$") == "-p");
    CHECK(facts("U$(a$)") == "-p");
    CHECK(facts("U$(\"x\")") == "-p");
    CHECK(facts("O_(1)") == "-fp");
    CHECK(facts("f${}") == "-fp");
    CHECK(facts("(f${})") == "-fp");
    CHECK(facts("12") == "-p");
    CHECK(facts("n") == "-p");
    CHECK(facts("rr\\n") == "-p");
    CHECK(facts("-n") == "-p");
    CHECK(facts("~n") == "-p");
    CHECK(facts("-(n)") == "-p");
    // a pointer to a string is not the string
    CHECK(facts("*p$") == "-p");
    CHECK(facts("rr\\*q$") == "-p");
}

TEST_CASE("exprread: a call in an index", "[exprread]")
{
    CHECK(facts("a$(f{})") == "Pf");
    CHECK(facts("a$(L(1))") == "P");
    CHECK(facts("a$(O_(1))") == "Pf");
    CHECK(facts("a$(L(@n))") == "Pf");
    CHECK(facts("a$(i,f{})") == "Pf");
    CHECK(facts("a$(f{},i)") == "Pf");
    CHECK(facts("a$(1+f{}*2)") == "Pf");
    CHECK(facts("a$(-f{})") == "Pf");
    CHECK(facts("a$(~f{})") == "Pf");
    CHECK(facts("a$((f{}))") == "Pf");
    CHECK(facts("v(f{})\\s$") == "Pf");
    CHECK(facts("rr\\t$[f{}]") == "Pf");
    CHECK(facts("rr\\t[f{}]\\s$") == "Pf");
    CHECK(facts("rr\\t[f{}]\\u[1]\\s$") == "Pf");
    // the index of an index
    CHECK(facts("a$(b(c(i)))") == "Pd");
    CHECK(facts("a$(b(f{}))") == "Pf");
    CHECK(facts("a$(b(c(1+L(2))))") == "P");
    CHECK(facts("a$(rr\\t[b(f{})])") == "Pf");
    // an operator is no call, whatever it is compiled into
    CHECK(facts("a$(q*r+1)") == "Pd");
    CHECK(facts("a$(b$=c$)") == "Pd");
}

TEST_CASE("exprread: a call that can write a variable, at any depth", "[exprread]")
{
    CHECK(facts("U$(f${})") == "-fp");
    CHECK(facts("U$(L(1,V$(f${})))") == "-fp");
    CHECK(facts("U$(a$(f{}))") == "-fp");
    CHECK(facts("O_(f{})") == "-fp");
    CHECK(facts("f${L(1)}") == "-fp");
    CHECK(facts("a$+f${}") == "-fp");
    CHECK(facts("f${}+a$") == "-fp");
    CHECK(facts("a$+b$+U$(f${})+c$") == "-fp");
    CHECK(facts("a$+(b$+f${})") == "-fp");
    CHECK(facts("U$(O_(1))") == "-fp");
    CHECK(facts("a$=U$(O_(a$))") == "-fp");
    CHECK(facts("a$+U$(b$)") == "-p");
    // FileRequest$("",p$,f$) and its value in another call
    CHECK(facts("R$(\"\",@p$,@f$)") == "-fp");
    CHECK(facts("U$(R$(\"\",@p$,@f$))") == "-fp");
    CHECK(facts("p$=R$(\"\",@p$,@f$)") == "-fp");
    CHECK(facts("U$(\"\",p$)") == "-p");
    // a whole array or List: StringSort(a$(),1), Str$(NextItem(ll()))
    CHECK(facts("S(#a$(),1)") == "-fp");
    CHECK(facts("U$(N(#ll()))") == "-fp");
    CHECK(facts("a$+U$(N(#ll()))") == "-fp");
    CHECK(facts("U$(a$(1))") == "-p");
}

TEST_CASE("exprread: each operand on its own", "[exprread]")
{
    reader r;
    const exprnode *e = r.eval("a$=f${}"), *n = e->right;

    // the expression's operator, its operands
    REQUIRE(n != nullptr);
    REQUIRE(n->kind == EXN_BINOP);
    CHECK(facts(e) == "-fp");
    CHECK(facts(n->left) == "Pd");
    CHECK(facts(n->right) == "-fp");
    n = r.eval("f${}=a$")->right;
    CHECK(facts(n->left) == "-fp");
    CHECK(facts(n->right) == "Pd");
    n = r.eval("p$=R$(\"\",@p$,@f$)")->right;
    CHECK(facts(n->left) == "Pd");
    CHECK(facts(n->right) == "-fp");
    n = r.eval("a$(f{})=\"x\"")->right;
    CHECK(facts(n->left) == "Pf");
    CHECK(facts(n->right) == "Ld");
    n = r.eval("*p\\s$+(rr\\s$)")->right;
    CHECK(facts(n->left) == "Pdp");
    CHECK(facts(n->right) == "Pd");
    // three parts: the left operand is the operator before
    n = r.eval("f${}+a$+b$")->right;
    REQUIRE(n->left->kind == EXN_RESULT);
    CHECK(facts(n->left) == "-fp");
    CHECK(facts(n->right) == "Pd");
    REQUIRE(n->left->left != nullptr);
    CHECK(n->left->left->kind == EXN_BINOP);
    CHECK(facts(n->left->left->right) == "Pd");
    // a call before the operand is not the operand's
    n = r.eval("L(1)+a$=b$")->right;
    CHECK(facts(n->right) == "Pd");
    // nor one of an evaluation before it
    r.eval("f{}");
    CHECK(facts(r.eval("a$")) == "Pd");
}

TEST_CASE("exprread: a pointer anywhere in the path", "[exprread]")
{
    CHECK(facts("*p\\s$") == "Pdp");
    CHECK(facts("*p\\q\\s$") == "Pdp");
    CHECK(facts("*p\\t[i]\\s$") == "Pdp");
    CHECK(facts("*p(i)\\s$") == "Pdp");
    CHECK(facts("rr\\*n\\s$") == "Pdp");
    CHECK(facts("rr\\q\\*n\\u\\s$") == "Pdp");
    CHECK(facts("rr\\*n[i]\\s$") == "Pdp");
    CHECK(facts("v(i)\\*n\\s$") == "Pdp");
    CHECK(facts("ll()\\*n\\s$") == "Pdp");
    CHECK(facts("*p(f{})\\s$") == "Pfp");
    // a pointer in an index is not the path's
    CHECK(facts("a$(*p\\n)") == "Pd");
    CHECK(facts("rr\\t[*p\\n]\\s$") == "Pd");
}

TEST_CASE("exprread: the same variable or field", "[exprread]")
{
    CHECK(same("a$", "a$"));
    CHECK(same("a$", "(a$)"));
    CHECK(!same("a$", "b$"));
    CHECK(!same("a$", "\"a$\""));
    CHECK(!same("a$", "a$(1)"));            // an array of the name
    CHECK(same("rr\\s$", "rr\\s$"));
    CHECK(!same("rr\\s$", "rr\\t$"));
    CHECK(!same("rr\\s$", "qq\\s$"));
    CHECK(!same("rr\\a\\s$", "rr\\b\\s$"));
    CHECK(same("rr\\a\\s$", "rr\\a\\s$"));
    // an index is not compared
    CHECK(same("rr\\t$[1]", "rr\\t$[2]"));
    CHECK(same("rr\\t$", "rr\\t$[i]"));
    CHECK(same("rr\\t[1]\\s$", "rr\\t[f{}]\\s$"));
    CHECK(!same("rr\\t[1]\\s$", "rr\\t[1]\\u$"));
    CHECK(same("a$(1)", "a$(2)"));
    CHECK(same("v(1)\\s$", "v(2)\\s$"));
    // a pointer variable is not what it points to
    CHECK(same("*p\\s$", "*p\\s$"));
    CHECK(!same("*p\\s$", "rr\\s$"));
    CHECK(!same("*p\\s$", "*q\\s$"));
    // in doubt the same: no leaf, or the sums of the offsets are equal
    // behind a pointer
    CHECK(same("a$", "b$+c$"));
    CHECK(same("a$", "f${}"));
    CHECK(same("*p\\*a\\d$", "*p\\*b\\c$"));
}

TEST_CASE("exprread: the nodes the questions are not meant for", "[exprread]")
{
    CHECK(exprtree_strleaf(nullptr) == nullptr);
    CHECK(exprtree_direct(nullptr) == nullptr);
    CHECK(exprtree_canwrite(nullptr));
    CHECK(exprtree_pointer(nullptr));
    CHECK(exprtree_samevar(nullptr, nullptr));

    reader r;
    for (unsigned kind : { EXN_EXPR, EXN_BRACKET, EXN_NOT, EXN_NEG, EXN_BINOP, EXN_STEP, EXN_CALL }) {
        const exprnode *n = exprtree_new(kind);

        CHECK(facts(n) == "-fp");
        CHECK(exprtree_samevar(n, n));
    }
    // the leaf of a call's value, and the other elements' leaves
    for (unsigned op : { ELK_CONST, ELK_PI, ELK_ADDROF, ELK_LABEL, ELK_USED, ELK_ADDR, ELK_ERRNUM }) {
        exprnode *l = exprtree_new(EXN_LEAF);

        l->op = static_cast<unsigned short>(op);
        l->reg = EXR_STRING;
        CHECK(exprtree_strleaf(l) == nullptr);
    }
    r.eval("f${}");
    CHECK(facts(elem) == "-fp");
}

TEST_CASE("exprread: a statement left by an error leaves no facts", "[exprread]")
{
    exprtree_reset();
    exprtree_readfact(EXR_CALL | EXR_CANWRITE);
    exprtree_reset();
    CHECK(exprtree_readbegin() == 0u);
    // the facts of a part are the enclosing part's as well
    exprtree_readfact(EXR_CALL);
    unsigned outer = exprtree_readbegin();
    exprtree_readfact(EXR_CANWRITE);
    CHECK(exprtree_readend(outer) == static_cast<unsigned>(EXR_CANWRITE));
    CHECK(exprtree_readend(0) == static_cast<unsigned>(EXR_CALL | EXR_CANWRITE));
    exprtree_reset();
}
