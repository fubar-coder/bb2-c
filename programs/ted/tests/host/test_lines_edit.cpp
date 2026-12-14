// test_lines_edit - line list operations of chunk 02 (ted.s 1041-1806):
// cursor up/down, insertline/deleteline/return, gotolined0 arithmetic,
// bloksave/blokload through the file hooks; the line break of Return and
// the joins of Del and Backspace (#1377), the mouse wheel (#1378) and the
// short jumps of gd03 (#1386), extensions.  tokenise = 0.
#include <csetjmp>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>
#include <snitch/snitch.hpp>
#include "lines_helpers.hpp"
#include "tempdir.hpp"
extern "C" {
#include "keymap.h"
#include "literal.h"
}

namespace {

// the environment, set up once per program (the core keeps its globals)
void env()
{
    static bool done;

    if (!done) {
        hostenv_init(nullptr, 20);
        done = true;
    }
    tokenise = 0;
    fontmul = 8;
    qualifier = 0;
}

} // namespace

TEST_CASE("cursor up and down", "[lines][cursor]")
{
    env();
    mklist(50, nullptr);
    place(0, 0, 0);
    cursdown();
    CHECK(cursy == 1);
    CHECK(curstop == 0);
    CHECK(std::string_view(chars(thisitem)) == "line1");

    // scrolling down at the margin: cursy + 1 + vscmarg >= edrows
    place(0, 13, 0);
    host_resetcalls();
    cursdown();
    CHECK(curstop == 1);
    CHECK(cursy == 13);
    CHECK(host_calls[HC_SCRUPALL] == 1);
    CHECK(std::string_view(chars(thisitem)) == "line14");

    // last line: beep
    place(30, 19, 0);
    host_resetcalls();
    cursdown();
    CHECK(host_calls[HC_BEEPEM] == 1);
    CHECK(cursy == 19);

    // up at the top margin with curstop != 0: scroll
    place(5, 6, 0);
    host_resetcalls();
    cursup();
    CHECK(curstop == 4);
    CHECK(cursy == 6);
    CHECK(host_calls[HC_SCRDOWNALL] == 1);
    place(5, 7, 0);
    cursup();
    CHECK(curstop == 5);
    CHECK(cursy == 6);
    place(0, 0, 0);
    host_resetcalls();
    cursup();
    CHECK(host_calls[HC_BEEPEM] == 1);

    // Shift: page down/up
    qualifier = 1;
    place(0, 3, 0);
    cursdown();
    CHECK(curstop + cursy == 23);
    place(25, 10, 0);
    cursdown();
    CHECK(curstop + cursy == 49);       // min(numlines - 1)
    place(0, 10, 0);
    cursup();
    CHECK(curstop + cursy == 0);
    place(20, 10, 0);
    cursup();
    CHECK(curstop + cursy == 10);
    qualifier = 0;
}

TEST_CASE("gotolined0, top, bottom", "[lines][cursor]")
{
    env();
    mklist(50, nullptr);
    place(0, 0, 5);
    host_resetcalls();
    CHECK(gotolined0(30) == thisitem);
    CHECK(curstop == 24);
    CHECK(cursy == 6);
    CHECK(cursx == 0);
    CHECK(std::string_view(chars(thisitem)) == "line30");
    CHECK(host_calls[HC_SHOWALL] == 1);
    CHECK(host_calls[HC_SHOWHPROP] == 1);
    gotolined0(45);
    CHECK(curstop == 30);
    CHECK(cursy == 15);
    host_resetcalls();
    gotolined02(44);                    // same curstop: no showall, no hprop
    CHECK(curstop == 30);
    CHECK(cursy == 14);
    CHECK(host_calls[HC_SHOWALL] == 0);
    CHECK(host_calls[HC_SHOWHPROP] == 0);
    gotolined0(3);
    CHECK(curstop == 0);
    CHECK(cursy == 3);
    top();
    CHECK(curstop + cursy == 0);
    CHECK(thisitem == firstitem);
    bottom();
    CHECK(curstop + cursy == 49);
    CHECK(thisitem == enditem);

    // fewer lines than rows
    mklist(5, nullptr);
    place(0, 0, 0);
    gotolined0(4);
    CHECK(curstop == 0);
    CHECK(cursy == 4);
}

TEST_CASE("insertline, deleteline, return", "[lines]")
{
    env();
    mklist(3, nullptr);
    place(0, 1, 0);
    insertline();
    CHECK(numlines == 4);
    CHECK(listok());
    CHECK(std::string_view(linetext(1)) == "");
    CHECK(thisitem == firstitem->nextitem);
    CHECK(allalt == (UWORD)-1);

    place(0, 0, 0);
    insertline();                       // before the first line
    CHECK(numlines == 5);
    CHECK(listok());
    CHECK(thisitem == firstitem);

    // deleteline: middle, last, only
    mklist(3, nullptr);
    place(0, 1, 0);
    deleteline();
    CHECK(numlines == 2);
    CHECK(listok());
    CHECK(std::string_view(chars(thisitem)) == "line2");
    place(0, 1, 0);
    deleteline();                       // freelast
    CHECK(numlines == 1);
    CHECK(listok());
    CHECK(thisitem == firstitem);
    CHECK(cursy == 0);
    place(0, 0, 0);
    deleteline();                       // freeonly
    CHECK(numlines == 1);
    CHECK(listok());
    CHECK(firstitem->chars[0] == 0);
    CHECK(firstitem == thisitem);
    CHECK(firstitem == enditem);

    // return behind the text: new line after a4, cursx = 0, cursoff reset
    // (with text from the cursor on it breaks the line, #1377, below)
    mklist(3, nullptr);
    place(0, 0, 7);
    cursoff = 4;
    host_resetcalls();
    return_();
    CHECK(numlines == 4);
    CHECK(listok());
    CHECK(std::string_view(linetext(1)) == "");
    CHECK(cursx == 0);
    CHECK(cursoff == 0);
    CHECK(host_calls[HC_REFRESH] == 1);
    CHECK(cursy == 1);
    CHECK(thisitem == firstitem->nextitem);
    mklist(3, nullptr);
    place(0, 2, 5);                     // behind the text (#1377)
    return_();
    CHECK(numlines == 4);
    CHECK(listok());
    CHECK(thisitem == enditem);

    // return at the bottom margin: curstop++, scrupall with edrows
    // temporarily cursy + 1, restored
    mklist(30, nullptr);
    place(0, 13, 6);
    host_resetcalls();
    return_();
    CHECK(curstop == 1);
    CHECK(cursy == 13);
    CHECK(edrows == 20);
    CHECK(host_calls[HC_SCRUPALL] == 1);
    CHECK(host_calls[HC_SCROLLDOWN] == 0);
}

// chmap row `row` holds text followed by spaces up to chcols
// as place, with every screen row drawn as TED shows it (showall)
static void placeall(UWORD top, UWORD y, UWORD x)
{
    place(top, y, x);
    showall();
    host_resetcalls();
}

static bool chrowis(UWORD row, const char *text)
{
    const UBYTE *r = chmap + static_cast<size_t>(row) * chcols;
    size_t n = std::strlen(text);

    if (std::memcmp(r, text, n) != 0)
        return false;
    for (size_t i = n; i < chcols; i++)
        if (r[i] != ' ')
            return false;
    return true;
}

// the character map after a scroll of the mouse wheel is the one a full
// redraw (showall) gives at the same place; the call counts are kept
static bool wheelmap_isfull()
{
    const size_t size = static_cast<size_t>(edrows) * chcols;
    std::vector<UBYTE> got(chmap, chmap + size);
    int calls[HC_COUNT];

    std::memcpy(calls, host_calls, sizeof calls);
    chmap_showall(nullptr);
    std::memcpy(host_calls, calls, sizeof calls);
    return std::memcmp(got.data(), chmap, size) == 0;
}

TEST_CASE("Return breaks the line at the cursor", "[lines][extension]")
{
    // #1377 (an extension of the port): plain Return with text from the
    // cursor on breaks the line there and moves the cursor to column 0 of
    // the new line; Shift+Return keeps the original's split
    static const char *const t[] = { "abcdef", "x", "y" };

    env();
    bboty = static_cast<UWORD>(-1);
    mklist(3, t);
    placeall(0, 0, 3);
    host_resetcalls();
    return_();
    CHECK(numlines == 4);
    CHECK(listok());
    CHECK(std::string_view(linetext(0)) == "abc");
    CHECK(std::string_view(linetext(1)) == "def");
    CHECK(std::string_view(linetext(2)) == "x");
    CHECK(thisitem == firstitem->nextitem);
    CHECK(cursy == 1);
    CHECK(cursx == 0);
    CHECK(curstop == 0);
    CHECK(allalt == (UWORD)-1);
    // drawn: the current row, the rows below one down, the new row
    CHECK(host_calls[HC_SHOWALL] == 0);
    CHECK(host_calls[HC_ERASEROW] == 1);
    CHECK(host_calls[HC_SCROLLDOWN] == 1);
    CHECK(host_calls[HC_SHOWTHISITEM] == 2);
    CHECK(chrowis(0, "abc"));
    CHECK(chrowis(1, "def"));
    CHECK(chrowis(2, "x"));

    // at column 0 the whole line moves down, an empty line stays above
    mklist(3, t);
    placeall(0, 0, 0);
    return_();
    CHECK(numlines == 4);
    CHECK(listok());
    CHECK(std::string_view(linetext(0)) == "");
    CHECK(std::string_view(linetext(1)) == "abcdef");
    CHECK(thisitem == firstitem->nextitem);
    CHECK(cursy == 1);
    CHECK(cursx == 0);

    // behind the text: the original's new empty line (no line break)
    mklist(3, t);
    placeall(0, 0, 6);
    host_resetcalls();
    return_();
    CHECK(std::string_view(linetext(0)) == "abcdef");
    CHECK(std::string_view(linetext(1)) == "");
    CHECK(host_calls[HC_ERASEROW] == 0);
    CHECK(cursy == 1);

    // horizontally scrolled: the column is cursoff + cursx; cursoff = 0
    mklist(3, t);
    placeall(0, 0, 1);
    cursoff = 2;
    host_resetcalls();
    return_();
    CHECK(std::string_view(linetext(0)) == "abc");
    CHECK(std::string_view(linetext(1)) == "def");
    CHECK(cursoff == 0);
    CHECK(cursx == 0);
    CHECK(host_calls[HC_REFRESH] == 1);

    // Shift+Return: the original's split, the cursor stays, showall
    mklist(3, t);
    placeall(0, 0, 3);
    qualifier = 1;
    host_resetcalls();
    return_();
    qualifier = 0;
    CHECK(std::string_view(linetext(0)) == "abc");
    CHECK(std::string_view(linetext(1)) == "def");
    CHECK(thisitem == firstitem);
    CHECK(cursy == 0);
    CHECK(cursx == 3);
    CHECK(host_calls[HC_SHOWALL] == 1);

    // at the bottom margin: curstop++, the rows above scroll up
    mklist(30, nullptr);
    placeall(0, 13, 2);
    host_resetcalls();
    return_();
    CHECK(numlines == 31);
    CHECK(listok());
    CHECK(std::string_view(linetext(13)) == "li");
    CHECK(std::string_view(linetext(14)) == "ne13");
    CHECK(curstop == 1);
    CHECK(cursy == 13);
    CHECK(edrows == 20);
    CHECK(host_calls[HC_SCRUPALL] == 1);
    CHECK(host_calls[HC_SCROLLDOWN] == 0);
    CHECK(host_calls[HC_SHOWALL] == 0);
    CHECK(chrowis(12, "li"));
    CHECK(chrowis(13, "ne13"));
    CHECK(std::string_view(chars(thisitem)) == "ne13");

    // a block below moves down by one line (split's block rules)
    mklist(3, t);
    placeall(0, 0, 3);
    btopy = 1;
    btopx = 0;
    bboty = 2;
    bbotx = 0;
    return_();
    CHECK(btopy == 2);
    CHECK(bboty == 3);
    bboty = static_cast<UWORD>(-1);

    // a new line that starts with a label tells the label column
    static const char *const l[] = { "ab.lab", "x" };
    mklist(2, l);
    placeall(0, 0, 2);
    mousealt = 0;
    return_();
    CHECK(std::string_view(linetext(1)) == ".lab");
    CHECK(mousealt != 0);
}

TEST_CASE("joindown: Del behind the text joins the next line", "[lines][extension]")
{
    // #1377 (an extension of the port): join as Amiga+J, the cursor to the
    // join column, the rows below scroll up instead of showall
    static const char *const t[] = { "abc", "def", "ghi" };

    env();
    bboty = static_cast<UWORD>(-1);
    mklist(3, t);
    placeall(0, 0, 5);
    host_resetcalls();
    joindown();
    CHECK(numlines == 2);
    CHECK(listok());
    CHECK(std::string_view(linetext(0)) == "abcdef");
    CHECK(std::string_view(linetext(1)) == "ghi");
    CHECK(thisitem == firstitem);
    CHECK(cursy == 0);
    CHECK(cursx == 3);
    CHECK(host_calls[HC_SHOWALL] == 0);
    CHECK(host_calls[HC_BEEPEM] == 0);
    CHECK(host_calls[HC_SCROLLUP] == 1);
    CHECK(host_calls[HC_SHOWBOTITEM] == 1);
    CHECK(chrowis(0, "abcdef"));
    CHECK(chrowis(1, "ghi"));
    CHECK(chrowis(2, ""));

    // an empty line: the lines below move up, the cursor stays
    static const char *const e[] = { "", "def", "ghi" };
    mklist(3, e);
    placeall(0, 0, 0);
    joindown();
    CHECK(numlines == 2);
    CHECK(std::string_view(linetext(0)) == "def");
    CHECK(cursx == 0);

    // the last line: nothing, no beep
    mklist(3, t);
    placeall(0, 2, 3);
    host_resetcalls();
    joindown();
    CHECK(numlines == 3);
    CHECK(host_calls[HC_BEEPEM] == 0);

    // too long together: refused with the beep, nothing changes (#1005)
    std::string a(100, 'a'), b(40, 'b');
    const char *const lng[] = { a.c_str(), b.c_str() };
    mklist(2, lng);
    placeall(0, 0, 100);
    host_resetcalls();
    joindown();
    CHECK(host_calls[HC_BEEPEM] == 1);
    CHECK(numlines == 2);
    CHECK(std::string_view(linetext(0)) == a);
    CHECK(std::string_view(linetext(1)) == b);
    CHECK(cursx == 100);

    // on the last screen row: no row below to scroll
    mklist(30, nullptr);
    placeall(0, 19, 6);
    host_resetcalls();
    joindown();
    CHECK(std::string_view(linetext(19)) == "line19line20");
    CHECK(host_calls[HC_SCROLLUP] == 0);
    CHECK(chrowis(19, "line19line20"));

    // the block of the next line moves to the join column
    mklist(3, t);
    placeall(0, 0, 3);
    btopy = 1;
    btopx = 0;
    bboty = 1;
    bbotx = 2;
    joindown();
    CHECK(btopy == 0);
    CHECK(bboty == 0);
    CHECK(btopx == 3);
    CHECK(bbotx == 5);
    bboty = static_cast<UWORD>(-1);
}

TEST_CASE("joinup: Backspace at column 0 joins to the previous line", "[lines][extension]")
{
    // #1377 (an extension of the port): the cursor goes up (cursupok),
    // join as Amiga+J, the cursor to the join column
    static const char *const t[] = { "abc", "def", "ghi" };

    env();
    bboty = static_cast<UWORD>(-1);
    mklist(3, t);
    placeall(0, 1, 0);
    host_resetcalls();
    joinup();
    CHECK(numlines == 2);
    CHECK(listok());
    CHECK(std::string_view(linetext(0)) == "abcdef");
    CHECK(std::string_view(linetext(1)) == "ghi");
    CHECK(thisitem == firstitem);
    CHECK(cursy == 0);
    CHECK(cursx == 3);
    CHECK(host_calls[HC_SHOWALL] == 0);
    CHECK(chrowis(0, "abcdef"));
    CHECK(chrowis(1, "ghi"));

    // the first line: nothing
    mklist(3, t);
    placeall(0, 0, 0);
    host_resetcalls();
    joinup();
    CHECK(numlines == 3);
    CHECK(host_calls[HC_BEEPEM] == 0);
    CHECK(thisitem == firstitem);

    // at the top margin with curstop != 0: the screen scrolls down first
    mklist(30, nullptr);
    placeall(5, 6, 0);
    host_resetcalls();
    joinup();
    CHECK(curstop == 4);
    CHECK(cursy == 6);
    CHECK(host_calls[HC_SCRDOWNALL] == 1);
    CHECK(std::string_view(chars(thisitem)) == "line10line11");
    CHECK(cursx == 6);
    CHECK(numlines == 29);
    CHECK(listok());

    // too long: refused with the beep, the cursor back on the line
    std::string a(100, 'a'), b(40, 'b');
    const char *const lng[] = { a.c_str(), b.c_str() };
    mklist(2, lng);
    placeall(0, 1, 0);
    host_resetcalls();
    joinup();
    CHECK(host_calls[HC_BEEPEM] == 1);
    CHECK(numlines == 2);
    CHECK(std::string_view(linetext(0)) == a);
    CHECK(std::string_view(linetext(1)) == b);
    CHECK(thisitem == enditem);
    CHECK(cursy == 1);
    CHECK(cursx == 0);
}

TEST_CASE("deleteline on the only line keeps it when its replacement fails", "[lines]")
{
    // #1006: freeonly allocates the new empty line before it frees the
    // only line; without memory outmem reports it and the line stays
    static const char *const one[] = { "abc" };
    std::jmp_buf jb;
    struct item *old;
    long live;

    env();
    mklist(1, one);
    place(0, 0, 0);
    old = firstitem;
    live = host_live;
    host_resetcalls();
    host_allocfail = 1;
    host_outmem = &jb;
    if (!setjmp(jb))
        deleteline();
    host_outmem = nullptr;
    host_allocfail = 0;
    CHECK(host_calls[HC_OUTMEM] == 1);
    CHECK(host_hazards == 0);
    CHECK(firstitem == old);
    CHECK(thisitem == old);
    CHECK(enditem == old);
    CHECK(numlines == 1);
    CHECK(host_live == live);
    CHECK(std::string_view(chars(firstitem)) == "abc");

    // with memory: the line is replaced by an empty one, nothing leaks
    host_resetcalls();
    deleteline();
    CHECK(host_calls[HC_OUTMEM] == 0);
    CHECK(host_hazards == 0);
    CHECK(numlines == 1);
    CHECK(listok());
    CHECK(firstitem->chars[0] == 0);
    CHECK(host_live == live);
}

TEST_CASE("bloksave and blokload through the file hooks", "[lines][blocks][files]")
{
    static const char *const t[] = { "abcdef", "ghij", "klm" };
    tempdir dir;

    env();
    REQUIRE(!dir.path.empty());
    std::string path = dir.path + "/test_lines_edit.blk";
    host_bname = reinterpret_cast<UBYTE *>(path.data());

    mklist(3, t);
    place(0, 0, 0);
    btopx = 1;
    btopy = 0;
    bbotx = 2;
    bboty = 1;
    bloksave();
    long len = 0;
    UBYTE *b = host_readfile(path.c_str(), &len);
    REQUIRE(b != nullptr);
    CHECK(len == 9);
    CHECK(std::memcmp(b, "bcdef\nghi", 9) == 0);
    std::free(b);
    CHECK(filehand == 0);

    // blokload "bcdef\nghi" (last line without LF) at line 2, column 1
    mklist(3, t);
    place(0, 2, 1);
    bboty = 1;
    blokload();
    CHECK(numlines == 4);
    CHECK(listok());
    CHECK(std::string_view(linetext(2)) == "kbcdef");
    CHECK(std::string_view(linetext(3)) == "ghilm");
    CHECK(bboty == (UWORD)-1);

    // a file ending with LF: an extra line for the rest
    FILE *f = std::fopen(path.c_str(), "wb");
    REQUIRE(f != nullptr);
    std::fputs("XX\nYY\n", f);
    std::fclose(f);
    mklist(3, t);
    place(0, 0, 2);
    blokload();
    CHECK(numlines == 5);
    CHECK(listok());
    CHECK(std::string_view(linetext(0)) == "abXX");
    CHECK(std::string_view(linetext(1)) == "YY");
    CHECK(std::string_view(linetext(2)) == "cdef");
    CHECK(std::string_view(linetext(3)) == "ghij");

    // bytes >= $80 are characters, not the block end (#362: getbchar2
    // returned them negative without tokenising): a token pair's bytes
    // shown raw, and a literal character (the pair $90 cc, written as
    // its byte; the umlaut code 27 as Latin-1: a text save)
    static const char *const t2[] = { "x", "a$=\"Gr\x1b\x90\xdf" "e\"\x8a\x41", "b" };
    mklist(3, t2);
    place(0, 0, 0);
    btopx = 0;
    btopy = 0;
    bbotx = static_cast<WORD>(chcols - 1);
    bboty = 1;
    bloksave();
    b = host_readfile(path.c_str(), &len);
    REQUIRE(b != nullptr);
    CHECK(std::string_view(reinterpret_cast<const char *>(b), static_cast<size_t>(len))
          == "x\na$=\"Gr\xf6\xdf" "e\"\x8a\x41\n");
    std::free(b);

    // the middle lines of a block are written as text (#354: the
    // original detokenised them also without tokenise, a Latin-1
    // character and the next byte became a token name; spec
    // editor/literal-characters: the umlaut code as Latin-1, a literal
    // character as its byte)
    static const char *const t3[] = { "a", "; Gr\x1b\x90\xdf" "e", "b", "c" };
    mklist(4, t3);
    place(0, 0, 0);
    btopx = 0;
    btopy = 0;
    bbotx = static_cast<WORD>(chcols - 1);
    bboty = 2;
    host_resetcalls();
    bloksave();
    CHECK(host_hazards == 0);
    b = host_readfile(path.c_str(), &len);
    REQUIRE(b != nullptr);
    CHECK(std::string_view(reinterpret_cast<const char *>(b), static_cast<size_t>(len))
          == "a\n; Gr\xf6\xdf" "e\nb\n");
    std::free(b);

    // cancelled requester
    host_bname = nullptr;
    host_resetcalls();
    bboty = 0;
    bloksave();
    CHECK(host_calls[HC_GETBNAME] == 1);
    CHECK(host_calls[HC_ERROR] == 0);
    std::remove(path.c_str());
}

TEST_CASE("the mouse wheel scrolls the text", "[lines][extension]")
{
    // #1378 (an extension of the port): the NewMouse raw keys $7A/$7B are
    // the events EV_WHEELUP/EV_WHEELDOWN (jumptable codes $FB/$FA);
    // wheeldown/wheelup scroll three lines per notch as far as there is
    // text beyond the screen, the cursor keeps its row and column; one
    // scroll by the lines (scrupn/scrdownn) and the new rows drawn
    // (showbotitems/showtopitems), the character map as a full redraw
    // shows the text there
    CHECK(wheelevent(0x7A) == EV_WHEELUP);
    CHECK(wheelevent(0x7B) == EV_WHEELDOWN);
    CHECK(wheelevent(0x4C) == 0);
    CHECK(wheelevent(0xFA) == 0);               // the key-up code
    CHECK(static_cast<UBYTE>(EV_WHEELUP) == 0xFB);
    CHECK(static_cast<UBYTE>(EV_WHEELDOWN) == 0xFA);

    env();
    bboty = static_cast<UWORD>(-1);
    mklist(30, nullptr);
    placeall(0, 4, 2);
    wheeldown();
    CHECK(curstop == 3);
    CHECK(cursy == 4);
    CHECK(cursx == 2);
    CHECK(std::string_view(chars(thisitem)) == "line7");
    CHECK(host_calls[HC_SCRUPN] == 1);
    CHECK(host_calls[HC_SHOWBOTITEMS] == 1);
    CHECK(host_calls[HC_SCRUPALL] + host_calls[HC_SHOWBOTITEM] == 0);
    CHECK(host_calls[HC_SHOWALL] == 0);
    CHECK(chrowis(0, "line3"));
    CHECK(chrowis(19, "line22"));
    CHECK(wheelmap_isfull());
    // near the end: only as far as the last line reaches the bottom row
    placeall(9, 4, 0);
    wheeldown();
    CHECK(curstop == 10);
    CHECK(std::string_view(chars(thisitem)) == "line14");
    CHECK(host_calls[HC_SCRUPN] == 1);
    CHECK(wheelmap_isfull());
    placeall(10, 4, 0);
    wheeldown();
    CHECK(curstop == 10);
    CHECK(host_calls[HC_SCRUPN] == 0);

    // up
    placeall(5, 4, 1);
    wheelup();
    CHECK(curstop == 2);
    CHECK(cursy == 4);
    CHECK(cursx == 1);
    CHECK(std::string_view(chars(thisitem)) == "line6");
    CHECK(host_calls[HC_SCRDOWNN] == 1);
    CHECK(host_calls[HC_SHOWTOPITEMS] == 1);
    CHECK(host_calls[HC_SCRDOWNALL] + host_calls[HC_SHOWTOPITEM] == 0);
    CHECK(chrowis(0, "line2"));
    CHECK(wheelmap_isfull());
    placeall(1, 4, 0);
    wheelup();
    CHECK(curstop == 0);
    CHECK(host_calls[HC_SCRDOWNN] == 1);
    CHECK(wheelmap_isfull());
    placeall(0, 4, 0);
    wheelup();
    CHECK(curstop == 0);
    CHECK(host_calls[HC_SCRDOWNN] == 0);

    // the cursor on the first or the last row: the new rows on its side
    placeall(5, 0, 0);
    wheelup();
    CHECK(curstop == 2);
    CHECK(wheelmap_isfull());
    placeall(5, static_cast<UWORD>(edrows - 1), 0);
    wheeldown();
    CHECK(curstop == 8);
    CHECK(wheelmap_isfull());

    // notches queued behind the one handled (a fast spin): one scroll by
    // all of them, down and up netted; a screen or more: showall
    placeall(0, 4, 0);
    host_wheelqueued = 2;
    wheeldown();
    CHECK(curstop == 9);
    CHECK(host_calls[HC_SCRUPN] == 1);
    CHECK(wheelmap_isfull());
    placeall(9, 4, 0);
    host_wheelqueued = 1;                       // up, then down: nothing
    wheelup();
    CHECK(curstop == 9);
    CHECK(host_calls[HC_SCRUPN] + host_calls[HC_SCRDOWNN] + host_calls[HC_SHOWALL] == 0);
    mklist(60, nullptr);
    placeall(30, 4, 0);
    host_wheelqueued = -6;                      // 21 lines up: more than a screen
    wheelup();
    CHECK(curstop == 9);
    CHECK(std::string_view(chars(thisitem)) == "line13");
    CHECK(host_calls[HC_SHOWALL] == 1);
    CHECK(host_calls[HC_SCRDOWNN] == 0);
    placeall(0, 4, 0);
    host_wheelqueued = 6;                       // 21 lines down
    wheeldown();
    CHECK(curstop == 21);
    CHECK(std::string_view(chars(thisitem)) == "line25");
    CHECK(host_calls[HC_SHOWALL] == 1);
    CHECK(host_calls[HC_SCRUPN] == 0);
    CHECK(wheelmap_isfull());
    placeall(38, 4, 0);
    host_wheelqueued = 6;                       // only 2 lines left below
    wheeldown();
    CHECK(curstop == 40);
    CHECK(host_calls[HC_SCRUPN] == 1);
    CHECK(wheelmap_isfull());

    // fewer lines than rows: nothing to scroll
    mklist(5, nullptr);
    placeall(0, 2, 0);
    wheeldown();
    wheelup();
    CHECK(curstop == 0);
    CHECK(cursy == 2);
    CHECK(host_calls[HC_SCRUPALL] + host_calls[HC_SCRDOWNALL] == 0);
    CHECK(host_calls[HC_SCRUPN] + host_calls[HC_SCRDOWNN] == 0);
}

// the character map and the literal map are the ones a full redraw
// (showall) gives at the same place; the call counts are kept
static bool maps_arefull()
{
    const size_t size = static_cast<size_t>(edrows) * chcols;
    std::vector<UBYTE> got(chmap, chmap + size), lgot(litmap, litmap + size);
    int calls[HC_COUNT];

    std::memcpy(calls, host_calls, sizeof calls);
    chmap_showall(nullptr);
    std::memcpy(host_calls, calls, sizeof calls);
    return std::memcmp(got.data(), chmap, size) == 0
        && std::memcmp(lgot.data(), litmap, size) == 0;
}

TEST_CASE("a short jump scrolls the text area", "[lines][extension]")
{
    // #1386 (an extension of the port): gd03 (the vertical prop gadget,
    // GOTO, find, Shift+cursor) moves the top line by fewer rows than the
    // text area has with one scroll of the text area by those rows
    // (scrupn/scrdownn) and only the new rows drawn
    // (showbotitems/showtopitems), not showall; the character map and the
    // literal map as a full redraw shows the text there.  A move by a
    // screen or more stays showall.  edrows 20, vscmarg 6.
    std::vector<std::string> l;
    std::vector<const char *> p;

    env();
    bboty = static_cast<UWORD>(-1);
    for (int i = 0; i < 60; i++)            // literal characters ($E9, $FF) on every third line
        l.push_back("line" + std::to_string(i) + (i % 3 ? "" : " \x90\xE9 x\x90\xFF"));
    for (auto &s : l)
        p.push_back(s.c_str());
    mklist(60, p.data());

    // down (towards the end) by 1, 2 and 7 rows, up by 1, 2 and 7
    static const struct { UWORD top, y, line, newtop; } moves[] = {
        { 10, 6, 17, 11 }, { 10, 6, 18, 12 }, { 10, 6, 23, 17 },
        { 10, 6, 15, 9 },  { 10, 6, 14, 8 },  { 10, 6, 9, 3 },
        { 10, 0, 35, 29 },                  // 19 rows: edrows - 1
        { 30, 19, 17, 11 },                 // 19 rows up
    };
    for (const auto &m : moves) {
        CAPTURE(m.top, m.line);
        placeall(m.top, m.y, 0);
        thisitem = calcitem();
        gotolined02(m.line);
        UWORD n = m.newtop > m.top ? m.newtop - m.top : m.top - m.newtop;
        CHECK(curstop == m.newtop);
        CHECK(curstop + cursy == m.line);
        CHECK(std::string_view(chars(thisitem)) == l[m.line]);
        CHECK(host_calls[HC_SHOWALL] == 0);
        CHECK(host_calls[HC_SCRUPALL] + host_calls[HC_SCRDOWNALL] == 0);
        if (m.newtop > m.top) {
            CHECK(host_calls[HC_SCRUPN] == 1);
            CHECK(host_calls[HC_SCRDOWNN] == 0);
            CHECK(host_calls[HC_SHOWBOTITEMS] == 1);
            CHECK(host_calls[HC_SHOWTOPITEMS] == 0);
        } else {
            CHECK(host_calls[HC_SCRDOWNN] == 1);
            CHECK(host_calls[HC_SCRUPN] == 0);
            CHECK(host_calls[HC_SHOWTOPITEMS] == 1);
            CHECK(host_calls[HC_SHOWBOTITEMS] == 0);
        }
        CHECK(host_rowsscrolled == n);
        CHECK(host_rowsdrawn == n);
        CHECK(maps_arefull());
    }

    // a screen or more: showall
    placeall(10, 6, 0);
    gotolined02(36);                        // top 30: 20 rows
    CHECK(curstop == 30);
    CHECK(host_calls[HC_SHOWALL] == 1);
    CHECK(host_calls[HC_SCRUPN] + host_calls[HC_SCRDOWNN] == 0);
    placeall(30, 6, 0);
    gotolined02(16);                        // top 10: 20 rows up
    CHECK(curstop == 10);
    CHECK(host_calls[HC_SHOWALL] == 1);
    CHECK(host_calls[HC_SCRUPN] + host_calls[HC_SCRDOWNN] == 0);

    // the same top line: nothing drawn
    placeall(10, 6, 0);
    gotolined02(16);
    CHECK(curstop == 10);
    CHECK(host_calls[HC_SHOWALL] + host_calls[HC_SCRUPN] + host_calls[HC_SCRDOWNN] == 0);

    // gotolined0 (GOTO, find): the scroll, then showhprop
    placeall(10, 6, 3);
    gotolined0(19);
    CHECK(curstop == 13);
    CHECK(cursx == 0);
    CHECK(host_calls[HC_SCRUPN] == 1);
    CHECK(host_calls[HC_SHOWALL] == 0);
    CHECK(host_calls[HC_SHOWHPROP] == 1);
    CHECK(maps_arefull());

    // Shift+cursor at the end of the text: the last page is 5 rows on
    qualifier = 1;
    placeall(35, 10, 0);
    thisitem = calcitem();
    cursdown();                             // line 59 (the last): top 40
    CHECK(curstop == 40);
    CHECK(host_calls[HC_SCRUPN] == 1);
    CHECK(host_rowsscrolled == 5);
    CHECK(maps_arefull());
    // a whole page: showall
    placeall(10, 10, 0);
    thisitem = calcitem();
    cursdown();                             // line 40: top 34, 24 rows
    CHECK(curstop == 34);
    CHECK(host_calls[HC_SHOWALL] == 1);
    CHECK(host_calls[HC_SCRUPN] == 0);
    qualifier = 0;
}
