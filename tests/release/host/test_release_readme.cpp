// test_release_readme - the ReadMe of the release packages (change
// first-release, task 2.3; cmake/release/ReadMe.in as the release target
// configures it, build/<preset>/release/stage/work/ReadMe): plain text that
// AmigaDOS 1.3's More shows (lines of at most 76 characters, ASCII, no
// tab), every @NAME@ of the template replaced, and the things the spec
// tooling/release-packages, "The read-me names the disks and the assign",
// asks for named.  RELEASE_DIR and VERSION come from the environment
// (tests/release/CMakeLists.txt).  The hidden case [.broken-readme] checks
// a text with a long line, a left @NAME@ and a missing assign: must fail
// (ctest release_readme_broken).
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>
#include <snitch/snitch.hpp>

namespace {

std::vector<std::string> check_readme(const std::string &text, const std::string &version)
{
    std::vector<std::string> problems;
    size_t line = 1, col = 0;

    for (char c : text) {
        unsigned char u = (unsigned char)c;

        if (c == '\n') {
            line++;
            col = 0;
            continue;
        }
        if (++col == 77)
            problems.push_back("line " + std::to_string(line) + " is longer than 76 characters");
        if (c == '\t' || c == '\r' || u >= 0x80 || u < 0x20)
            problems.push_back("line " + std::to_string(line) + ": a character that is no printable ASCII");
    }
    // a placeholder of the template: @NAME@, NAME of capitals and '_'
    for (size_t at = text.find('@'); at != std::string::npos; at = text.find('@', at + 1)) {
        size_t end = at + 1;

        while (end < text.size() && ((text[end] >= 'A' && text[end] <= 'Z') || text[end] == '_'))
            end++;
        if (end > at + 1 && end < text.size() && text[end] == '@') {
            problems.push_back("left in the text: " + text.substr(at, end + 1 - at));
            at = end;
        }
    }
    const std::string need[] = {
        "release " + version,                       // the version
        "bb2c-" + version + ".adf", "bb2c-" + version + "-extras.adf", "bb2c-" + version + ".lha",
        "BB2C-Extras",                              // the two disks
        "assign Blitz2: BB2C:",                     // the assign for the floppy
        "assigns it to its own drawer",             // the launcher's assign (#1376)
        "asks for the disk BB2C at every compile",  // one drive
        "blitz2-compiler -s",                       // how to run blitz2-compiler
        "Requirements",
        "https://github.com/fubar-coder/bb2-c/tree/v" + version, // the sources
        "https://fubar-coder.github.io/bb2-c/",     // the documentation
        "execute Install-Shell Work:Blitz2", "Commodore's Installer", // the installation
        "drawer Extras", "is not the Extras disk",  // the LHA's Extras
        "online help", "original examples", "AmiBlitz3 mode", // not included
        "drawer Examples",                          // the examples of the port
        "Blitzlibs:", "defaultdbug",
    };
    for (const std::string &s : need)
        if (text.find(s) == std::string::npos)
            problems.push_back("does not name \"" + s + "\"");
    return problems;
}

std::string env(const char *name)
{
    const char *v = getenv(name);

    return v ? v : "";
}

} // namespace

TEST_CASE("release ReadMe", "[release]")
{
    std::string dir = env("RELEASE_DIR"), file = dir + "/stage/work/ReadMe";
    std::ifstream in(file, std::ios::binary);

    if (!in)
        FAIL(("no " + file + ": build the target release-packages first").c_str());
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    for (const std::string &p : check_readme(text, env("VERSION")))
        FAIL_CHECK(p);
}

TEST_CASE("broken ReadMe", "[.broken-readme]")
{
    std::string text = "Blitz Basic 2 release 9.9\n" + std::string(80, 'x') + "\n@VERSION@\n";

    for (const std::string &p : check_readme(text, "9.9"))
        FAIL_CHECK(p);
}
