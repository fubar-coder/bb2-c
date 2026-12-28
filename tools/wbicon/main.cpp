/*
 * wbicon - Workbench icons (".info" files; tools/lib/wbicon/wbicon.h,
 * README.md here).
 *
 *   wbicon make SOURCE OUT --type TYPE [--tool TEXT] [--tooltype TEXT]...
 *               [--position X Y | --no-position] [--stack N]
 *                          an icon of TYPE with the image of SOURCE
 *   wbicon draw IMAGE OUT --type TYPE [--selected IMAGE] [the options of make]
 *                          an icon of TYPE with an image drawn as text (a
 *                          pixel grid, wbicon_grid_image)
 *   wbicon show ICON       its type, default tool, tool types, position,
 *                          stack and images, one per line
 *
 * make writes OUT only from a SOURCE that reads as an icon; a disk or
 * drawer icon gets a drawer window (the release's Disk.info); draw only
 * from grids without an error (the release's ReadMe and drawer icons).
 */
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>
#include "cli.hpp"
extern "C" {
#include "wbicon.h"
}

namespace {

/* the file PATH into data; false with a message if it cannot be read */
bool read_file(const std::string &me, const std::string &path, std::vector<uint8_t> &data)
{
    FILE *f = std::fopen(path.c_str(), "rb");
    uint8_t buf[4096];
    size_t n;

    if (!f) {
        std::fprintf(stderr, "%s: cannot read %s\n", me.c_str(), path.c_str());
        return false;
    }
    data.clear();
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0)
        data.insert(data.end(), buf, buf + n);
    bool bad = std::ferror(f);
    std::fclose(f);
    if (bad)
        std::fprintf(stderr, "%s: cannot read %s\n", me.c_str(), path.c_str());
    return !bad;
}

/* the icon of PATH; false with a message if it is none */
bool read_icon(const std::string &me, const std::string &path, struct wbicon &icon)
{
    std::vector<uint8_t> data;
    char err[300];

    if (!read_file(me, path, data))
        return false;
    if (wbicon_read(data.data(), data.size(), &icon, err, sizeof err)) {
        std::fprintf(stderr, "%s: %s: %s\n", me.c_str(), path.c_str(), err);
        return false;
    }
    return true;
}

struct make_options {
    std::string source, out, type, tool, selected;
    std::vector<std::string> tooltypes;
    std::vector<int32_t> position;
    bool no_position = false;
    uint32_t stack = 0;
};

/* the options of make and draw after SOURCE/IMAGE and OUT */
struct icon_options {
    CLI::Option *position, *stack;
};

icon_options add_icon_options(CLI::App *sub, make_options &o, const char *position_else,
                              const char *stack_else)
{
    icon_options io;

    sub->add_option("--type", o.type, "disk, drawer, tool, project, garbage, device, kick, appicon")
        ->required()
        ->check(CLI::IsMember({"disk", "drawer", "tool", "project", "garbage", "device", "kick", "appicon"}));
    sub->add_option("--tool", o.tool, "the default tool (none if not given)");
    sub->add_option("--tooltype", o.tooltypes, "a tool type, in the order given (none if not given)");
    io.position = sub->add_option("--position", o.position, std::string("the position X Y in the drawer "
                                  "window (else ") + position_else + ")")->expected(2)->type_name("X Y");
    sub->add_flag("--no-position", o.no_position, "Workbench places the icon itself")->excludes(io.position);
    io.stack = sub->add_option("--stack", o.stack, std::string("the stack size (else ") + stack_else + ")");
    return io;
}

/* the type, tool, tool types, position and stack of the options; write
   ICON to OUT (removed again when it cannot be written); frees ICON */
void finish(const std::string &me, struct wbicon &icon, const make_options &o, const icon_options &io,
            int &status)
{
    std::vector<const char *> tt;
    uint8_t *data = nullptr;
    size_t size = 0;

    for (const std::string &t : o.tooltypes)
        tt.push_back(t.c_str());
    free(icon.toolwindow);
    icon.toolwindow = nullptr;
    bool ok = !wbicon_set_type(&icon, wbicon_type_of(o.type.c_str()))
              && !wbicon_set_tool(&icon, o.tool.empty() ? nullptr : o.tool.c_str())
              && !wbicon_set_tooltypes(&icon, tt.data(), tt.size());
    if (io.position->count()) {
        icon.x = o.position[0];
        icon.y = o.position[1];
    } else if (o.no_position) {
        icon.x = icon.y = WBICON_NO_POSITION;
    }
    if (io.stack->count())
        icon.stack = o.stack;
    ok = ok && !wbicon_write(&icon, &data, &size);
    wbicon_free(&icon);
    if (!ok) {
        std::fprintf(stderr, "%s: no memory\n", me.c_str());
        return;
    }
    FILE *f = std::fopen(o.out.c_str(), "wb");
    bool bad = !f || std::fwrite(data, 1, size, f) != size;
    if (f && std::fclose(f))
        bad = true;
    std::free(data);
    if (bad) {
        std::fprintf(stderr, "%s: cannot write %s\n", me.c_str(), o.out.c_str());
        std::remove(o.out.c_str());
        return;
    }
    status = 0;
}

void cmd_make(CLI::App &app, int &status)
{
    auto o = std::make_shared<make_options>();
    CLI::App *sub = app.add_subcommand("make", "an icon of a type with the image of another icon");
    sub->add_option("SOURCE", o->source, "the icon whose gadget and images are taken")->required();
    sub->add_option("OUT", o->out, "the icon to write")->required();
    icon_options io = add_icon_options(sub, *o, "SOURCE's", "SOURCE's");
    sub->footer("OUT holds SOURCE's gadget and images and no tool window. A disk or drawer icon gets "
                "a drawer window (50,30, 400 x 120) unless SOURCE has one; other types lose it. "
                "Exit status 0 written, 1 SOURCE cannot be read or is no icon, OUT cannot be written "
                "(OUT does not exist afterwards), 2 usage error.");
    sub->callback([sub, o, io, &status] {
        const std::string me = cli::name(*sub);
        struct wbicon icon = {};

        std::remove(o->out.c_str());
        status = 1;
        if (!read_icon(me, o->source, icon)) {
            wbicon_free(&icon);
            return;
        }
        finish(me, icon, *o, io, status);
    });
}

/* the image of the grid file PATH (malloc'd); false with a message */
bool read_grid(const std::string &me, const std::string &path, uint8_t *&image, size_t &size)
{
    std::vector<uint8_t> data;
    char err[300];

    if (!read_file(me, path, data))
        return false;
    if (wbicon_grid_image(reinterpret_cast<const char *>(data.data()), data.size(), &image, &size, err,
                          sizeof err)) {
        std::fprintf(stderr, "%s: %s: %s\n", me.c_str(), path.c_str(), err);
        return false;
    }
    return true;
}

void cmd_draw(CLI::App &app, int &status)
{
    auto o = std::make_shared<make_options>();
    CLI::App *sub = app.add_subcommand("draw", "an icon of a type with an image drawn as text");
    sub->add_option("IMAGE", o->source, "the image: a pixel grid (below)")->required();
    sub->add_option("OUT", o->out, "the icon to write")->required();
    sub->add_option("--selected", o->selected, "the image of the selected icon, a grid of IMAGE's size "
                    "(else IMAGE complemented)");
    icon_options io = add_icon_options(sub, *o, "Workbench places it", "0");
    sub->footer("A grid has one character per pixel and one line per row, every row as wide as the "
                "first: . pen 0 (the background: blue on Workbench 1.3, grey on 3.1), 1 pen 1 (white; "
                "3.1 black), 2 pen 2 (black; 3.1 white), 3 pen 3 (orange; 3.1 blue); a line starting "
                "with ; is a comment. The icon has 2 planes and a gadget of the image's size. A disk "
                "or drawer icon gets a drawer window (50,30, 400 x 120). Exit status 0 written, 1 a "
                "grid cannot be read or is none (the message names the line and the column), OUT "
                "cannot be written (OUT does not exist afterwards), 2 usage error.");
    sub->callback([sub, o, io, &status] {
        const std::string me = cli::name(*sub);
        struct wbicon icon = {};
        uint8_t *image = nullptr, *selected = nullptr;
        size_t size = 0, selected_size = 0;
        char err[300];

        std::remove(o->out.c_str());
        status = 1;
        if (!read_grid(me, o->source, image, size)
            || (!o->selected.empty() && !read_grid(me, o->selected, selected, selected_size))) {
            std::free(image);
            return;
        }
        wbicon_new(&icon, WBICON_PROJECT);
        if (wbicon_set_images(&icon, image, size, selected, selected_size, err, sizeof err)) {
            std::fprintf(stderr, "%s: %s: %s\n", me.c_str(), o->selected.c_str(), err);
            std::free(image);
            std::free(selected);
            return;
        }
        finish(me, icon, *o, io, status);
    });
}

void cmd_show(CLI::App &app, int &status)
{
    auto icon_path = std::make_shared<std::string>();
    CLI::App *sub = app.add_subcommand("show", "the parts of an icon, one per line");
    sub->add_option("ICON", *icon_path, "the icon file")->required();
    sub->footer("Lines: type NAME; tool TEXT (if any); tooltype TEXT (each); position X Y or "
                "position none; stack N; image N WIDTHxHEIGHTxDEPTH (each); drawer LEFT TOP WIDTH "
                "HEIGHT (a drawer window). Exit status 0, 1 ICON cannot be read or is no icon "
                "(the message names the part and its offset), 2 usage error.");
    sub->callback([sub, icon_path, &status] {
        const std::string me = cli::name(*sub);
        struct wbicon icon = {};
        int w, h, d;

        status = 1;
        if (!read_icon(me, *icon_path, icon)) {
            wbicon_free(&icon);
            return;
        }
        std::printf("type %s\n", wbicon_type_name(icon.type));
        if (icon.tool)
            std::printf("tool %s\n", icon.tool);
        for (size_t i = 0; i < icon.ntooltypes; i++)
            std::printf("tooltype %s\n", icon.tooltypes[i]);
        if (icon.x == WBICON_NO_POSITION && icon.y == WBICON_NO_POSITION)
            std::printf("position none\n");
        else
            std::printf("position %ld %ld\n", (long)icon.x, (long)icon.y);
        std::printf("stack %lu\n", (unsigned long)icon.stack);
        for (int i = 0; i < 2; i++)
            if (wbicon_image_dims(&icon, i, &w, &h, &d))
                std::printf("image %d %dx%dx%d\n", i + 1, w, h, d);
        if (icon.has_drawer)
            std::printf("drawer %d %d %d %d\n", icon.drawer[0] << 8 | icon.drawer[1],
                        icon.drawer[2] << 8 | icon.drawer[3], icon.drawer[4] << 8 | icon.drawer[5],
                        icon.drawer[6] << 8 | icon.drawer[7]);
        wbicon_free(&icon);
        status = 0;
    });
}

} // namespace

int main(int argc, char **argv)
{
    CLI::App app{"Workbench icons (.info files): make one with the image of another or with an image drawn "
                 "as text, show one.", "wbicon"};
    int status = 0;

    app.require_subcommand(1);
    cmd_make(app, status);
    cmd_draw(app, status);
    cmd_show(app, status);
    return cli::run(app, argc, argv, status);
}
