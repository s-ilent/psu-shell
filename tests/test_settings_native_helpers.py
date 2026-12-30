"""Host failure injection for the actual settings BCrypt and UTF wrappers.

Mock only the Win32 API boundary; real Windows crypto and Unicode conversion
remain part of native acceptance. No game files or SDK required here.
"""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import os
import shlex
import subprocess
import tempfile

ROOT = _REPO_ROOT
WINDOWS = r'''
#pragma once
#include <cstdint>
using DWORD = std::uint32_t;
using ULONG = std::uint32_t;
using PUCHAR = unsigned char*;
#define CP_UTF8 65001
#define MB_ERR_INVALID_CHARS 8
#define WC_ERR_INVALID_CHARS 128
int MultiByteToWideChar(unsigned, unsigned, const char*, int, wchar_t*, int);
int WideCharToMultiByte(unsigned, unsigned, const wchar_t*, int, char*, int, const char*, int*);
'''
BCRYPT = r'''
#pragma once
#include "windows.h"
using BCRYPT_ALG_HANDLE = void*;
using BCRYPT_HASH_HANDLE = void*;
#define BCRYPT_SHA256_ALGORITHM L"SHA256"
#define BCRYPT_OBJECT_LENGTH L"ObjectLength"
int BCryptOpenAlgorithmProvider(BCRYPT_ALG_HANDLE*, const wchar_t*, const wchar_t*, ULONG);
int BCryptCloseAlgorithmProvider(BCRYPT_ALG_HANDLE, ULONG);
int BCryptGetProperty(void*, const wchar_t*, PUCHAR, ULONG, ULONG*, ULONG);
int BCryptCreateHash(BCRYPT_ALG_HANDLE, BCRYPT_HASH_HANDLE*, PUCHAR, ULONG, PUCHAR, ULONG, ULONG);
int BCryptDestroyHash(BCRYPT_HASH_HANDLE);
int BCryptHashData(BCRYPT_HASH_HANDLE, PUCHAR, ULONG, ULONG);
int BCryptFinishHash(BCRYPT_HASH_HANDLE, PUCHAR, ULONG, ULONG);
'''
TEST = r'''
#include <cassert>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <cstring>
#include <iostream>
#include "settings/sha256_win32.h"
#include "settings/win32_text.h"

static int fault, opened, closed, created, destroyed, finished;
static unsigned char* backing;
static int algorithm_token, hash_token;
int BCryptOpenAlgorithmProvider(BCRYPT_ALG_HANDLE* out, const wchar_t*, const wchar_t*, ULONG)
{
    if (fault == 1) return -1;
    ++opened; *out = &algorithm_token; return 0;
}
int BCryptCloseAlgorithmProvider(BCRYPT_ALG_HANDLE h, ULONG)
{
    HOST_CHECK(h == &algorithm_token && created == destroyed);
    ++closed; return 0;
}
int BCryptGetProperty(void* h, const wchar_t*, PUCHAR out, ULONG size, ULONG* got, ULONG)
{
    HOST_CHECK(h == &algorithm_token && size == 4);
    if (fault == 2) return -1;
    DWORD n = fault == 4 ? 0 : 16;
    std::memcpy(out, &n, sizeof(n)); *got = fault == 3 ? 3 : 4; return 0;
}
int BCryptCreateHash(BCRYPT_ALG_HANDLE h, BCRYPT_HASH_HANDLE* out, PUCHAR object,
                     ULONG size, PUCHAR, ULONG, ULONG)
{
    HOST_CHECK(h == &algorithm_token && size == 16);
    if (fault == 5) return -1;
    backing = object; backing[0] = 42; ++created; *out = &hash_token; return 0;
}
int BCryptDestroyHash(BCRYPT_HASH_HANDLE h)
{
    // Under ASan this checks that object storage still exists during release.
    HOST_CHECK(h == &hash_token && backing[0] == 42 && closed == 0);
    ++destroyed; backing = nullptr; return 0;
}
int BCryptHashData(BCRYPT_HASH_HANDLE h, PUCHAR data, ULONG size, ULONG)
{
    HOST_CHECK(h == &hash_token && size == 3 && std::memcmp(data, "a\0b", 3) == 0);
    return fault == 6 ? -1 : 0;
}
int BCryptFinishHash(BCRYPT_HASH_HANDLE h, PUCHAR digest, ULONG size, ULONG)
{
    HOST_CHECK(h == &hash_token && size == 32);
    ++finished;
    if (fault == 7) return -1;
    for (ULONG i = 0; i < size; ++i) digest[i] = static_cast<unsigned char>(i);
    return 0;
}
static int text_fault, text_calls;
int MultiByteToWideChar(unsigned cp, unsigned flags, const char* input, int size, wchar_t* out, int n)
{
    HOST_CHECK(cp == CP_UTF8 && flags == MB_ERR_INVALID_CHARS && size == 3);
    ++text_calls;
    if (!out) return text_fault == 1 ? 0 : 3;
    HOST_CHECK(n == 3);
    if (text_fault == 2) return 0;
    if (text_fault == 3) return 2;
    for (int i = 0; i < n; ++i) out[i] = static_cast<unsigned char>(input[i]);
    return n;
}
int WideCharToMultiByte(unsigned cp, unsigned flags, const wchar_t* input, int size, char* out,
                        int n, const char*, int*)
{
    HOST_CHECK(cp == CP_UTF8 && flags == WC_ERR_INVALID_CHARS && size == 3);
    ++text_calls;
    if (!out) return text_fault == 1 ? 0 : 3;
    HOST_CHECK(n == 3);
    if (text_fault == 2) return 0;
    if (text_fault == 3) return 2;
    for (int i = 0; i < n; ++i) out[i] = static_cast<char>(input[i]);
    return n;
}
int main()
{
    for (fault = 0; fault <= 7; ++fault)
    {
        opened = closed = created = destroyed = finished = 0;
        bool threw = false;
        try {
            const auto digest = psuset::sha256(std::string_view("a\0b", 3));
            HOST_CHECK(digest == "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f");
        } catch (const std::runtime_error&) { threw = true; }
        HOST_CHECK(threw == (fault != 0));
        HOST_CHECK(opened == (fault != 1) && opened == closed);
        HOST_CHECK(created == (fault == 0 || fault >= 6) && created == destroyed);
        HOST_CHECK(finished == (fault == 0 || fault == 7));
    }
    const std::string narrow("a\0b", 3);
    const std::wstring unicode(L"a\0b", 3);
    for (text_fault = 0; text_fault <= 3; ++text_fault)
    {
        text_calls = 0;
        bool wide_threw = false, utf8_threw = false;
        try { HOST_CHECK(wide(narrow) == unicode); } catch (const std::runtime_error&) { wide_threw = true; }
        try { HOST_CHECK(utf8(unicode) == narrow); } catch (const std::runtime_error&) { utf8_threw = true; }
        HOST_CHECK(wide_threw == (text_fault != 0) && utf8_threw == (text_fault != 0));
        HOST_CHECK(text_calls == (text_fault == 1 ? 2 : 4));
    }
    text_calls = 0;
    HOST_CHECK(wide("").empty() && utf8(L"").empty() && text_calls == 0);
    std::cout << "Settings native helpers: 8 hash paths, 8 conversion paths and empty input PASS\n";
}
'''
with tempfile.TemporaryDirectory() as directory:
    path = Path(directory)
    (path / 'windows.h').write_text(WINDOWS)
    (path / 'bcrypt.h').write_text(BCRYPT)
    (path / 'test.cpp').write_text(TEST)
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                    *shlex.split(os.environ.get('CXXFLAGS', '')), '-I', str(path), '-I', str(ROOT),
                    str(path / 'test.cpp'), '-o', str(path / 'test')], check=True)
    subprocess.run([str(path / 'test')], check=True)

# Pure UI scheduling policy; no Windows mock or SDK needed.
with tempfile.TemporaryDirectory() as directory:
    exe = Path(directory) / 'frame_pacer'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                    *shlex.split(os.environ.get('CXXFLAGS', '')), str(ROOT / 'tests/test_settings_frame_pacer.cpp'),
                    '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)

with tempfile.TemporaryDirectory() as directory:
    exe = Path(directory) / 'stream_bytes'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                    *shlex.split(os.environ.get('CXXFLAGS', '')), str(ROOT / 'tests/test_settings_stream_bytes.cpp'),
                    '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)

with tempfile.TemporaryDirectory() as directory:
    exe = Path(directory) / 'config_snapshot'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                    *shlex.split(os.environ.get('CXXFLAGS', '')), str(ROOT / 'tests/test_settings_config_snapshot.cpp'),
                    '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)

with tempfile.TemporaryDirectory() as directory:
    exe = Path(directory) / 'keyboard_listen'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                    *shlex.split(os.environ.get('CXXFLAGS', '')), str(ROOT / 'tests/test_settings_keyboard_listen.cpp'),
                    '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)

with tempfile.TemporaryDirectory() as directory:
    exe = Path(directory) / 'settings_search'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                    *shlex.split(os.environ.get('CXXFLAGS', '')), str(ROOT / 'tests/settings_search.cpp'),
                    '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)

with tempfile.TemporaryDirectory() as directory:
    exe = Path(directory) / 'monitor_modes'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                    *shlex.split(os.environ.get('CXXFLAGS', '')), str(ROOT / 'tests/monitor_modes.cpp'),
                    '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)

with tempfile.TemporaryDirectory() as directory:
    exe = Path(directory) / 'settings_edit_workflow'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                    *shlex.split(os.environ.get('CXXFLAGS', '')), str(ROOT / 'tests/settings_edit_workflow.cpp'),
                    '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)

with tempfile.TemporaryDirectory() as directory:
    exe = Path(directory) / 'settings_change_review'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                    *shlex.split(os.environ.get('CXXFLAGS', '')), str(ROOT / 'tests/settings_change_review.cpp'),
                    '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)

with tempfile.TemporaryDirectory() as directory:
    exe = Path(directory) / 'settings_departure'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                    *shlex.split(os.environ.get('CXXFLAGS', '')), str(ROOT / 'tests/test_settings_departure.cpp'),
                    '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)

with tempfile.TemporaryDirectory() as directory:
    exe = Path(directory) / 'settings_display_preview'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                    *shlex.split(os.environ.get('CXXFLAGS', '')), str(ROOT / 'tests/test_settings_display_preview.cpp'),
                    '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
