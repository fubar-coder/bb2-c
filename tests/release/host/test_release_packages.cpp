// test_release_packages - the release packages read back (change
// first-release, spec testing/release-checks, "The packages are read back
// on the host"; tests/README.md, "Release checks"): both ADFs with the hdf
// library (the logic of hdftool check, list and cat), the LHA with the
// toolchain's lha (t, then unpacked into the work directory), every file
// compared with the staged file (build/<preset>/release/stage/), blitz2,
// ted, blitz2-compiler, acidlibs and deflibs with build/<preset>/blitz2/,
// the icons with their sources (blitz2.info unchanged; the others read
// with the wbicon library: their type, default tool and tool types, and
// their images: ReadMe.info, Disk.info and Examples.info those of the pixel
// grids of cmake/release/icons/, the label of Disk.info the BB2 icon's
// image, Install.info, Install-Shell.info that of the original ReadMe icon,
// the examples' that of the original source icon), the drawer Examples
// with the tokenised examples of the build
// (build/<preset>/examples); a missing, extra or different file is a
// failure naming it.
//
// The paths come from the environment (tests/release/CMakeLists.txt):
//   RELEASE_DIR  build/<preset>/release (packages, stage/)
//   BLITZ2_DIR   build/<preset>/blitz2
//   SRC          the repository (the icons' sources)
//   LHA          the toolchain's lha
//   VERSION      the release version (the packages' names)
//   EXAMPLES_DIR build/<preset>/examples (NAME.bb2)
//   WORK         a directory of the test's own (made empty)
//
// The hidden cases [.broken-adf], [.broken-extras], [.broken-lha],
// [.broken-icon], [.broken-drawer] and [.broken-example] (Examples/hello.bb2
// replaced by another example) run the same comparison on a damaged copy
// (one byte of a data block of deflibs on the work disk, an Extras disk
// without blitz2-compiler, an archive without ted, a work disk with the
// original ReadMe icon, default tool blitz2:blitz2, a drawer icon without
// its selected image) and must fail naming the file
// (the ctests release_packages_broken_*, PASS_REGULAR_EXPRESSION).
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <snitch/snitch.hpp>
extern "C" {
#include "hdf.h"
#include "wbicon.h"
}

namespace fs = std::filesystem;
using bytes = std::vector<uint8_t>;

namespace {

struct paths {
    fs::path release, blitz2, src, lha, work, examples;
    std::string version;
};

std::string env(const char *name)
{
    const char *v = getenv(name);

    return v ? v : "";
}

paths get_paths()
{
    paths p;

    p.release = env("RELEASE_DIR");
    p.blitz2 = env("BLITZ2_DIR");
    p.src = env("SRC");
    p.lha = env("LHA");
    p.work = env("WORK");
    p.version = env("VERSION");
    p.examples = env("EXAMPLES_DIR");
    return p;
}

bool load(const fs::path &f, bytes &out)
{
    std::ifstream in(f, std::ios::binary);

    if (!in)
        return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}

bool save(const fs::path &f, const bytes &b)
{
    std::ofstream o(f, std::ios::binary);

    o.write(reinterpret_cast<const char *>(b.data()), (std::streamsize)b.size());
    return (bool)o;
}

std::string q(const fs::path &p)
{
    std::string s = "'";

    for (char c : p.string())
        s += c == '\'' ? std::string("'\\''") : std::string(1, c);
    return s + "'";
}

// the files below dir: relative path -> contents; directories as "PATH/"
// with no contents
std::map<std::string, bytes> host_tree(const fs::path &dir)
{
    std::map<std::string, bytes> t;

    for (const auto &e : fs::recursive_directory_iterator(dir)) {
        std::string rel = fs::relative(e.path(), dir).generic_string();

        if (e.is_directory())
            t[rel + "/"] = {};
        else
            load(e.path(), t[rel]);
    }
    return t;
}

// the files of an ADF below dir ("" the root), the same form
bool adf_tree(struct hdf *h, const std::string &dir, std::map<std::string, bytes> &t,
              std::vector<std::string> &problems, const std::string &what)
{
    char *buf = nullptr, err[300];
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);
    bool ok = true;

    if (!f || hdf_list(h, dir.c_str(), f, err, sizeof err)) {
        problems.push_back(what + ": cannot list " + (dir.empty() ? "the root" : dir) + ": " + err);
        if (f)
            fclose(f);
        free(buf);
        return false;
    }
    fclose(f);
    std::string text(buf, len), line;
    free(buf);
    for (size_t pos = 0; pos < text.size();) {
        size_t nl = text.find('\n', pos);
        line = text.substr(pos, nl - pos);
        pos = nl == std::string::npos ? text.size() : nl + 1;
        std::string path = dir.empty() ? "" : dir + "/";
        if (!line.empty() && line.back() == '/') {
            std::string sub = path + line.substr(0, line.size() - 1);

            t[sub + "/"] = {};
            ok &= adf_tree(h, sub, t, problems, what);
        } else {
            std::string name = line.substr(0, line.rfind(' '));
            uint8_t *data;
            size_t n;

            if (hdf_read(h, (path + name).c_str(), &data, &n, err, sizeof err)) {
                problems.push_back(what + ": " + path + name + ": " + err);
                ok = false;
                continue;
            }
            t[path + name] = bytes(data, data + n);
            free(data);
        }
    }
    return ok;
}

// one ADF: the file system, its kind and volume, its files
bool read_adf(const fs::path &file, const char *volume, std::map<std::string, bytes> &t,
              std::vector<std::string> &problems, const std::string &what)
{
    bytes img;
    struct hdf h;
    char err[300], name[HDF_NAMEMAX + 2];
    bool ok;

    if (!load(file, img)) {
        problems.push_back(what + ": " + file.string() + " missing");
        return false;
    }
    if (img.size() != 1760 * HDF_BLOCK)
        problems.push_back(what + ": " + std::to_string(img.size()) + " bytes, not 901120");
    if (hdf_open(&h, img.data(), img.size(), err, sizeof err)) {
        problems.push_back(what + ": no AmigaDOS file system: " + err);
        return false;
    }
    if (hdf_check(&h, err, sizeof err))
        problems.push_back(what + ": hdftool check: " + err);
    hdf_volume_name(&h, name);
    if (h.rdb || h.dostype != 0x444F5300u || h.nblocks != 1760 || strcmp(name, volume))
        problems.push_back(what + ": not a raw DOS\\0 image of 1760 blocks with the volume " + volume +
                           " (volume " + name + ")");
    ok = adf_tree(&h, "", t, problems, what);
    hdf_close(&h);
    return ok;
}

// got against want: every missing, extra or different entry named
void compare(const std::map<std::string, bytes> &got, const std::map<std::string, bytes> &want,
             const std::string &what, std::vector<std::string> &problems)
{
    for (const auto &[name, data] : want) {
        auto g = got.find(name);

        if (g == got.end())
            problems.push_back(what + ": " + name + " missing");
        else if (g->second != data)
            problems.push_back(what + ": " + name + " differs from the staged file");
    }
    for (const auto &[name, data] : got)
        if (!want.count(name))
            problems.push_back(what + ": " + name + " is extra");
}

// a file of a package against a reference file
void same(const std::map<std::string, bytes> &t, const std::string &name, const fs::path &ref,
          const std::string &what, std::vector<std::string> &problems)
{
    bytes r;
    auto g = t.find(name);

    if (!load(ref, r))
        problems.push_back(what + ": the reference " + ref.string() + " is missing");
    else if (g == t.end())
        problems.push_back(what + ": " + name + " missing");
    else if (g->second != r)
        problems.push_back(what + ": " + name + " differs from " + ref.string());
}

// the image an icon of a package must have: that of an original icon
// (archive/sources/ted-1.1/NAME) or one drawn for the port (the pixel
// grids cmake/release/icons/NAME.txt, a second for the selected image)
struct image_src {
    std::string original, grid, selected;
};
image_src original(const char *name) { return { name, "", "" }; }
image_src drawn(const char *grid, const char *selected = "") { return { "", grid, selected }; }

// the image of SRC into image[0..1] (malloc'd); false with a problem
bool want_images(const paths &p, const image_src &src, uint8_t *image[2], size_t size[2], std::string &problem)
{
    bytes b;
    char err[300] = "";

    image[0] = image[1] = nullptr;
    size[0] = size[1] = 0;
    if (!src.original.empty()) {
        struct wbicon orig = {};

        if (!load(p.src / "archive/sources/ted-1.1" / src.original, b)
            || wbicon_read(b.data(), b.size(), &orig, err, sizeof err)) {
            wbicon_free(&orig);
            problem = "the original icon " + src.original + " cannot be read";
            return false;
        }
        for (int i = 0; i < 2; i++) {
            image[i] = orig.image[i];
            size[i] = orig.image_size[i];
            orig.image[i] = nullptr;
        }
        wbicon_free(&orig);
        return true;
    }
    for (int i = 0; i < 2; i++) {
        const std::string &g = i ? src.selected : src.grid;

        if (g.empty())
            continue;
        if (!load(p.src / "cmake/release/icons" / g, b)
            || wbicon_grid_image(reinterpret_cast<const char *>(b.data()), b.size(), &image[i], &size[i],
                                 err, sizeof err)) {
            problem = "the grid cmake/release/icons/" + g + " cannot be read: " + err;
            return false;
        }
    }
    return true;
}

std::string image_name(const image_src &src)
{
    if (!src.original.empty())
        return "of the original icon " + src.original;
    return "drawn in " + src.grid + (src.selected.empty() ? "" : " and " + src.selected);
}

// an icon of a package: its type, default tool ("" none) and tool types,
// and its image(s)
void icon(const std::map<std::string, bytes> &t, const std::string &name, const paths &p, int type,
          const std::string &tool, const std::vector<std::string> &tooltypes, const std::string &what,
          std::vector<std::string> &problems, const image_src &image)
{
    struct wbicon got = {};
    uint8_t *want[2] = { nullptr, nullptr };
    size_t want_size[2] = { 0, 0 };
    std::string problem;
    char err[300] = "";
    auto g = t.find(name);

    if (g == t.end()) {
        problems.push_back(what + ": " + name + " missing");
        return;
    }
    if (wbicon_read(g->second.data(), g->second.size(), &got, err, sizeof err)) {
        problems.push_back(what + ": " + name + " is no icon: " + err);
    } else if (!want_images(p, image, want, want_size, problem)) {
        problems.push_back(what + ": " + problem);
    } else {
        std::string gt = got.tool ? got.tool : "";
        std::vector<std::string> gtt(got.tooltypes, got.tooltypes + got.ntooltypes);

        if (got.type != type)
            problems.push_back(what + ": " + name + ": type " + wbicon_type_name(got.type) + ", not " +
                               wbicon_type_name(type));
        if (gt != tool)
            problems.push_back(what + ": " + name + ": default tool \"" + gt + "\", not \"" + tool + "\"");
        if (gtt != tooltypes)
            problems.push_back(what + ": " + name + ": other tool types");
        for (int i = 0; i < 2; i++)
            if (!got.image[i] != !want[i] || got.image_size[i] != want_size[i]
                || (want[i] && memcmp(got.image[i], want[i], want_size[i])))
                problems.push_back(what + ": " + name + ": not the image " + image_name(image) +
                                   (i ? " (the selected image)" : ""));
        if ((type == WBICON_DISK || type == WBICON_DRAWER) != (got.has_drawer != 0))
            problems.push_back(what + ": " + name + ": a drawer window where none belongs, or none");
    }
    wbicon_free(&got);
    free(want[0]);
    free(want[1]);
}

// pen of pixel X,Y of an image (an Image and its planes)
int pixel(const uint8_t *image, int x, int y)
{
    int w = image[4] << 8 | image[5], h = image[6] << 8 | image[7], d = image[8] << 8 | image[9];
    int bpr = (w + 15) / 16 * 2, pen = 0;

    for (int i = 0; i < d; i++)
        if (image[20 + (i * h + y) * bpr + x / 8] & 0x80 >> x % 8)
            pen |= 1 << i;
    return pen;
}

// the label of the disk icons (cmake/release/icons/disk.txt): the image
// of the BB2 icon blitz2.info, its rows 2 to 20 and columns 1 to 44, at
// 5,9 of the disk's image
void disk_label(const std::map<std::string, bytes> &t, const std::string &name, const paths &p,
                const std::string &what, std::vector<std::string> &problems)
{
    struct wbicon got = {}, bb2 = {};
    bytes b;
    char err[300];
    auto g = t.find(name);

    if (g == t.end() || wbicon_read(g->second.data(), g->second.size(), &got, err, sizeof err)) {
        wbicon_free(&got);
        return; // named by icon()
    }
    if (!load(p.src / "archive/sources/blitz2-1.95/obj.info", b)
        || wbicon_read(b.data(), b.size(), &bb2, err, sizeof err)) {
        problems.push_back(what + ": the BB2 icon blitz2-1.95/obj.info cannot be read");
    } else {
        int w = 0, h = 0, d = 0;

        if (!wbicon_image_dims(&got, 0, &w, &h, &d) || w < 5 + 44 || h < 9 + 19) {
            problems.push_back(what + ": " + name + ": no room for the BB2 image on its label");
        } else {
            bool same = true;

            for (int y = 0; y < 19; y++)
                for (int x = 0; x < 44; x++)
                    same = same && pixel(got.image[0], 5 + x, 9 + y) == pixel(bb2.image[0], 1 + x, 2 + y);
            if (!same)
                problems.push_back(what + ": " + name + ": its label is not the image of the BB2 icon");
        }
    }
    wbicon_free(&got);
    wbicon_free(&bb2);
}

// the drawer Examples (first-release design D12): its drawer icon, and each
// example of the build as NAME.bb2 with a project icon that opens it in
// blitz2; nothing else in the drawer
void examples(const std::map<std::string, bytes> &t, const std::string &prefix, const paths &p,
              const std::string &what, std::vector<std::string> &problems)
{
    std::set<std::string> names;

    if (p.examples.empty() || !fs::is_directory(p.examples)) {
        problems.push_back("no examples directory (EXAMPLES_DIR): " + p.examples.string());
        return;
    }
    icon(t, prefix + "Examples.info", p, WBICON_DRAWER, "", {}, what, problems,
         drawn("drawer.txt", "drawer-open.txt"));
    for (const auto &e : fs::directory_iterator(p.examples))
        if (e.path().extension() == ".bb2") {
            std::string n = prefix + "Examples/" + e.path().filename().string();

            names.insert(n);
            names.insert(n + ".info");
            same(t, n, e.path(), what, problems);
            icon(t, n + ".info", p, WBICON_PROJECT, "blitz2:blitz2", {}, what, problems, original("src.info"));
        }
    if (names.empty())
        problems.push_back("no examples in " + p.examples.string());
    for (const auto &[name, data] : t)
        if (name.rfind(prefix + "Examples/", 0) == 0 && name != prefix + "Examples/" && !names.count(name))
            problems.push_back(what + ": " + name + " is no example of the build");
}

// the icons of a disk (or of the archive's Blitz2/, prefix "Blitz2/"; disk:
// "" none, else the grid of its Disk.info)
void icons(const std::map<std::string, bytes> &t, const std::string &prefix, bool work, const char *disk,
           const paths &p, const std::string &what, std::vector<std::string> &problems)
{
    icon(t, prefix + "ReadMe.info", p, WBICON_PROJECT, "SYS:Utilities/More", {}, what, problems,
         drawn("text.txt"));
    if (*disk) {
        icon(t, prefix + "Disk.info", p, WBICON_DISK, "SYS:System/DiskCopy", {}, what, problems, drawn(disk));
        disk_label(t, prefix + "Disk.info", p, what, problems);
    }
    if (work) {
        icon(t, prefix + "Install.info", p, WBICON_PROJECT, "SYS:Utilities/Installer",
             {"APPNAME=Blitz Basic 2"}, what, problems, original("README.info"));
        icon(t, prefix + "Install-Shell.info", p, WBICON_PROJECT, "C:IconX", {"DELAY=750"}, what,
             problems, original("README.info"));
        icon(t, prefix + "DrawerIcon", p, WBICON_DRAWER, "", {}, what, problems,
             drawn("drawer.txt", "drawer-open.txt"));
        same(t, prefix + "blitz2.info", p.src / "archive/sources/blitz2-1.95/obj.info", what, problems);
        examples(t, prefix, p, what, problems);
    }
}

// the archive: tested by lha, unpacked into dir
bool read_lha(const paths &p, const fs::path &archive, const fs::path &dir,
              std::map<std::string, bytes> &t, std::vector<std::string> &problems)
{
    std::error_code ec;

    if (!fs::exists(archive)) {
        problems.push_back("the archive: " + archive.string() + " missing");
        return false;
    }
    if (!fs::exists(p.lha)) {
        problems.push_back("the archive: no lha at " + p.lha.string());
        return false;
    }
    if (std::system((q(p.lha) + " tq " + q(archive) + " >/dev/null 2>&1").c_str())) {
        problems.push_back("the archive: lha t reports an error");
        return false;
    }
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    if (std::system((q(p.lha) + " xqw=" + q(dir) + " " + q(archive) + " >/dev/null 2>&1").c_str())) {
        problems.push_back("the archive: cannot be unpacked");
        return false;
    }
    t = host_tree(dir);
    return true;
}

// the whole comparison
std::vector<std::string> check_packages(const paths &p, const fs::path &work_adf,
                                        const fs::path &extras_adf, const fs::path &archive)
{
    std::vector<std::string> problems;
    std::map<std::string, bytes> work, extras, lha, want_work, want_extras, want_lha;
    const fs::path stage = p.release / "stage";

    if (!fs::exists(work_adf) && !fs::exists(extras_adf) && !fs::exists(archive)) {
        problems.push_back("no release packages in " + p.release.string() +
                           ": build the target release-packages first (cmake --build --preset "
                           "amiga --target release-packages)");
        return problems;
    }
    if (!fs::is_directory(stage)) {
        problems.push_back("no " + stage.string() + ": build the target release-packages first");
        return problems;
    }
    want_work = host_tree(stage / "work");
    want_extras = host_tree(stage / "extras");
    want_lha = host_tree(stage / "lha");

    read_adf(work_adf, "BB2C", work, problems, "the work disk");
    read_adf(extras_adf, "BB2C-Extras", extras, problems, "the Extras disk");
    compare(work, want_work, "the work disk", problems);
    compare(extras, want_extras, "the Extras disk", problems);

    // what each disk must hold, and what it must not
    for (const char *f : { "blitz2", "ted", "acidlibs", "deflibs", "defaultdbug", "userlibs/", "blitz2.info",
                           "ReadMe.info", "Disk.info", "LICENSE", "RUNTIME-LIBRARY-EXCEPTION", "ReadMe",
                           "Install", "Install.info", "Install-Shell", "Install-Shell.info", "Examples/",
                           "Examples.info", "DrawerIcon" })
        if (!want_work.count(f))
            problems.push_back(std::string("the staged work disk: ") + f + " missing");
    for (const char *f : { "blitz2-compiler", "LICENSE", "RUNTIME-LIBRARY-EXCEPTION", "ReadMe", "ReadMe.info",
                           "Disk.info" })
        if (!want_extras.count(f))
            problems.push_back(std::string("the staged Extras disk: ") + f + " missing");
    for (const auto *t : { &work, &extras })
        for (const auto &[name, data] : *t)
            if (name.rfind("Extras/", 0) == 0 || name.find("rwe") != std::string::npos
                || name == "blitz2-ab3" || name == "ab3cli" || name == "tedstub-c" || name == "Installer"
                || name == "help" || name == "help.dat")
                problems.push_back("an ADF holds " + name);
    for (const char *f : { "blitz2", "ted", "acidlibs", "deflibs", "defaultdbug" })
        if (extras.count(f))
            problems.push_back(std::string("the Extras disk holds ") + f);

    // the build's files and the icons' sources
    for (const char *f : { "blitz2", "ted", "acidlibs", "deflibs" })
        same(work, f, p.blitz2 / f, "the work disk", problems);
    same(extras, "blitz2-compiler", p.blitz2 / "blitz2-compiler", "the Extras disk", problems);
    icons(work, "", true, "disk.txt", p, "the work disk", problems);
    icons(extras, "", false, "disk-extras.txt", p, "the Extras disk", problems);
    for (const char *f : { "LICENSE", "RUNTIME-LIBRARY-EXCEPTION" }) {
        same(work, f, p.src / f, "the work disk", problems);
        same(extras, f, p.src / f, "the Extras disk", problems);
    }

    // the archive: the staged tree; Blitz2/ the work disk without
    // Disk.info plus blitz2-compiler and Extras/
    if (read_lha(p, archive, p.work / "lha", lha, problems)) {
        compare(lha, want_lha, "the archive", problems);
        icons(lha, "Blitz2/", true, "", p, "the archive", problems);
        if (lha.count("Blitz2/Disk.info"))
            problems.push_back("the archive: Blitz2/Disk.info (a disk icon in a drawer)");
        for (const auto &[name, data] : work) {
            auto g = lha.find("Blitz2/" + name);

            if (name == "Disk.info")
                continue;

            if (g == lha.end())
                problems.push_back("the archive: Blitz2/" + name + " (of the work disk) missing");
            else if (g->second != data)
                problems.push_back("the archive: Blitz2/" + name + " differs from the work disk");
        }
        same(lha, "Blitz2/blitz2-compiler", p.blitz2 / "blitz2-compiler", "the archive", problems);
        for (const auto &[name, data] : lha) {
            std::string rel = name.substr(0, 7) == "Blitz2/" ? name.substr(7) : "";

            if (name == "Blitz2/")
                continue;
            if (rel.empty())
                problems.push_back("the archive: " + name + " lies outside Blitz2/");
            else if (!work.count(rel) && rel != "blitz2-compiler" && rel.rfind("Extras/", 0) != 0)
                problems.push_back("the archive: " + name + " is neither on the work disk, nor "
                                   "blitz2-compiler, nor in Extras/");
        }
        for (const char *set : { "rwe-1999", "rwe-1999-eval", "rwe-1999-ahi" })
            for (const char *f : { "acidlibs", "deflibs" })
                if (!lha.count(std::string("Blitz2/Extras/") + set + "/" + f))
                    problems.push_back(std::string("the archive: Blitz2/Extras/") + set + "/" + f + " missing");
    }
    return problems;
}

void report(const std::vector<std::string> &problems)
{
    for (const std::string &s : problems)
        FAIL_CHECK(s);
}

paths prepared()
{
    paths p = get_paths();
    std::error_code ec;

    REQUIRE(!p.release.empty());
    REQUIRE(!p.work.empty());
    fs::remove_all(p.work, ec);
    fs::create_directories(p.work);
    return p;
}

fs::path pkg(const paths &p, const char *suffix)
{
    return p.release / ("bb2c-" + p.version + suffix);
}

} // namespace

TEST_CASE("release packages: the ADFs and the LHA against the staged files", "[release]")
{
    paths p = prepared();

    report(check_packages(p, pkg(p, ".adf"), pkg(p, "-extras.adf"), pkg(p, ".lha")));
}

// a work disk with one byte changed in the first data block of deflibs
TEST_CASE("broken: a byte of deflibs changed on the work disk", "[.broken-adf]")
{
    paths p = prepared();
    bytes img, deflibs;
    fs::path copy = p.work / "broken.adf";
    size_t at = 0;

    REQUIRE(load(pkg(p, ".adf"), img));
    REQUIRE(load(p.blitz2 / "deflibs", deflibs));
    REQUIRE(deflibs.size() > 488);
    // the OFS data block whose 488 data bytes are deflibs' first ones
    for (size_t b = 2; b < 1760 && !at; b++)
        if (!memcmp(img.data() + b * HDF_BLOCK + 24, deflibs.data(), 488))
            at = b * HDF_BLOCK + 24 + 100;
    REQUIRE(at != 0);
    img[at] ^= 0x01;
    REQUIRE(save(copy, img));
    report(check_packages(p, copy, pkg(p, "-extras.adf"), pkg(p, ".lha")));
}

// an Extras disk without blitz2-compiler: the other files of the staged disk
TEST_CASE("broken: an Extras disk without blitz2-compiler", "[.broken-extras]")
{
    paths p = prepared();
    bytes img(1760 * HDF_BLOCK);
    struct hdf h;
    char err[300];
    fs::path copy = p.work / "broken-extras.adf";

    REQUIRE(hdf_format(img.data(), img.size(), 0x444F5300u, "BB2C-Extras", 17878, err, sizeof err) == 0);
    REQUIRE(hdf_open(&h, img.data(), img.size(), err, sizeof err) == 0);
    for (const auto &e : fs::directory_iterator(p.release / "stage/extras")) {
        bytes b;

        if (e.path().filename() == "blitz2-compiler")
            continue;
        REQUIRE(load(e.path(), b));
        REQUIRE(hdf_write(&h, e.path().filename().c_str(), b.data(), b.size(), err, sizeof err) == 0);
    }
    hdf_close(&h);
    REQUIRE(save(copy, img));
    report(check_packages(p, pkg(p, ".adf"), copy, pkg(p, ".lha")));
}

// a work disk with the original ReadMe icon (default tool blitz2:blitz2)
TEST_CASE("broken: the original ReadMe icon on the work disk", "[.broken-icon]")
{
    paths p = prepared();
    bytes img, orig;
    struct hdf h;
    char err[300];
    fs::path copy = p.work / "broken-icon.adf";

    REQUIRE(load(pkg(p, ".adf"), img));
    REQUIRE(load(p.src / "archive/sources/ted-1.1/README.info", orig));
    REQUIRE(hdf_open(&h, img.data(), img.size(), err, sizeof err) == 0);
    REQUIRE(hdf_write(&h, "ReadMe.info", orig.data(), orig.size(), err, sizeof err) == 0);
    hdf_close(&h);
    REQUIRE(save(copy, img));
    report(check_packages(p, copy, pkg(p, "-extras.adf"), pkg(p, ".lha")));
}

// a work disk whose drawer icon Examples.info has no selected image (the
// drawer not pulled out when selected)
TEST_CASE("broken: the drawer icon without its open image on the work disk", "[.broken-drawer]")
{
    paths p = prepared();
    bytes img, staged;
    struct hdf h;
    struct wbicon icon = {};
    uint8_t *out = nullptr;
    size_t size = 0;
    char err[300];
    fs::path copy = p.work / "broken-drawer.adf";

    REQUIRE(load(pkg(p, ".adf"), img));
    REQUIRE(load(p.release / "stage/work/Examples.info", staged));
    REQUIRE(wbicon_read(staged.data(), staged.size(), &icon, err, sizeof err) == 0);
    REQUIRE(icon.image[1] != nullptr);
    free(icon.image[1]);
    icon.image[1] = nullptr;
    icon.image_size[1] = 0;
    REQUIRE(wbicon_write(&icon, &out, &size) == 0);
    wbicon_free(&icon);
    REQUIRE(hdf_open(&h, img.data(), img.size(), err, sizeof err) == 0);
    REQUIRE(hdf_write(&h, "Examples.info", out, size, err, sizeof err) == 0);
    hdf_close(&h);
    free(out);
    REQUIRE(save(copy, img));
    report(check_packages(p, copy, pkg(p, "-extras.adf"), pkg(p, ".lha")));
}

// a work disk whose Examples/hello.bb2 holds another example
TEST_CASE("broken: another example as hello on the work disk", "[.broken-example]")
{
    paths p = prepared();
    bytes img, other;
    struct hdf h;
    char err[300];
    fs::path copy = p.work / "broken-example.adf";

    REQUIRE(load(pkg(p, ".adf"), img));
    REQUIRE(load(p.examples / "strings.bb2", other));
    REQUIRE(hdf_open(&h, img.data(), img.size(), err, sizeof err) == 0);
    REQUIRE(hdf_write(&h, "Examples/hello.bb2", other.data(), other.size(), err, sizeof err) == 0);
    hdf_close(&h);
    REQUIRE(save(copy, img));
    report(check_packages(p, copy, pkg(p, "-extras.adf"), pkg(p, ".lha")));
}

// an archive without Blitz2/ted
TEST_CASE("broken: an archive without ted", "[.broken-lha]")
{
    paths p = prepared();
    fs::path copy = p.work / "broken.lha";

    fs::copy_file(pkg(p, ".lha"), copy, fs::copy_options::overwrite_existing);
    REQUIRE(std::system((q(p.lha) + " dq " + q(copy) + " Blitz2/ted >/dev/null 2>&1").c_str()) == 0);
    report(check_packages(p, pkg(p, ".adf"), pkg(p, "-extras.adf"), copy));
}
