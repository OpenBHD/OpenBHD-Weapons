#pragma once
#include <windows.h>
#include <bcrypt.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using fs::path;
using std::string;
using std::vector;
using std::wstring;
static void check(bool ok, const wstring &message) {
    if (!ok)
        throw message;
}

static string readFile(const path &file, unsigned offset = 0, unsigned size = 0) {
    std::ifstream in(file, std::ios::binary);
    check(bool(in), L"Cannot open " + file.filename().wstring() + L". Check the game folder.");
    if (!size) {
        auto len = fs::file_size(file);
        check(len > 0 && len < 64000000, L"Unexpected file size for " + file.filename().wstring());
        size = unsigned(len);
    }
    string data(size, 0);
    in.seekg(offset);
    in.read(data.data(), size);
    check(bool(in), L"Could not read " + file.filename().wstring());
    return data;
}

static void writeFile(const path &file, const string &data) {
    std::ofstream out(file, std::ios::binary);
    out.write(data.data(), data.size());
    out.close();
    check(bool(out),
          L"Could not write " + file.filename().wstring() + L". Check permissions and space.");
}

static void hashCheck(const string &data, const char *expected, const wstring &message) {
    BCRYPT_ALG_HANDLE alg = nullptr;
    check(BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) == 0,
          L"Windows SHA-256 is unavailable.");
    BYTE hash[32];
    auto status =
        BCryptHash(alg, nullptr, 0, (PUCHAR)data.data(), ULONG(data.size()), hash, sizeof hash);
    BCryptCloseAlgorithmProvider(alg, 0);
    char hex[65]{};
    check(status == 0, L"File check failed.");
    for (int i = 0; i < 32; ++i)
        sprintf(hex + 2 * i, "%02x", hash[i]);
    check(strcmp(hex, expected) == 0, message);
}

static void unpack(const path &dest, int id) {
    auto res = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
    check(res != nullptr, L"Missing bundled files.");
    auto p = LockResource(LoadResource(nullptr, res));
    check(p != nullptr, L"Could not load bundled files.");
    writeFile(dest, string(static_cast<const char *>(p), SizeofResource(nullptr, res)));
}

inline wstring lower(wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), ::towlower);
    return s;
}
inline void ordinary(const path &file) {
    auto a = GetFileAttributesW(file.c_str());
    check(a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_REPARSE_POINT),
          L"Links are not supported in mod folders. Check " + file.filename().wstring());
}
inline void sessionCopy(const path &source, const path &dest) {
    fs::copy_file(source, dest);
    // Windows refuses to delete a read-only DLL when the session ends.
    DWORD attrs = GetFileAttributesW(dest.c_str());
    check(attrs != INVALID_FILE_ATTRIBUTES, L"Cannot inspect " + dest.wstring());
    if (attrs & FILE_ATTRIBUTE_READONLY) {
        attrs &= ~FILE_ATTRIBUTE_READONLY;
        check(SetFileAttributesW(dest.c_str(), attrs ? attrs : FILE_ATTRIBUTE_NORMAL),
              L"Cannot clear read-only flag on " + dest.wstring());
    }
}
