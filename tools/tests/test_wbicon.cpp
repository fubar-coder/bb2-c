// test_wbicon - Workbench icons: an icon read and written again gives the
// same bytes; type, default tool, tool types changed; a disk icon gets its
// drawer window; broken icons (wrong magic or version, parts cut off, a
// text without its 0, a wrong tool type count, no image, bytes behind the
// icon) refused with the part named.
#include <cstdlib>
#include <cstring>
#include <string>
#include <snitch/snitch.hpp>
#include "testutil.hpp"
extern "C" {
#include "wbicon.h"
}

namespace {

void put_text(buf &b, const char *s)
{
    put32(b, uint32_t(std::strlen(s) + 1));
    putbytes(b, s, std::strlen(s) + 1);
}

// an icon of TYPE: a 20x3 image of depth 2 (one word a row), optional second
// image, default tool, tool types, drawer data; userdata the gadget's UserData;
// ptr the value of each pointer of a part that is stored (1 as wbicon_write
// writes it for a new part)
buf make_icon(int type, const char *tool, std::vector<const char *> tooltypes, bool drawer = false,
              bool image2 = false, uint32_t userdata = 0, uint32_t ptr = 1)
{
    buf b;
    put16(b, 0xE310);
    put16(b, 1);
    put32(b, 0);                       // NextGadget
    put16(b, 0); put16(b, 0);          // LeftEdge, TopEdge
    put16(b, 20); put16(b, 4);         // Width, Height
    put16(b, image2 ? 6 : 5);          // Flags
    put16(b, 3); put16(b, 1);          // Activation, GadgetType
    put32(b, ptr);                     // GadgetRender
    put32(b, image2 ? ptr : 0);        // SelectRender
    put32(b, 0); put32(b, 0); put32(b, 0);
    put16(b, 0);                       // GadgetID
    put32(b, userdata);
    put8(b, uint8_t(type));
    put8(b, 0);
    put32(b, tool ? ptr : 0);
    put32(b, tooltypes.empty() ? 0 : ptr);
    put32(b, 92); put32(b, 14);
    put32(b, drawer ? ptr : 0);
    put32(b, 0);                       // ToolWindow
    put32(b, 4096);
    REQUIRE(b.size() == WBICON_HEADER_SIZE);
    if (drawer)
        for (int i = 0; i < WBICON_DRAWER_SIZE; i++)
            put8(b, uint8_t(i));
    for (int im = 0; im < (image2 ? 2 : 1); im++) {
        put16(b, 0); put16(b, 0);
        put16(b, 20); put16(b, 3); put16(b, 2);
        put32(b, 0x00226000);
        put8(b, 3); put8(b, 0);
        put32(b, 0);
        for (int i = 0; i < 2 * 2 * 3 * 2; i++)   // 2 words a row, 3 rows, 2 planes
            put8(b, uint8_t(0x40 + im + i));
    }
    if (tool)
        put_text(b, tool);
    if (!tooltypes.empty()) {
        put32(b, uint32_t((tooltypes.size() + 1) * 4));
        for (const char *t : tooltypes)
            put_text(b, t);
    }
    if (drawer && userdata == 1)
        for (int i = 0; i < WBICON_DRAWER2_SIZE; i++)
            put8(b, uint8_t(0x80 + i));
    return b;
}

buf write_icon(const struct wbicon &icon)
{
    uint8_t *p = nullptr;
    size_t n = 0;
    REQUIRE(wbicon_write(&icon, &p, &n) == 0);
    buf b(p, p + n);
    std::free(p);
    return b;
}

std::string refused(const buf &b)
{
    struct wbicon icon;
    char err[300] = "";
    int r = wbicon_read(b.data(), b.size(), &icon, err, sizeof err);
    wbicon_free(&icon);
    REQUIRE(r == -1);
    return err;
}

} // namespace

TEST_CASE("an icon read and written gives the same bytes", "[wbicon]")
{
    // the pointers of the parts keep the values read (addresses of the
    // program that wrote the icon)
    for (const buf &in : {make_icon(WBICON_PROJECT, "blitz2:blitz2", {}, false, false, 0, 0x00221000),
                          make_icon(WBICON_TOOL, nullptr, {"A=1", "DONOTWAIT"}, false, false, 0, 0x00221000),
                          make_icon(WBICON_DISK, "SYS:System/DiskCopy", {}, true, true, 0, 0x00221000),
                          make_icon(WBICON_DRAWER, nullptr, {}, true, false, 1, 0x00221000)}) {
        struct wbicon icon;
        char err[300] = "";
        REQUIRE(wbicon_read(in.data(), in.size(), &icon, err, sizeof err) == 0);
        CHECK(write_icon(icon) == in);
        wbicon_free(&icon);
    }
}

TEST_CASE("the parts are read", "[wbicon]")
{
    buf in = make_icon(WBICON_PROJECT, "blitz2:blitz2", {"FILETYPE=TEXT", "X"}, false, true);
    struct wbicon icon;
    char err[300] = "";
    int w, h, d;

    REQUIRE(wbicon_read(in.data(), in.size(), &icon, err, sizeof err) == 0);
    CHECK(icon.type == WBICON_PROJECT);
    CHECK(std::string(wbicon_type_name(icon.type)) == "project");
    REQUIRE(icon.tool != nullptr);
    CHECK(std::string(icon.tool) == "blitz2:blitz2");
    REQUIRE(icon.ntooltypes == 2);
    CHECK(std::string(icon.tooltypes[1]) == "X");
    CHECK(icon.x == 92);
    CHECK(icon.y == 14);
    CHECK(icon.stack == 4096);
    CHECK(!icon.has_drawer);
    REQUIRE(wbicon_image_dims(&icon, 0, &w, &h, &d) == 1);
    CHECK(w == 20);
    CHECK(h == 3);
    CHECK(d == 2);
    CHECK(wbicon_image_dims(&icon, 1, &w, &h, &d) == 1);
    wbicon_free(&icon);
}

TEST_CASE("type, tool and tool types changed", "[wbicon]")
{
    buf in = make_icon(WBICON_PROJECT, "blitz2:blitz2", {});
    struct wbicon icon;
    char err[300] = "";
    const char *tt[] = {"APPNAME=Blitz Basic 2"};

    REQUIRE(wbicon_read(in.data(), in.size(), &icon, err, sizeof err) == 0);
    REQUIRE(wbicon_set_tool(&icon, "SYS:Utilities/More") == 0);
    REQUIRE(wbicon_set_tooltypes(&icon, tt, 1) == 0);
    CHECK(write_icon(icon) == make_icon(WBICON_PROJECT, "SYS:Utilities/More", {"APPNAME=Blitz Basic 2"}));
    REQUIRE(wbicon_set_tool(&icon, nullptr) == 0);
    REQUIRE(wbicon_set_tooltypes(&icon, nullptr, 0) == 0);
    REQUIRE(wbicon_set_type(&icon, WBICON_TOOL) == 0);
    CHECK(write_icon(icon) == make_icon(WBICON_TOOL, nullptr, {}));
    CHECK(wbicon_set_type(&icon, 0) == -1);
    CHECK(wbicon_set_type(&icon, 9) == -1);
    CHECK(wbicon_type_of("disk") == WBICON_DISK);
    CHECK(wbicon_type_of("Disk") == -1);
    wbicon_free(&icon);
}

TEST_CASE("a disk icon gets a drawer window, a project loses it", "[wbicon]")
{
    buf in = make_icon(WBICON_PROJECT, "x", {});
    struct wbicon icon;
    char err[300] = "";
    uint8_t want[WBICON_DRAWER_SIZE];

    REQUIRE(wbicon_read(in.data(), in.size(), &icon, err, sizeof err) == 0);
    REQUIRE(wbicon_set_type(&icon, WBICON_DISK) == 0);
    wbicon_drawer_window(want);
    REQUIRE(icon.has_drawer);
    CHECK(std::memcmp(icon.drawer, want, sizeof want) == 0);
    CHECK(want[5] == 144);   // width 400
    buf out = write_icon(icon);
    CHECK(out.size() == in.size() + WBICON_DRAWER_SIZE);
    wbicon_free(&icon);

    // read back: a disk with the drawer window, then made a project again
    REQUIRE(wbicon_read(out.data(), out.size(), &icon, err, sizeof err) == 0);
    CHECK(icon.type == WBICON_DISK);
    CHECK(icon.has_drawer);
    REQUIRE(wbicon_set_type(&icon, WBICON_PROJECT) == 0);
    CHECK(write_icon(icon) == in);
    wbicon_free(&icon);

    // an icon of 2.0 (UserData 1) loses DrawerData2 with its drawer data
    in = make_icon(WBICON_DRAWER, nullptr, {}, true, false, 1);
    REQUIRE(wbicon_read(in.data(), in.size(), &icon, err, sizeof err) == 0);
    CHECK(icon.has_drawer2);
    REQUIRE(wbicon_set_type(&icon, WBICON_TOOL) == 0);
    CHECK(write_icon(icon) == make_icon(WBICON_TOOL, nullptr, {}));
    wbicon_free(&icon);
}

TEST_CASE("broken icons are refused with the part named", "[wbicon]")
{
    buf good = make_icon(WBICON_PROJECT, "blitz2:blitz2", {"A=1"}, true, true);
    buf b;

    CHECK(refused(buf(good.begin(), good.begin() + 40)).find("shorter than a DiskObject") != std::string::npos);
    b = good;
    b[0] = 0;
    CHECK(refused(b).find("magic 0x0010") != std::string::npos);
    b = good;
    b[3] = 2;
    CHECK(refused(b).find("version 2") != std::string::npos);
    CHECK(refused(buf(good.begin(), good.begin() + 100)).find("drawer data at offset 78: cut off") != std::string::npos);
    CHECK(refused(buf(good.begin(), good.begin() + 160)).find("image 1 at offset 134: its 24 bytes of planes are cut off") != std::string::npos);
    CHECK(refused(buf(good.begin(), good.begin() + 200)).find("image 2 at offset 178: its 24 bytes") != std::string::npos);
    // the default tool's text: cut off, no 0 at its end, a 0 inside
    size_t tool_at = WBICON_HEADER_SIZE + WBICON_DRAWER_SIZE + 2 * (WBICON_IMAGE_SIZE + 24);
    CHECK(refused(buf(good.begin(), good.begin() + tool_at + 2)).find("the default tool at offset 222: cut off") != std::string::npos);
    CHECK(refused(buf(good.begin(), good.begin() + tool_at + 10)).find("length 14 does not fit") != std::string::npos);
    b = good;
    b[tool_at + 4 + 13] = 'x';
    CHECK(refused(b).find("not a text of 14 bytes ending in its 0") != std::string::npos);
    b = good;
    b[tool_at + 4 + 3] = 0;
    CHECK(refused(b).find("the default tool at offset 222: not a text") != std::string::npos);
    // the tool types: a count that is no (N+1)*4, one too many
    size_t tt_at = tool_at + 4 + 14;
    b = good;
    b[tt_at + 3] = 9;
    CHECK(refused(b).find("count field 9") != std::string::npos);
    b = good;
    b[tt_at + 3] = 12;
    CHECK(refused(b).find("tool type 2 at offset") != std::string::npos);
    // no image, an image without planes, bytes behind the icon
    b = good;
    b[22] = b[23] = b[24] = b[25] = 0;
    CHECK(refused(b).find("no image") != std::string::npos);
    b = good;
    b[WBICON_HEADER_SIZE + WBICON_DRAWER_SIZE + 4] = b[WBICON_HEADER_SIZE + WBICON_DRAWER_SIZE + 5] = 0;
    CHECK(refused(b).find("image 1 at offset 134: no planes (0x3, depth 2)") != std::string::npos);
    b = good;
    b.push_back(0);
    CHECK(refused(b).find("1 bytes after the icon's last part") != std::string::npos);
    // a drawer icon with UserData 0 and 6 bytes behind: DrawerData2 (3.1's
    // icon.library writes them so); 7 bytes are refused
    b = make_icon(WBICON_DRAWER, nullptr, {}, true);
    for (int i = 0; i < WBICON_DRAWER2_SIZE; i++)
        b.push_back(0);
    {
        struct wbicon icon;
        REQUIRE(wbicon_read(b.data(), b.size(), &icon, nullptr, 0) == 0);
        CHECK(icon.has_drawer2);
        CHECK(write_icon(icon) == b);
        wbicon_free(&icon);
    }
    b.push_back(0);
    CHECK(refused(b).find("7 bytes after the icon's last part") != std::string::npos);
    // an icon of 2.0 without its DrawerData2
    b = make_icon(WBICON_DRAWER, nullptr, {}, true, false, 1);
    b.resize(b.size() - 3);
    CHECK(refused(b).find("the drawer data of 2.0") != std::string::npos);
}
