// The add-ons a game has loaded (DLC, Steam Workshop items) as two games compare them - shared by the game module
// (content.cpp, session.cpp, ui.cpp) and the join launcher (joiner.h, mp_join.exe). What they are for: content.cpp.
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#include "protocol.h"

struct ContentList {
    std::vector<ContentEntry> e;        // sorted by key
    unsigned hash = 0;                  // content_list_hash(e); 0: not known
    bool battle = false;                // the list of a battle program (after what it has left out)
    // a list being received in pieces
    std::vector<ContentEntry> in;
    std::vector<char> in_have;
    unsigned in_list = 0;
};

// The hash of a list: of its keys and hashes, in order (never 0).
inline unsigned content_list_hash(const std::vector<ContentEntry> &e)
{
    unsigned h = 2166136261u;
    for (const ContentEntry &c : e) {
        unsigned w[2] = { c.key, c.hash };
        const unsigned char *p = (const unsigned char *)w;
        for (int i = 0; i < 8; i++) h = (h ^ p[i]) * 16777619u;
    }
    h ^= (unsigned)e.size() * 0x9e3779b9u;
    return h ? h : 1;
}

// The datagrams that carry a list (sizes[i]: how many bytes of out[i] to send).
inline void content_packets(const ContentList &l, unsigned player, std::vector<ContentPacket> &out, std::vector<int> &sizes)
{
    out.clear();
    sizes.clear();
    size_t n = l.e.size() < (size_t)CONTENT_MAX ? l.e.size() : (size_t)CONTENT_MAX;
    for (size_t at = 0; at < n || at == 0; at += CONTENT_PER) {
        ContentPacket p = {};
        p.h = make_head(PKT_CONTENT);
        p.h.flags = l.battle ? 1 : 0;
        p.list = l.hash;
        p.player = player;
        p.total = (unsigned short)n;
        p.first = (unsigned short)at;
        size_t k = n - at < (size_t)CONTENT_PER ? n - at : (size_t)CONTENT_PER;
        p.h.count = (unsigned short)k;
        for (size_t i = 0; i < k; i++) p.e[i] = l.e[at + i];
        out.push_back(p);
        sizes.push_back((int)(offsetof(ContentPacket, e) + k * sizeof(ContentEntry)));
        if (!n) break;
    }
}

// A piece of another game's list. True when a whole list, another than the one held, has come together (then in l).
inline bool content_take(ContentList &l, const unsigned char *data, int size)
{
    if (size < (int)offsetof(ContentPacket, e)) return false;
    const ContentPacket *p = (const ContentPacket *)data;
    unsigned total = p->total, first = p->first, k = p->h.count;
    if (!p->list || total > CONTENT_MAX || k > CONTENT_PER || first + k > total ||
        size < (int)(offsetof(ContentPacket, e) + k * sizeof(ContentEntry))) return false;
    if (l.hash == p->list) return false;                        // (held already)
    if (l.in_list != p->list || l.in.size() != total) {
        l.in.assign(total, ContentEntry());
        l.in_have.assign(total, 0);
        l.in_list = p->list;
    }
    for (unsigned i = 0; i < k; i++) {
        ContentEntry c = p->e[i];
        c.name[sizeof c.name - 1] = 0;
        for (char *q = c.name; *q; q++) if ((unsigned char)*q < 0x20 || (unsigned char)*q >= 0x7f) *q = '?';
        l.in[first + i] = c;
        l.in_have[first + i] = 1;
    }
    for (char have : l.in_have) if (!have) return false;
    if (content_list_hash(l.in) != p->list) { l.in_list = 0; return false; }     // (pieces of two lists)
    l.e.swap(l.in);
    l.hash = p->list;
    l.battle = (p->h.flags & 1) != 0;
    l.in.clear();
    l.in_have.clear();
    l.in_list = 0;
    return true;
}

// Is this add-on (key and files) in the list?
inline bool content_has(const ContentList &l, const ContentEntry &c)
{
    for (const ContentEntry &x : l.e) if (x.key == c.key && x.hash == c.hash) return true;
    return false;
}

// The names of what a has and b has not (with the same files), ", " between them; "" none.
inline std::string content_missing(const ContentList &a, const ContentList &b)
{
    std::string s;
    for (const ContentEntry &c : a.e) {
        if (content_has(b, c)) continue;
        if (!s.empty()) s += ", ";
        s += c.name;
    }
    return s;
}

// MP_CONTENT_ALLOW, the add-ons a battle program may keep: "1;" and per add-on "key:hash," (hexadecimal).
inline std::string content_allow_string(const std::vector<ContentEntry> &e)
{
    std::string s = "1;";
    char t[24];
    for (const ContentEntry &c : e) { sprintf_s(t, "%08x:%08x,", c.key, c.hash); s += t; }
    return s;
}

inline bool content_allow_parse(const char *s, std::vector<ContentEntry> &out)
{
    out.clear();
    if (strncmp(s, "1;", 2)) return false;
    for (const char *p = s + 2; *p && out.size() < CONTENT_MAX;) {
        unsigned k = 0, h = 0;
        int used = 0;
        if (sscanf_s(p, "%8x:%8x,%n", &k, &h, &used) < 2 || used <= 0) break;
        ContentEntry c = {};
        c.key = k;
        c.hash = h;
        out.push_back(c);
        p += used;
    }
    return true;
}
