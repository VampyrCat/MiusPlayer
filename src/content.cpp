// The add-ons both games load must be the same ones.
//
// An add-on is a folder of the game's data with archives of its own: a DLC (data\addons\op_victory, data\common\ma_raid, data\an87
// ...) or a Steam Workshop item (data\common\<GUID>). Steam installs a DLC's files for its owners only, and every player has the
// Workshop items he has subscribed to. Each loaded add-on registers its descriptions (units, weapons, ammunition, sounds, effects)
// with the object manager, in the order the archives are opened - so another set of add-ons numbers nearly every description
// differently and gives the models other render handles. Between two such games (a tester's battle, 2026-12-13: 2444
// descriptions in the host's game, 2432 in the other) xlate.cpp's matching puts most descriptions in the wrong place - the joining
// game refused every one of the host's 5855 shots ("ammunition or unit not matched": no gunfire, no tracers, no smoke) - and
// state.cpp loads no unit state ("render handles differ": units are followed by their position alone, jumping).
//
// So every game tells the others which add-ons it has (PKT_CONTENT, content.h), and a battle program leaves out, before the
// engine opens any archive, those that another player of the battle does not have:
//   - the host's lobby (menu or map program) puts the add-ons every player in it has in MP_CONTENT_ALLOW, which the host's battle
//     program inherits;
//   - a joining game is given the host's battle program's own list (joiner.h) and puts it in MP_CONTENT_ALLOW for its battle
//     program;
//   - the battle program (content_startup, called when the engine makes this object - after the code modules are loaded, before
//     "objman open_arcs") takes every other add-on out of the engine's list of search paths. An add-on the battle itself names
//     (its map, its campaign) is kept - leaving it out would break the battle in this game too.
// Then both battles have the same add-ons, number everything alike, and have the same render handles. The lobby says what
// differs; a battle whose games still differ says so in its banner. MP_CONTENT_ALIGN=0: nothing is left out (as up to 2026-12).
// Menus and map programs load everything as always, and so does every battle that is not multiplayer (MP_ROLE not set).
// Tests: MP_TEST_CONTENT_HIDE=<folder>,<folder>... - this program behaves as if those add-ons were not installed (any program).
//
// h_arcman, the object manager's archive manager (base_shell; IDA public_beta-26834468: constructor sub_18000D020, vtable
// +0xace38; 26986554: sub_18000D210, +0xb34a8; 2024 builds +0x4cf28), at objman +0xb88 (2024) / +0xb90 (26834468) / +0xbe0 (26986554 and
// 27507235: +0xb3348; 2.8.9 had +0xb90 there, so it left nothing out on 26986554) - objman's getter is "lea rax, [rcx+0xbe0]; ret":
//   +0xe0  the search paths' text, one after another (a char buffer: begin, end, capacity)
//   +0xf8  a vector of u32, where each search path begins in that text (begin +0xf8, end +0x100, capacity +0x108)
//   slot 32 makes the list (objman start-up, "load_add_paths" and "paths", before the code modules are loaded): per row of the
//          game's path table a folder of the data - an add-on's "<folder>\shared\" when "<folder>\desc.addpack" is there, a content
//          folder's "shared\" and "loc_<language>\" (sub_18008D4A0, sub_18008D3E0, sub_18008D1D0 in 26834468)
//   slot 33 the number of search paths, (end - begin) >> 2; slot 35 search path i and a name, "%s%s"
//   slot 0  opens the archives of every search path - "objman open_arcs", after the objects are made (sub_180089F90)
// Leaving an add-on out is taking its search paths out of the vector (its text stays where it is).
#include "common.h"
#include "build.h"
#include "content.h"
#include <ctype.h>
#include <io.h>
#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>

// (an environment variable as a number; def when it is not set)
static int env_int(const char *name, int def)
{
    char v[32];
    DWORD n = GetEnvironmentVariableA(name, v, sizeof v);
    return n && n < sizeof v ? atoi(v) : def;
}

static ContentList g_local;             // this program's add-ons (after what it has left out)
static int g_left_out, g_kept_needed;   // add-ons this battle program has left out / kept because the battle names them
static char g_root_dir[MAX_PATH];

// ---------------------------------------------------------------- the engine's list of search paths
static const unsigned char k_count_code[] = { 0x48, 0x8b, 0x81, 0x00, 0x01, 0x00, 0x00, 0x48, 0x2b, 0x81, 0xf8, 0x00, 0x00, 0x00,
                                              0x48, 0xc1, 0xf8, 0x02, 0xc3 };      // mov rax,[rcx+100h]; sub rax,[rcx+0F8h]; sar rax,2; ret

static char *arcman(ObjMan *om)
{
    char *shell = build_module("base_shell.codelib");
    if (!shell || !om) return 0;
    char *a = (char *)om + BF(0xb88, 0xb90, 0xbe0);
    if (readable_span(a, 0x110) < 0x110) return 0;
    void **vt = *(void ***)a;
    if ((char *)vt != shell + BV(0x4cf28, 0x4cf28, 0xace38, 0xb3348) || readable_span(vt, 36 * 8) < 36 * 8) return 0;
    const unsigned char *count = (const unsigned char *)vt[33];
    if (readable_span(count, sizeof k_count_code) < sizeof k_count_code || memcmp(count, k_count_code, sizeof k_count_code)) return 0;
    return a;
}

struct ArcPaths { char *pool, *pool_end; u32 *begin, *end; };

static bool arc_paths(char *a, ArcPaths &p, std::vector<std::string> &out)
{
    p.pool = *(char **)(a + 0xe0);
    p.pool_end = *(char **)(a + 0xe8);
    p.begin = *(u32 **)(a + 0xf8);
    p.end = *(u32 **)(a + 0x100);
    if (!p.begin || p.end < p.begin || p.end - p.begin > 512 || !p.pool || p.pool_end < p.pool || p.pool_end - p.pool > (1 << 20)) return false;
    size_t n = p.end - p.begin, size = p.pool_end - p.pool;
    if (readable_span(p.begin, n * 4) < n * 4 || readable_span(p.pool, size) < size) return false;
    for (size_t i = 0; i < n; i++) {
        if (p.begin[i] >= size) return false;
        const char *s = p.pool + p.begin[i];
        size_t k = strnlen(s, size - p.begin[i]);
        if (k == size - p.begin[i]) return false;
        for (size_t j = 0; j < k; j++) if ((unsigned char)s[j] < 0x20 || (unsigned char)s[j] >= 0x7f) return false;
        out.push_back(std::string(s, k));
    }
    return true;
}

// ---------------------------------------------------------------- add-ons
struct Pkg {
    std::string key;                    // "data\addons\op_victory" (lower case, from the game's folder)
    std::vector<size_t> paths;          // its search paths
    ContentEntry c;
    bool hidden, dropped, needed;
};

static std::string lower(std::string s)
{
    for (char &c : s) { c = (char)tolower((unsigned char)c); if (c == '/') c = '\\'; }
    return s;
}

// The add-on a search path belongs to ("" the game's own content, or not a folder of its data).
static std::string package_of(const std::string &path)
{
    std::string s = lower(path), root = lower(g_root_dir) + "\\";
    if (s.compare(0, root.size(), root) == 0) s.erase(0, root.size());
    while (s.size() > 2 && s[0] == '.' && s[1] == '\\') s.erase(0, 2);
    while (!s.empty() && s.back() == '\\') s.pop_back();
    if (s.compare(0, 5, "data\\")) return "";
    size_t cut = s.rfind('\\');
    std::string last = s.substr(cut + 1);
    if (last != "shared" && last.compare(0, 4, "loc_")) return "";
    s.erase(cut);
    if (s == "data" || s == "data\\common") return "";        // (the game's own)
    return s;
}

static u32 fnv_text(u32 h, const char *s, size_t n)
{
    for (size_t i = 0; i < n; i++) h = (h ^ (unsigned char)s[i]) * 16777619u;
    return h;
}

// Its files' names and sizes (under shared\, every folder), and its desc.addpack.
static void files_of(const std::string &dir, const std::string &rel, std::vector<std::string> &out, int depth)
{
    WIN32_FIND_DATAA f;
    HANDLE h = FindFirstFileA((dir + "\\*").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (!strcmp(f.cFileName, ".") || !strcmp(f.cFileName, "..")) continue;
        std::string name = rel.empty() ? std::string(f.cFileName) : rel + "\\" + f.cFileName;
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (depth < 6 && out.size() < 20000) files_of(dir + "\\" + f.cFileName, name, out, depth + 1);
        } else {
            char t[40];
            sprintf_s(t, "|%llu", ((unsigned long long)f.nFileSizeHigh << 32) | f.nFileSizeLow);
            out.push_back(lower(name) + t);
        }
    } while (FindNextFileA(h, &f));
    FindClose(h);
}

static u32 package_hash(const std::string &key)
{
    std::string dir = std::string(g_root_dir) + "\\" + key;
    std::vector<std::string> files;
    files_of(dir + "\\shared", "", files, 0);
    std::sort(files.begin(), files.end());
    u32 h = 2166136261u;
    for (const std::string &f : files) h = fnv_text(h, f.c_str(), f.size() + 1);
    FILE *f = 0;
    if (!fopen_s(&f, (dir + "\\desc.addpack").c_str(), "rb") && f) {
        char buf[4096];
        size_t n;
        while ((n = fread(buf, 1, sizeof buf, f)) > 0) h = fnv_text(h, buf, n);
        fclose(f);
    }
    return h ? h : 1;
}

// What it is called: the name in its desc.addpack ("Smoother MG42"); an official one's ("ma_raid_desc") is replaced by the text
// the file has for it ("DLC Raid"); without a desc.addpack, the folder's name.
static void package_name(const std::string &key, char *out, size_t size)
{
    std::string folder = key.substr(key.rfind('\\') + 1);
    strncpy_s(out, size, folder.c_str(), _TRUNCATE);
    FILE *f = 0;
    if (fopen_s(&f, (std::string(g_root_dir) + "\\" + key + "\\desc.addpack").c_str(), "rb") || !f) return;
    std::vector<char> d(65536);
    d.resize(fread(d.data(), 1, d.size(), f));
    fclose(f);
    if (d.size() < 0x70 || memcmp(d.data(), "AZCF", 4)) return;
    char name[0x4c + 1] = {};
    memcpy(name, d.data() + 0x20, 0x4c);
    size_t n = strlen(name);
    bool plain = n >= 3;
    for (size_t i = 0; i < n; i++) if ((unsigned char)name[i] < 0x20 || (unsigned char)name[i] >= 0x7f) plain = false;
    if (plain && !(n > 5 && !_stricmp(name + n - 5, "_desc"))) { strncpy_s(out, size, name, _TRUNCATE); return; }
    for (size_t i = 0; i + 4 < d.size(); i++) {
        if (memcmp(d.data() + i, "DLC ", 4) || (i && d[i - 1])) continue;
        size_t k = i;
        while (k < d.size() && d[k] && (unsigned char)d[k] >= 0x20 && (unsigned char)d[k] < 0x7f) k++;
        if (k < d.size() && !d[k] && k - i > 4) { std::string t(d.data() + i, k - i); strncpy_s(out, size, t.c_str(), _TRUNCATE); return; }
    }
}

// What the battle names (its description, the other files on the command line, its operation): the add-ons it needs.
static std::string battle_text(void)
{
    std::string text = lower(GetCommandLineA());
    std::vector<std::string> files = { "data\\common\\shared\\config\\tacgame_image.cfgpack" };
    std::string cmd = GetCommandLineA();
    for (size_t at = 0; (at = lower(cmd).find(".cfgpack", at)) != std::string::npos; at += 8) {
        size_t b = cmd.find_last_of(", \"", at);
        std::string f = cmd.substr(b == std::string::npos ? 0 : b + 1, at + 8 - (b == std::string::npos ? 0 : b + 1));
        if (!f.empty()) files.push_back(f);
    }
    for (const std::string &rel : files) {
        FILE *f = 0;
        std::string path = rel.size() > 2 && rel[1] == ':' ? rel : std::string(g_root_dir) + "\\" + rel;
        if (fopen_s(&f, path.c_str(), "rb") || !f) continue;
        long long size = _filelengthi64(_fileno(f));
        std::vector<char> d(size > 0 && size < (64ll << 20) ? (size_t)size : 0);
        if (!d.empty()) d.resize(fread(d.data(), 1, d.size(), f));
        fclose(f);
        text += "\n";
        text += lower(std::string(d.data(), d.size()));
    }
    return text;
}

static bool battle_needs(const std::string &text, const std::string &key)
{
    if (text.find(key + "\\") != std::string::npos) return true;
    // its campaigns: "<campaign>:<operation>" on the command line
    WIN32_FIND_DATAA f;
    HANDLE h = FindFirstFileA((std::string(g_root_dir) + "\\" + key + "\\shared\\camps\\*").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool found = false;
    do {
        if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || f.cFileName[0] == '.') continue;
        std::string camp = lower(f.cFileName);
        if (camp == "qb") continue;
        for (const char *sep : { ":", "\\" }) {
            size_t at = text.find(camp + sep);
            if (at != std::string::npos && (!at || !isalnum((unsigned char)text[at - 1]) && text[at - 1] != '_')) found = true;
        }
    } while (!found && FindNextFileA(h, &f));
    FindClose(h);
    return found;
}

// Called when the engine makes this object (basic_network.cpp network_create): before any archive is opened.
void content_startup(ObjMan *om)
{
    static bool done;
    if (done) return;
    done = true;
    DWORD t0 = GetTickCount();
    strcpy_s(g_root_dir, g_out_dir);
    if (char *s = strrchr(g_root_dir, '\\')) *s = 0;
    char *a = arcman(om);
    ArcPaths ap;
    std::vector<std::string> paths;
    if (!a || !arc_paths(a, ap, paths)) {
        mp_log("content: the engine's list of search paths not found - the add-ons are not compared");
        return;
    }
    std::vector<Pkg> pk;
    for (size_t i = 0; i < paths.size(); i++) {
        std::string key = package_of(paths[i]);
        if (key.empty()) continue;
        auto it = std::find_if(pk.begin(), pk.end(), [&](const Pkg &p) { return p.key == key; });
        if (it == pk.end()) { pk.push_back(Pkg()); it = pk.end() - 1; it->key = key; }
        it->paths.push_back(i);
    }
    for (Pkg &p : pk) {
        memset(&p.c, 0, sizeof p.c);
        p.c.key = fnv_text(2166136261u, p.key.c_str(), p.key.size());
        p.c.hash = package_hash(p.key);
        package_name(p.key, p.c.name, sizeof p.c.name);
        p.hidden = p.dropped = p.needed = false;
    }
    // tests: add-ons this game behaves as if it had not
    char hide[1024];
    if (GetEnvironmentVariableA("MP_TEST_CONTENT_HIDE", hide, sizeof hide) && hide[0])
        for (Pkg &p : pk) {
            std::string h = "," + lower(hide) + ",", folder = p.key.substr(p.key.rfind('\\') + 1);
            if (h.find("," + folder + ",") != std::string::npos || h.find("," + p.key + ",") != std::string::npos) p.hidden = true;
        }
    // a multiplayer battle: what another player of it has not
    char role[16] = "", allow_s[8192] = "";
    std::vector<ContentEntry> allow;
    bool battle = !strcmp(g_program, "tacgame"), mp = GetEnvironmentVariableA("MP_ROLE", role, sizeof role) && (!_stricmp(role, "host") || !_stricmp(role, "join"));
    bool aligning = battle && mp && env_int("MP_CONTENT_ALIGN", 1) != 0 &&
                    GetEnvironmentVariableA("MP_CONTENT_ALLOW", allow_s, sizeof allow_s) < sizeof allow_s && content_allow_parse(allow_s, allow);
    if (aligning) {
        std::string text;
        for (Pkg &p : pk) {
            if (p.hidden) continue;
            bool ok = false;
            for (const ContentEntry &c : allow) if (c.key == p.c.key && c.hash == p.c.hash) ok = true;
            if (ok) continue;
            if (text.empty()) text = battle_text();
            if (battle_needs(text, p.key)) { p.needed = true; g_kept_needed++; continue; }
            p.dropped = true;
        }
    }
    // out of the engine's list
    std::vector<char> out(paths.size(), 0);
    for (const Pkg &p : pk) if (p.hidden || p.dropped) for (size_t i : p.paths) out[i] = 1;
    size_t w = 0;
    for (size_t i = 0; i < paths.size(); i++) if (!out[i]) ap.begin[w++] = ap.begin[i];
    if (w < paths.size()) *(u32 **)(a + 0x100) = ap.begin + w;
    // the list the others are told
    g_local.e.clear();
    for (const Pkg &p : pk) if (!p.hidden && !p.dropped) g_local.e.push_back(p.c);
    std::sort(g_local.e.begin(), g_local.e.end(), [](const ContentEntry &x, const ContentEntry &y) { return x.key < y.key; });
    g_local.hash = content_list_hash(g_local.e);
    g_local.battle = battle;
    for (const Pkg &p : pk) g_left_out += p.dropped ? 1 : 0;
    mp_log("content: %zu search paths, %zu add-ons%s - list %08x (%lu ms)", paths.size(), pk.size(),
           aligning ? " (a multiplayer battle: those another player has not are left out)" : mp && battle ? " (MP_CONTENT_ALLOW not set: all kept)" : "",
           g_local.hash, GetTickCount() - t0);
    for (size_t i = 0; i < paths.size(); i++) mp_log("content:   path %zu  %s%s", i, paths[i].c_str(), out[i] ? "   - LEFT OUT" : "");
    for (const Pkg &p : pk)
        mp_log("content:   %-44s %08x:%08x  %s%s", p.key.c_str(), p.c.key, p.c.hash, p.c.name,
               p.hidden ? "   - hidden (MP_TEST_CONTENT_HIDE)" : p.dropped ? "   - LEFT OUT: another player has not got it" :
               p.needed ? "   - another player has not got it, KEPT: this battle needs it" : "");
}

const ContentList &content_local(void) { return g_local; }
int content_left_out(void) { return g_left_out; }
int content_kept_needed(void) { return g_kept_needed; }

// ---------------------------------------------------------------- the battle: do the games still differ?
static char g_differ_name[24];
static bool g_differ, g_differ_said;

// A Hello's / Welcome's hash of the other game's list (0: not known).
void content_compare(u32 theirs, const char *name)
{
    if (!theirs || !g_local.hash || theirs == g_local.hash) return;
    g_differ = true;
    strncpy_s(g_differ_name, name && *name ? name : "the other player", _TRUNCATE);
    if (!g_differ_said) {
        g_differ_said = true;
        mp_log("content: %s's game has other add-ons (list %08x, this game's %08x) - descriptions and render handles will differ",
               g_differ_name, theirs, g_local.hash);
    }
}

bool content_differ(void) { return g_differ; }

// ---------------------------------------------------------------- host: each player's list, by his number (Hello.player)
static std::unordered_map<u32, ContentList> g_theirs;

void content_take_from(const unsigned char *data, int size)
{
    if (size < (int)offsetof(ContentPacket, e)) return;
    u32 player = ((const ContentPacket *)data)->player;
    if (!player || (g_theirs.size() >= 32 && !g_theirs.count(player))) return;
    ContentList &l = g_theirs[player];
    if (content_take(l, data, size)) mp_log("content: player %08x's list of add-ons arrived (%zu, list %08x%s)", player, l.e.size(), l.hash, l.battle ? ", a battle's" : "");
}

u32 content_held(u32 player)
{
    auto it = g_theirs.find(player);
    return it == g_theirs.end() ? 0 : it->second.hash;
}

const ContentList *content_of(u32 player)
{
    auto it = g_theirs.find(player);
    return it == g_theirs.end() || !it->second.hash ? 0 : &it->second;
}
