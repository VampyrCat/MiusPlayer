// Whole files read and written in one go, and the profile the game is set to: the same for the module (session.cpp,
// ui.cpp) and for the command-line joiner.
#pragma once
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

// False: not there, not readable, or empty.
inline bool read_file(const char *path, std::vector<unsigned char> &out)
{
    FILE *f = 0;
    if (fopen_s(&f, path, "rb") || !f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    out.resize(n > 0 ? n : 0);
    size_t got = n > 0 ? fread(out.data(), 1, n, f) : 0;
    fclose(f);
    return got == out.size() && n > 0;
}

// The new file is written beside the old one and takes its place only when it is complete: a full disk leaves the old
// one as it was - an operation's save, the battle about to be played - and not the first half of the new one. A virus
// scanner may hold a new file for a moment: tried for 0.2 s. An old file that a program holds open for good, but lets
// others write to, is written over in its place. False: not written, GetLastError says why.
inline bool write_file(const char *path, const void *data, size_t size)
{
    std::string fresh = std::string(path) + ".mp_new";
    FILE *f = 0;
    if (fopen_s(&f, fresh.c_str(), "wb") || !f) return false;
    bool whole = fwrite(data, 1, size, f) == size;
    whole = fclose(f) == 0 && whole;
    DWORD why = whole ? 0 : GetLastError();
    for (int i = 0; whole && i < 10; i++) {
        if (MoveFileExA(fresh.c_str(), path, MOVEFILE_REPLACE_EXISTING)) return true;
        why = GetLastError();
        if (why != ERROR_SHARING_VIOLATION && why != ERROR_ACCESS_DENIED) break;
        Sleep(20);
    }
    bool held = whole && (why == ERROR_SHARING_VIOLATION || why == ERROR_ACCESS_DENIED);
    if (held && CopyFileA(fresh.c_str(), path, FALSE)) { DeleteFileA(fresh.c_str()); return true; }
    DeleteFileA(fresh.c_str());
    SetLastError(why);
    return false;
}

inline bool write_file(const char *path, const std::vector<unsigned char> &data) { return write_file(path, data.data(), data.size()); }

// A value of users\profiles\cur_profile.engcfg ("<key> = <value>;"), up to its line's end; false when it is not there.
inline bool profile_value(const char *root, const char *key, char *out, size_t size)
{
    char text[512] = "";
    FILE *f = 0;
    if (fopen_s(&f, (std::string(root) + "\\users\\profiles\\cur_profile.engcfg").c_str(), "rb") || !f) return false;
    text[fread(text, 1, sizeof text - 1, f)] = 0;
    fclose(f);
    const char *p = strstr(text, key);
    if (!p || !(p = strchr(p, '='))) return false;
    for (p++; *p == ' ' || *p == '\t'; p++) {}
    size_t n = strcspn(p, ";\r\n");
    if (!n || n >= size) return false;
    memcpy(out, p, n);
    out[n] = 0;
    return true;
}
