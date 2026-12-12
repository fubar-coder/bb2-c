// test_help - the title of the Help key (help_title, services.c): the
// help text behind the name in the token list, or the compiler's
// (call_helptext, b2_helptext on the Amiga) when the list has none, as the
// compiler leaves the help texts of acidlibs and deflibs out of it (change
// acidlibs-on-demand, spec editor/help-text).
#include <cstring>
#include <string>
#include <snitch/snitch.hpp>
extern "C" {
#include "hostenv.h"
#include "services.h"
}

namespace {

// the title help_title makes for the token node text "NAME\0HELP"
std::string title(const char *node, UWORD tok)
{
    char dst[400];

    std::memset(dst, 'x', sizeof dst);
    help_title(dst, node, tok);
    return dst;
}

} // namespace

TEST_CASE("help_title: a help text in the token list", "[help]")
{
    host_resetcalls();
    host_helptext = "not this one";
    CHECK(title("Foo\0a text", 0x8010) == "Foo a text");
    // a text that starts with '(' follows the name without a blank
    CHECK(title("Bar\0(x)", 0x8011) == "Bar(x)");
    CHECK(host_calls[HC_HELPTEXT] == 0);
}

TEST_CASE("help_title: the help text from the compiler", "[help]")
{
    host_resetcalls();
    host_helptext = "Expression[,Expression...]";
    CHECK(title("NPrint\0", 0x8123) == "NPrint Expression[,Expression...]");
    CHECK(host_calls[HC_HELPTEXT] == 1);
    CHECK(host_helptoken == 0x0123);    // the node's number: bit 15 cleared
    // shown as a text from the list: '(' without the blank
    host_helptext = "(Expression)";
    CHECK(title("Abs\0", 0x8124) == "Abs(Expression)");
    CHECK(host_calls[HC_HELPTEXT] == 2);
    CHECK(host_helptoken == 0x0124);
    // longer than the title can hold: cut to newsctit's 112 bytes
    std::string longtext(200, 'h');
    host_helptext = longtext.c_str();
    CHECK(title("L\0", 0x8125) == "L " + std::string(111, 'h'));
}

TEST_CASE("help_title: the compiler has none (0)", "[help]")
{
    host_resetcalls();
    host_helptext = nullptr;
    CHECK(title("NPrint\0", 0x8123) == "NPrint ");
    CHECK(host_calls[HC_HELPTEXT] == 1);
    CHECK(host_helptoken == 0x0123);    // the node's number: bit 15 cleared
    host_helptext = "";
    CHECK(title("Cls\0", 0x8126) == "Cls ");
    CHECK(host_calls[HC_HELPTEXT] == 2);
}
