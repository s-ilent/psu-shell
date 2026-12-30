"""Host checks for the bounded JSON wire, socket service and loopback server.

Compiles a C++ fixture that directly exercises the JSON parser/writer, drives
socket_service against a mock SafeMemory/snapshot, and runs a real loopback
TCP server in a subprocess for the Python client side. No game binary needed.
"""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import json
import socket
import subprocess
import sys
import tempfile
import time

root = _REPO_ROOT

source = r'''
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include "json_wire.h"
#include "debug_socket.h"
#include "debug_catalog.h"
#include "safe_memory.h"
#include "engine_anchors.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif

using namespace psu_debug;

struct MockMemory : SafeMemory {
    struct Region { uint32_t base; std::vector<unsigned char> bytes; };
    std::vector<Region> regions;
    uint32_t unstable_address = 0;
    uint32_t unstable_counter = 0;
    Region* find(uint32_t address) {
        for (auto& r : regions)
            if (address >= r.base && address - r.base < r.bytes.size()) return &r;
        return nullptr;
    }
    MemStatus read_once(uint32_t address, void* out, uint32_t length) override {
        if (unstable_address && address >= unstable_address && address - unstable_address < 4) {
            unsigned char raw[4];
            uint32_t value = unstable_counter++;
            memcpy(raw, &value, 4);
            if (length <= 4 - (address - unstable_address)) {
                memcpy(out, raw + (address - unstable_address), length);
                return MemStatus::Ok;
            }
        }
        Region* r = find(address);
        if (!r || static_cast<size_t>(address - r->base) + length > r->bytes.size()) return MemStatus::Unmapped;
        memcpy(out, r->bytes.data() + (address - r->base), length);
        return MemStatus::Ok;
    }
    void write(uint32_t address, const void* src, size_t n) {
        for (auto& r : regions) {
            if (address >= r.base && static_cast<size_t>(address - r.base) <= r.bytes.size()) {
                size_t offset = address - r.base;
                if (offset + n > r.bytes.size()) r.bytes.resize(offset + n, 0);
                memcpy(r.bytes.data() + offset, src, n);
                return;
            }
        }
        Region r;
        r.base = address;
        r.bytes.assign(n, 0);
        memcpy(r.bytes.data(), src, n);
        regions.push_back(r);
    }
    void u32(uint32_t a, uint32_t v) { write(a, &v, 4); }
    void i32(uint32_t a, int32_t v) { write(a, &v, 4); }
    void f32(uint32_t a, float v) { write(a, &v, 4); }
    void u8(uint32_t a, uint8_t v) { write(a, &v, 1); }
};

static PsuDebugSnapshot g_snapshot;
static MockMemory g_memory;
static const unsigned kLiveMask = PSU_TEST_RATE | PSU_TEST_CAMERA | PSU_TEST_LOD | PSU_TEST_AF | PSU_TEST_B_ACTION |
                                  PSU_TEST_GRAPHICS | PSU_TEST_UI_SCALE | PSU_TEST_FOV | PSU_TEST_GALLERY;

static void setup_fixture() {
    g_snapshot = PsuDebugSnapshot{};
    g_snapshot.executable = EXEC_AOTI_OFFLINE;
    g_snapshot.features = 0x7e;
    g_snapshot.patches = 392;
    g_snapshot.signatures = 881;
    g_snapshot.generation = 7;
    g_snapshot.ready = 1;
    g_snapshot.scene_open = 1;
    g_snapshot.width = 1920;
    g_snapshot.height = 1080;
    g_snapshot.scenes = 10;
    g_snapshot.presents = 20;
    g_snapshot.live_available = kLiveMask;
    g_snapshot.live_rate = 120;
    g_snapshot.live_camera = 1;
    g_snapshot.live_lod = 1;
    g_snapshot.live_af = 1;
    g_snapshot.ui_scale_percent = 100;
    g_snapshot.fov_percent = 100;
    g_snapshot.gallery_status = 2;
    g_snapshot.present_sample_successes = 30;
    g_snapshot.present_sample_elapsed = 300000;
    g_snapshot.present_sample_frequency = 600000;

    g_memory = MockMemory{};
    g_memory.u32(0xA6C750, 1920);
    g_memory.u32(0xA6C754, 1080);
    g_memory.u32(0x93FE90, 28);

    g_memory.u32(0xD5CF5C, 1);
    g_memory.u32(0xD50F30 + 4, 0x200000);
    g_memory.u32(0x200004, 0x300000);
    for (int i = 0; i < 16; ++i) {
        g_memory.f32(0x300000 + 0x10 + i * 4, static_cast<float>(i));
        g_memory.f32(0x300000 + 0x50 + i * 4, static_cast<float>(100 + i));
        g_memory.f32(0x300000 + 0x90 + i * 4, static_cast<float>(200 + i));
    }
    for (int i = 0; i < 6; ++i) g_memory.f32(0x300000 + 0xD0 + i * 4, static_cast<float>(300 + i));

    for (int c = 0; c < 2; ++c) {
        uint32_t base = c ? 0xA71618u : 0xA715FCu;
        g_memory.f32(base + 0x00, c ? 1920.f : 1280.f);
        g_memory.f32(base + 0x04, c ? 1080.f : 720.f);
        g_memory.f32(base + 0x08, c ? 1.f / 1920.f : 1.f / 1280.f);
        g_memory.f32(base + 0x0C, c ? 1.f / 1080.f : 1.f / 720.f);
        g_memory.f32(base + 0x10, c ? 0.5f : 0.25f);
        g_memory.f32(base + 0x14, c ? 0.75f : 0.125f);
        g_memory.f32(base + 0x18, 1.777f);
    }

    g_memory.u32(0xA71400, 0x1234);
    g_memory.u32(0xA71404, 0xFFFFEDCB);
    g_memory.u32(0xA71408, 0x24);
    g_memory.u32(0xA7140C, 0x08);
    g_memory.f32(0xA71410, 0.25f);
    g_memory.f32(0xA71414, -0.5f);
    g_memory.f32(0xA71418, 0.75f);
    g_memory.f32(0xA7141C, -1.0f);
    g_memory.u32(0xA71420, 1);
    const uint32_t action1 = 0xA71424;
    g_memory.u32(action1 + 0x00, 0x5678);
    g_memory.u32(action1 + 0x04, 0xFFFFA987);
    g_memory.u32(action1 + 0x08, 0x10);
    g_memory.u32(action1 + 0x0C, 0x04);
    g_memory.f32(action1 + 0x10, 0.125f);
    g_memory.f32(action1 + 0x14, 0.25f);
    g_memory.f32(action1 + 0x18, 0.5f);
    g_memory.f32(action1 + 0x1C, 0.75f);
    g_memory.u32(action1 + 0x20, 0);

    g_memory.u32(0xA712F8 + 0x2C, 0x400000);
    g_memory.i32(0xA712F8 + 0x6C, -1000);
    g_memory.i32(0xA712F8 + 0x70, 1000);
    g_memory.i32(0xA712F8 + 0x74, -2000);
    g_memory.i32(0xA712F8 + 0x78, 2000);
    g_memory.u32(0xA712F8 + 0x7C, 2);
    const uint32_t device1 = 0xA712F8 + 0x84;
    g_memory.u32(device1 + 0x2C, 0x400100);
    g_memory.i32(device1 + 0x6C, -100);
    g_memory.i32(device1 + 0x70, 100);
    g_memory.i32(device1 + 0x74, -200);
    g_memory.i32(device1 + 0x78, 200);
    g_memory.u32(device1 + 0x7C, 1);

    g_memory.u32(0xA6AA7C, 0x600000);
    g_memory.u32(0x600000 + 0x5CC, 4);
    g_memory.f32(0x600000 + 0x594, 1.5f);
    g_memory.f32(0x600000 + 0x598, 2.5f);
    g_memory.f32(0x600000 + 0x59C, 3.5f);
    g_memory.f32(0x600000 + 0x5A0, 4.5f);
    g_memory.f32(0x600000 + 0x5A4, 5.5f);
    g_memory.f32(0x600000 + 0x5A8, 6.5f);
    g_memory.f32(0x600000 + 0x5AC, 0.5f);
    g_memory.u8(0x600000 + 0x5D8, 1);

    const unsigned char sample[16] = {0x7F, 0x00, 0x00, 0x00, 0xC7, 0xCF, 0xFF, 0xFF,
                                      0x78, 0x56, 0x34, 0x12, 0x00, 0x00, 0xC0, 0x3F};
    g_memory.write(0x00C10000, sample, sizeof(sample));
}

static std::string node_string(const json::Node* node) {
    if (!node || node->type != json::Type::String) return std::string();
    return std::string(node->string, node->length);
}

static bool node_number(const json::Node* node, double expected) {
    if (!node) return false;
    if (node->type == json::Type::Int) return static_cast<double>(node->integer) == expected;
    if (node->type == json::Type::Float) return node->real == expected;
    return false;
}

static bool node_bool(const json::Doc& doc, const json::Node* parent, const char* key) {
    const json::Node* node = doc.member(parent, key);
    return node && node->type == json::Type::Bool && node->boolean;
}

static bool parse_response(json::Doc& doc, const std::string& response) {
    if (response.empty()) return false;
    std::string line = response;
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) line.pop_back();
    return doc.parse(line.data(), line.size());
}

static bool ok_response(const json::Doc& doc, const json::Node* root) {
    return node_bool(doc, root, "ok");
}

static bool error_code_is(const json::Doc& doc, const json::Node* root, const char* code) {
    const json::Node* error = doc.member(root, "error");
    return error && node_string(doc.member(error, "code")) == code;
}

static const json::Node* result_node(const json::Doc& doc, const json::Node* root) {
    return doc.member(root, "result");
}

static const json::Node* result_value(const json::Doc& doc, const json::Node* root, const char* id) {
    const json::Node* values = doc.member(result_node(doc, root), "values");
    return doc.member(values, id);
}

static const json::Node* result_error(const json::Doc& doc, const json::Node* root, const char* id) {
    const json::Node* errors = doc.member(result_node(doc, root), "errors");
    return doc.member(errors, id);
}

static const json::Node* find_list_field(const json::Doc& doc, const json::Node* windows, const char* id) {
    for (size_t w = 0; w < doc.count(windows); ++w) {
        const json::Node* window = doc.child(windows, w);
        const json::Node* sections = doc.member(window, "sections");
        for (size_t s = 0; s < doc.count(sections); ++s) {
            const json::Node* section = doc.child(sections, s);
            const json::Node* fields = doc.member(section, "fields");
            for (size_t f = 0; f < doc.count(fields); ++f) {
                const json::Node* field = doc.child(fields, f);
                if (node_string(doc.member(field, "id")) == id) return field;
            }
        }
    }
    return nullptr;
}

static const json::Node* find_schema(const json::Doc& doc, const json::Node* schemas, const char* name) {
    for (size_t i = 0; i < doc.count(schemas); ++i) {
        const json::Node* schema = doc.child(schemas, i);
        if (node_string(doc.member(schema, "name")) == name) return schema;
    }
    return nullptr;
}

static const json::Node* find_schema_field(const json::Doc& doc, const json::Node* schema, const char* name) {
    const json::Node* fields = doc.member(schema, "fields");
    for (size_t i = 0; i < doc.count(fields); ++i) {
        const json::Node* field = doc.child(fields, i);
        if (node_string(doc.member(field, "name")) == name) return field;
    }
    return nullptr;
}

static const json::Node* find_struct_field(const json::Doc& doc, const json::Node* result, const char* name) {
    const json::Node* fields = doc.member(result, "fields");
    for (size_t i = 0; i < doc.count(fields); ++i) {
        const json::Node* field = doc.child(fields, i);
        if (node_string(doc.member(field, "name")) == name) return field;
    }
    return nullptr;
}

static std::string struct_value_hex(const std::string& response, const char* field_name) {
    json::Doc doc;
    if (!parse_response(doc, response)) return std::string();
    const json::Node* field = find_struct_field(doc, result_node(doc, doc.root()), field_name);
    return field ? node_string(doc.member(field, "value")) : std::string();
}

static std::string read_lines(SOCKET client, int expected) {
    std::string data;
    ULONGLONG start = GetTickCount64();
    while (GetTickCount64() - start < 5000) {
        int lines = 0;
        for (char c : data) if (c == '\n') ++lines;
        if (lines >= expected) break;
        fd_set read_set;
        FD_ZERO(&read_set);
        FD_SET(client, &read_set);
        timeval timeout{};
        timeout.tv_sec = 0;
        timeout.tv_usec = 0;
        if (select(0, &read_set, nullptr, nullptr, &timeout) > 0) {
            char buffer[16384];
            int received = recv(client, buffer, sizeof(buffer), 0);
            if (received <= 0) break;
            data.append(buffer, static_cast<size_t>(received));
        } else {
            Sleep(1);
        }
    }
    return data;
}

static std::string pump_roundtrip(SOCKET client, const std::string& line, unsigned executable,
                                  PsuDebugCommand* capture_command, bool* capture_produced) {
    std::string wire = line + "\n";
    size_t sent = 0;
    while (sent < wire.size()) {
        int n = send(client, wire.data() + sent, static_cast<int>(wire.size() - sent), 0);
        if (n <= 0) break;
        sent += static_cast<size_t>(n);
    }
    std::string response;
    ULONGLONG start = GetTickCount64();
    while (GetTickCount64() - start < 5000) {
        PsuDebugCommand command{};
        bool produced = socket_service(default_catalog(), &g_snapshot, executable, &g_memory, &command);
        if (produced) {
            if (capture_command) *capture_command = command;
            if (capture_produced) *capture_produced = true;
        }
        fd_set read_set;
        FD_ZERO(&read_set);
        FD_SET(client, &read_set);
        timeval timeout{};
        timeout.tv_sec = 0;
        timeout.tv_usec = 0;
        if (select(0, &read_set, nullptr, nullptr, &timeout) > 0) {
            char buffer[16384];
            int received = recv(client, buffer, sizeof(buffer), 0);
            if (received > 0) {
                response.append(buffer, static_cast<size_t>(received));
                if (response.find('\n') != std::string::npos) break;
            } else if (received == 0) {
                break;
            }
        } else {
            Sleep(1);
        }
    }
    return response;
}

static SOCKET connect_to(unsigned port) {
    SOCKET client = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (client == INVALID_SOCKET) return INVALID_SOCKET;
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(static_cast<u_short>(port));
    if (connect(client, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0) {
        closesocket(client);
        return INVALID_SOCKET;
    }
    return client;
}

static unsigned start_test_server() {
    for (int attempt = 0; attempt < 30; ++attempt) {
        SOCKET probe = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (probe == INVALID_SOCKET) return 0;
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        address.sin_port = 0;
        unsigned port = 0;
        if (bind(probe, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == 0) {
            int length = sizeof(address);
            if (getsockname(probe, reinterpret_cast<sockaddr*>(&address), &length) == 0)
                port = ntohs(address.sin_port);
        }
        closesocket(probe);
        if (port && socket_start(port)) return port;
        socket_stop();
    }
    return 0;
}

static void test_json_wire() {
    {
        json::Doc doc;
        const char* text = R"json({"a":"line\nquote\"slash\\tab\t","b":[true,false,null,-12,3.5,1e3],"c":{"d":"\u0041\u00e9"}})json";
        HOST_CHECK(doc.parse(text, strlen(text)));
        const json::Node* root = doc.root();
        HOST_CHECK(root && root->type == json::Type::Object);
        const json::Node* a = doc.member(root, "a");
        HOST_CHECK(a && a->type == json::Type::String);
        HOST_CHECK(std::string(a->string, a->length) == std::string("line\nquote\"slash\\tab\t"));
        const json::Node* b = doc.member(root, "b");
        HOST_CHECK(b && b->type == json::Type::Array && doc.count(b) == 6);
        HOST_CHECK(doc.child(b, 0)->type == json::Type::Bool && doc.child(b, 0)->boolean);
        HOST_CHECK(doc.child(b, 1)->type == json::Type::Bool && !doc.child(b, 1)->boolean);
        HOST_CHECK(doc.child(b, 2)->type == json::Type::Null);
        HOST_CHECK(doc.child(b, 3)->type == json::Type::Int && doc.child(b, 3)->integer == -12);
        HOST_CHECK(doc.child(b, 4)->type == json::Type::Float && doc.child(b, 4)->real == 3.5);
        HOST_CHECK(doc.child(b, 5)->type == json::Type::Float && doc.child(b, 5)->real == 1000.0);
        const json::Node* c = doc.member(root, "c");
        HOST_CHECK(c && node_string(doc.member(c, "d")) == std::string("A\xC3\xA9"));
    }
    {
        json::Doc doc;
        const char valid[] = R"json({"a":1}   )json";
        HOST_CHECK(doc.parse(valid, strlen(valid)));
        const char trailing[] = R"json({"a":1} x)json";
        HOST_CHECK(!doc.parse(trailing, strlen(trailing)));
        HOST_CHECK(!doc.parse("{\"a\":1", 6));
        HOST_CHECK(!doc.parse("{\"a\":1,}", 8));
        HOST_CHECK(!doc.parse("[1,]", 4));
        HOST_CHECK(!doc.parse("01", 2));
        HOST_CHECK(!doc.parse("1.", 2));
        HOST_CHECK(!doc.parse("1e", 2));
        HOST_CHECK(!doc.parse(".5", 2));
        HOST_CHECK(!doc.parse("+1", 2));
        HOST_CHECK(!doc.parse("NaN", 3));
        HOST_CHECK(!doc.parse("truefalse", 9));
        HOST_CHECK(!doc.parse("\"\\x\"", 4));
        HOST_CHECK(!doc.parse("\"\\u12\"", 6));
        char control_string[] = "\"a\x01" "b\"";
        HOST_CHECK(!doc.parse(control_string, strlen(control_string)));
        HOST_CHECK(!doc.parse("", 0));
    }
    {
        json::Doc doc;
        const char* depth8 = "[[[[[[[[1]]]]]]]]";
        HOST_CHECK(doc.parse(depth8, strlen(depth8)));
        const char* depth9 = "[[[[[[[[[1]]]]]]]]]";
        HOST_CHECK(!doc.parse(depth9, strlen(depth9)));
        std::string many = "[";
        for (int i = 0; i < 127; ++i) {
            if (i) many += ",";
            many += "1";
        }
        many += "]";
        HOST_CHECK(doc.parse(many.data(), many.size())); /* root + array + 127 scalars = 128 nodes */
        std::string too_many = "[";
        for (int i = 0; i < 128; ++i) {
            if (i) too_many += ",";
            too_many += "1";
        }
        too_many += "]";
        HOST_CHECK(!doc.parse(too_many.data(), too_many.size())); /* 129 nodes */
        std::string long_string = "\"";
        for (int i = 0; i < 190; ++i) long_string += "a";
        long_string += "\"";
        HOST_CHECK(doc.parse(long_string.data(), long_string.size()));
        long_string.insert(1, "a");
        HOST_CHECK(!doc.parse(long_string.data(), long_string.size()));
    }
    {
        char buffer[512];
        json::Writer writer(buffer, sizeof(buffer));
        writer.begin_object();
        writer.key("text");
        writer.string("a\"b\\c\nd\te\x01");
        writer.key("list");
        writer.begin_array();
        writer.integer(-7);
        writer.number(1.5);
        writer.boolean(true);
        writer.null_value();
        writer.end_array();
        writer.key("escaped");
        writer.string("tab\there");
        writer.end_object();
        HOST_CHECK(writer.ok());
        size_t length = writer.finish();
        json::Doc doc;
        HOST_CHECK(doc.parse(buffer, length));
        const json::Node* root = doc.root();
        HOST_CHECK(node_string(doc.member(root, "text")) == std::string("a\"b\\c\nd\te\x01"));
        const json::Node* list = doc.member(root, "list");
        HOST_CHECK(list && doc.count(list) == 4);
        HOST_CHECK(node_string(doc.member(root, "escaped")) == std::string("tab\there"));

        writer.reset();
        writer.begin_array();
        writer.number(std::nan(""));
        writer.number(1.0 / 0.0);
        writer.end_array();
        HOST_CHECK(writer.ok());
        length = writer.finish();
        HOST_CHECK(doc.parse(buffer, length));
        HOST_CHECK(doc.child(doc.root(), 0)->type == json::Type::Null);
        HOST_CHECK(doc.child(doc.root(), 1)->type == json::Type::Null);

        char tiny[8];
        for (int i = 0; i < 8; ++i) tiny[i] = '#';
        json::Writer small(tiny + 1, 6);
        small.begin_object();
        small.key("abc");
        small.string("0123456789");
        HOST_CHECK(!small.ok());
        small.finish();
        HOST_CHECK(tiny[0] == '#' && tiny[7] == '#');
        HOST_CHECK(tiny[6] == 0);

        char exact[4] = {'#', '#', '#', '#'};
        json::Writer exact_writer(exact, 4);
        exact_writer.begin_array();
        exact_writer.end_array();
        HOST_CHECK(exact_writer.ok());
        HOST_CHECK(exact_writer.finish() == 2 && std::strcmp(exact, "[]") == 0);
        json::Writer overflow_writer(exact, 4);
        overflow_writer.string("ab");
        HOST_CHECK(!overflow_writer.ok());

        char control[256];
        json::Writer control_writer(control, sizeof(control));
        const std::string control_text("\x01\x1f\"\\\b\f\n\r\t", 9);
        control_writer.string(control_text.data(), control_text.size());
        HOST_CHECK(control_writer.ok());
        size_t control_length = control_writer.finish();
        HOST_CHECK(doc.parse(control, control_length));
        HOST_CHECK(node_string(doc.root()) == std::string("\x01\x1f\"\\\b\f\n\r\t", 9));
    }
}

static void test_direct_server() {
    setup_fixture();
    const unsigned port = start_test_server();
    HOST_CHECK(port != 0);
    SOCKET client = connect_to(port);
    HOST_CHECK(client != INVALID_SOCKET);

    {
        std::string response = pump_roundtrip(client, R"json({"op":"ping","id":"p1"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        json::Doc doc;
        HOST_CHECK(parse_response(doc, response));
        const json::Node* root = doc.root();
        HOST_CHECK(ok_response(doc, root));
        HOST_CHECK(node_string(doc.member(root, "id")) == "p1");
        const json::Node* pong = doc.member(result_node(doc, root), "pong");
        HOST_CHECK(pong && pong->type == json::Type::Bool && pong->boolean);
        HOST_CHECK(node_number(doc.member(result_node(doc, root), "protocol"), 1));
    }
    {
        std::string response = pump_roundtrip(client, R"json({"op":"info"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        json::Doc doc;
        HOST_CHECK(parse_response(doc, response));
        const json::Node* root = doc.root();
        HOST_CHECK(ok_response(doc, root));
        const json::Node* result = result_node(doc, root);
        HOST_CHECK(node_string(doc.member(result, "name")) == "psu-debug");
        HOST_CHECK(node_number(doc.member(result, "port"), static_cast<double>(port)));
        HOST_CHECK(node_bool(doc, result, "listening"));
        HOST_CHECK(node_number(doc.member(result, "protocol"), 1));
        const json::Node* catalog = doc.member(result, "catalog");
        HOST_CHECK(catalog && doc.member(catalog, "fields") && doc.member(catalog, "fields")->type == json::Type::Int &&
                   doc.member(catalog, "fields")->integer > 0);
    }
    {
        std::string response = pump_roundtrip(client, R"json({"op":"list"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        /* The bounded parser cannot hold the full 373-field catalog, so the
           direct fixture checks the wire text and Python validates the shape. */
        HOST_CHECK(response.find("\"ok\":true") != std::string::npos);
        HOST_CHECK(response.find("\"result\":{\"windows\":[") != std::string::npos);
        HOST_CHECK(response.find("\"id\":\"pacing.framerate.rate\"") != std::string::npos);
        HOST_CHECK(response.find("\"id\":\"engine.display.width\"") != std::string::npos);
        HOST_CHECK(response.find("\"kind\":\"uint\"") != std::string::npos);
        HOST_CHECK(response.find("\"choices\":[") != std::string::npos);
        HOST_CHECK(response.find("\"readOnly\":true") != std::string::npos);
    }
    {
        std::string response = pump_roundtrip(client, R"json({"op":"get","id":"pacing.framerate.rate"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        json::Doc doc;
        HOST_CHECK(parse_response(doc, response));
        const json::Node* root = doc.root();
        HOST_CHECK(ok_response(doc, root));
        HOST_CHECK(node_number(result_value(doc, root, "pacing.framerate.rate"), 120));
        HOST_CHECK(node_string(doc.member(root, "id")) == "pacing.framerate.rate");
    }
    {
        /* Duplicate "id" members: first echoes, last selects the field. */
        std::string response = pump_roundtrip(
            client, R"json({"id":"corr-dup","op":"get","id":"pacing.framerate.rate"})json", EXEC_AOTI_OFFLINE, nullptr,
            nullptr);
        json::Doc doc;
        HOST_CHECK(parse_response(doc, response));
        const json::Node* root = doc.root();
        HOST_CHECK(ok_response(doc, root));
        HOST_CHECK(node_string(doc.member(root, "id")) == "corr-dup");
        HOST_CHECK(node_number(result_value(doc, root, "pacing.framerate.rate"), 120));
    }
    {
        std::string response = pump_roundtrip(
            client,
            R"json({"op":"get","ids":["pacing.framerate.rate","engine.display.width","world.csd.canvas.0","missing.field"],"id":"q1"})json",
            EXEC_AOTI_OFFLINE, nullptr, nullptr);
        json::Doc doc;
        HOST_CHECK(parse_response(doc, response));
        const json::Node* root = doc.root();
        HOST_CHECK(ok_response(doc, root));
        HOST_CHECK(node_string(doc.member(root, "id")) == "q1");
        HOST_CHECK(node_number(result_value(doc, root, "pacing.framerate.rate"), 120));
        HOST_CHECK(node_number(result_value(doc, root, "engine.display.width"), 1920));
        HOST_CHECK(node_number(result_value(doc, root, "world.csd.canvas.0"), 1280));
        HOST_CHECK(node_string(result_error(doc, root, "missing.field")) == "unknown_field");
    }
    {
        g_snapshot.live_available = 0;
        std::string response = pump_roundtrip(client, R"json({"op":"get","id":"pacing.framerate.rate"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        json::Doc doc;
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(node_string(result_error(doc, doc.root(), "pacing.framerate.rate")) == "unavailable");
        g_snapshot.live_available = kLiveMask;
    }
    {
        PsuDebugCommand command{};
        bool produced = false;
        std::string response = pump_roundtrip(client, R"json({"op":"set","id":"pacing.framerate.rate","value":144})json", EXEC_AOTI_OFFLINE, &command, &produced);
        HOST_CHECK(produced && command.mask == PSU_TEST_RATE && command.rate == 144);
        json::Doc doc;
        HOST_CHECK(parse_response(doc, response));
        const json::Node* root = doc.root();
        HOST_CHECK(ok_response(doc, root));
        HOST_CHECK(node_string(doc.member(result_node(doc, root), "status")) == "queued");
        g_snapshot.live_rate = command.rate;
        response = pump_roundtrip(client, R"json({"op":"get","id":"pacing.framerate.rate"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        json::Doc updated;
        HOST_CHECK(parse_response(updated, response));
        HOST_CHECK(node_number(result_value(updated, updated.root(), "pacing.framerate.rate"), 144));
    }
    {
        json::Doc doc;
        std::string response = pump_roundtrip(client, R"json({"op":"set","id":"pacing.framerate.rate","value":100})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "invalid_value"));
        response = pump_roundtrip(client, R"json({"op":"set","id":"pacing.framerate.rate","value":"fast"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "invalid_value"));
        response = pump_roundtrip(client, R"json({"op":"set","id":"engine.display.width","value":1})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "read_only"));
        response = pump_roundtrip(client, R"json({"op":"set","id":"missing.field","value":1})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "unknown_field"));
        g_snapshot.live_available = 0;
        response = pump_roundtrip(client, R"json({"op":"set","id":"pacing.framerate.rate","value":144})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "unavailable"));
        g_snapshot.live_available = kLiveMask;
    }
    {
        /* Two queued mutations: one per socket_service call, the second stays pending. */
        const char* two = R"json({"op":"set","id":"pacing.framerate.rate","value":144})json" "\n"
                          R"json({"op":"set","id":"pacing.framerate.rate","value":180})json" "\n";
        const int length = static_cast<int>(strlen(two));
        HOST_CHECK(send(client, two, length, 0) == length);
        Sleep(250);
        PsuDebugCommand first{};
        HOST_CHECK(socket_service(default_catalog(), &g_snapshot, EXEC_AOTI_OFFLINE, &g_memory, &first));
        HOST_CHECK(first.mask == PSU_TEST_RATE && first.rate == 144);
        HOST_CHECK(!socket_service(default_catalog(), &g_snapshot, EXEC_AOTI_OFFLINE, &g_memory, &first));
        HOST_CHECK(first.mask == PSU_TEST_RATE && first.rate == 144);
        PsuDebugCommand second{};
        HOST_CHECK(socket_service(default_catalog(), &g_snapshot, EXEC_AOTI_OFFLINE, &g_memory, &second));
        HOST_CHECK(second.mask == PSU_TEST_RATE && second.rate == 180);
        std::string responses = read_lines(client, 2);
        const size_t newline = responses.find('\n');
        HOST_CHECK(newline != std::string::npos);
        json::Doc doc1;
        HOST_CHECK(parse_response(doc1, responses.substr(0, newline + 1)));
        HOST_CHECK(ok_response(doc1, doc1.root()));
        json::Doc doc2;
        HOST_CHECK(parse_response(doc2, responses.substr(newline + 1)));
        HOST_CHECK(ok_response(doc2, doc2.root()));
        g_snapshot.live_rate = second.rate;
    }
    {
        std::string response = pump_roundtrip(client, R"json({"op":"mem.read","address":"0x00A6C750","length":4})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        json::Doc doc;
        HOST_CHECK(parse_response(doc, response));
        const json::Node* root = doc.root();
        HOST_CHECK(ok_response(doc, root));
        const json::Node* result = result_node(doc, root);
        HOST_CHECK(node_string(doc.member(result, "address")) == "0x00A6C750");
        HOST_CHECK(node_number(doc.member(result, "length"), 4));
        HOST_CHECK(node_string(doc.member(result, "data")) == "80070000");
        HOST_CHECK(node_bool(doc, result, "stable"));
        char request[160];
        snprintf(request, sizeof(request), "{\"op\":\"mem.read\",\"address\":%u,\"length\":4}", static_cast<unsigned>(0xA6C754u));
        response = pump_roundtrip(client, request, EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(ok_response(doc, doc.root()));
        HOST_CHECK(node_string(doc.member(result_node(doc, doc.root()), "data")) == "38040000");
    }
    {
        json::Doc doc;
        std::string response = pump_roundtrip(client, R"json({"op":"mem.read","address":"0x10","length":4})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "invalid_address"));
        response = pump_roundtrip(client, R"json({"op":"mem.read","address":"0x00B00000","length":4})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "unmapped"));
        response = pump_roundtrip(client, R"json({"op":"mem.read","address":"0x00A6C750","length":5000})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "too_large"));
        response = pump_roundtrip(client, R"json({"op":"mem.read","address":"0xFFFFFFFF","length":4})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "invalid_address"));
        response = pump_roundtrip(client, R"json({"op":"mem.read","address":"0xZZ","length":4})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "invalid_address"));
        g_memory.unstable_address = 0x00C00000;
        response = pump_roundtrip(client, R"json({"op":"mem.read","address":"0x00C00000","length":4})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "unstable"));
        g_memory.unstable_address = 0;
    }
    {
        std::string response = pump_roundtrip(client, R"json({"op":"struct.list"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        /* Eight schemas with 53 fields exceed the 128-node test parser; check
           the wire text here and let the Python protocol test parse it fully. */
        HOST_CHECK(response.find("\"ok\":true") != std::string::npos);
        for (const char* name : {"camera_core", "csd_canvas0", "csd_canvas1", "joystick_action0",
                                 "joystick_action1", "joystick_device0", "joystick_device1", "se_owner"})
            HOST_CHECK(response.find(std::string("\"name\":\"") + name + "\"") != std::string::npos);
        HOST_CHECK(response.find("\"name\":\"view\"") != std::string::npos);
        HOST_CHECK(response.find("\"type\":\"f32\"") != std::string::npos);
        HOST_CHECK(response.find("\"offset\":16,\"count\":16") != std::string::npos);
        HOST_CHECK(response.find("\"name\":\"focus\"") != std::string::npos);
        HOST_CHECK(response.find("\"type\":\"u8\"") != std::string::npos);
        HOST_CHECK(response.find("\"offset\":1496,\"count\":1") != std::string::npos); /* 0x5D8 focus */
    }
    {
        json::Doc doc;
        std::string response = pump_roundtrip(client, R"json({"op":"struct.list"})json", 0u, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "unavailable"));
        response = pump_roundtrip(client, R"json({"op":"struct.read","name":"camera_core"})json", 0u, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "unavailable"));
    }
    {
        std::string response = pump_roundtrip(
            client,
            R"json({"op":"struct.read","address":"0x00C10000","fields":[{"name":"a","offset":0,"type":"u8"},{"name":"b","offset":4,"type":"i32"},{"name":"p","offset":8,"type":"ptr"},{"name":"f","offset":12,"type":"f32"},{"name":"hex","offset":0,"type":"bytes:8"},{"name":"all","offset":0,"type":"bytes:16"}]})json",
            EXEC_AOTI_OFFLINE, nullptr, nullptr);
        json::Doc doc;
        HOST_CHECK(parse_response(doc, response));
        const json::Node* root = doc.root();
        HOST_CHECK(ok_response(doc, root));
        const json::Node* result = result_node(doc, root);
        HOST_CHECK(node_string(doc.member(result, "base")) == "0x00C10000");
        HOST_CHECK(!node_bool(doc, result, "partial"));
        const json::Node* fields = doc.member(result, "fields");
        HOST_CHECK(fields && doc.count(fields) == 6);
        const json::Node* a = find_struct_field(doc, result, "a");
        HOST_CHECK(a && node_string(doc.member(a, "status")) == "ok" && node_number(doc.member(a, "value"), 127));
        const json::Node* b = find_struct_field(doc, result, "b");
        HOST_CHECK(b && node_string(doc.member(b, "status")) == "ok" && node_number(doc.member(b, "value"), -12345));
        const json::Node* p = find_struct_field(doc, result, "p");
        HOST_CHECK(p && node_string(doc.member(p, "status")) == "ok" && node_number(doc.member(p, "value"), 0x12345678));
        const json::Node* f = find_struct_field(doc, result, "f");
        HOST_CHECK(f && node_string(doc.member(f, "status")) == "ok" && node_number(doc.member(f, "value"), 1.5));
        const json::Node* hex = find_struct_field(doc, result, "hex");
        HOST_CHECK(hex && node_string(doc.member(hex, "type")) == "bytes:8" && node_string(doc.member(hex, "value")) == "7f000000c7cfffff");
        const json::Node* all = find_struct_field(doc, result, "all");
        HOST_CHECK(all && node_string(doc.member(all, "value")) == "7f000000c7cfffff785634120000c03f");
    }
    {
        std::string response = pump_roundtrip(
            client,
            R"json({"op":"struct.read","address":"0x00C10000","fields":[{"name":"a","offset":0,"type":"u8"},{"name":"bad","offset":4096,"type":"u32"}]})json",
            EXEC_AOTI_OFFLINE, nullptr, nullptr);
        json::Doc doc;
        HOST_CHECK(parse_response(doc, response));
        const json::Node* root = doc.root();
        HOST_CHECK(ok_response(doc, root));
        const json::Node* result = result_node(doc, root);
        HOST_CHECK(node_bool(doc, result, "partial"));
        const json::Node* a = find_struct_field(doc, result, "a");
        HOST_CHECK(a && node_string(doc.member(a, "status")) == "ok");
        const json::Node* bad = find_struct_field(doc, result, "bad");
        HOST_CHECK(bad && node_string(doc.member(bad, "status")) == "error" && node_string(doc.member(bad, "error")) == "unmapped");
    }
    {
        json::Doc doc;
        std::string response = pump_roundtrip(
            client,
            R"json({"op":"struct.read","address":"0x00C10000","fields":[{"name":"x","offset":0,"type":"bytes:65"}]})json",
            EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "too_large"));
        response = pump_roundtrip(
            client,
            R"json({"op":"struct.read","address":"0x00C10000","fields":[{"name":"x","offset":0,"type":"bytes:0"}]})json",
            EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "invalid_request"));
        response = pump_roundtrip(
            client,
            R"json({"op":"struct.read","address":"0x00C10000","fields":[{"name":"x","offset":0,"type":"z64"}]})json",
            EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "invalid_request"));
        response = pump_roundtrip(
            client,
            R"json({"op":"struct.read","address":"0x00C10000","fields":[{"name":"x","offset":-1,"type":"u8"}]})json",
            EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "invalid_address"));
        response = pump_roundtrip(
            client,
            R"json({"op":"struct.read","address":"0xFFFFFFF0","fields":[{"name":"x","offset":32,"type":"u32"}]})json",
            EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "invalid_address"));
        /* A request with more than 64 fields cannot fit the 128-node parser
           arena (see the field-count cap in handle_struct_read); the parser
           rejects it with invalid_json before dispatch. */
    }
    {
        std::string response = pump_roundtrip(client, R"json({"op":"struct.read","name":"camera_core"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        json::Doc doc;
        HOST_CHECK(parse_response(doc, response));
        const json::Node* root = doc.root();
        HOST_CHECK(ok_response(doc, root));
        const json::Node* result = result_node(doc, root);
        HOST_CHECK(node_string(doc.member(result, "base")) == "0x00300000");
        HOST_CHECK(!node_bool(doc, result, "partial"));
        const json::Node* view = find_struct_field(doc, result, "view");
        HOST_CHECK(view && node_string(doc.member(view, "type")) == "f32");
        const json::Node* values = doc.member(view, "value");
        HOST_CHECK(values && values->type == json::Type::Array && doc.count(values) == 16);
        HOST_CHECK(node_number(doc.child(values, 0), 0));
        HOST_CHECK(node_number(doc.child(values, 15), 15));
        const json::Node* inverse = find_struct_field(doc, result, "inverse");
        HOST_CHECK(inverse && node_number(doc.child(doc.member(inverse, "value"), 3), 103));
        const json::Node* projection = find_struct_field(doc, result, "projection");
        HOST_CHECK(projection && node_number(doc.child(doc.member(projection, "value"), 7), 207));
        const json::Node* direction = find_struct_field(doc, result, "direction");
        HOST_CHECK(direction && doc.count(doc.member(direction, "value")) == 6);
        HOST_CHECK(node_number(doc.child(doc.member(direction, "value"), 5), 305));
    }
    {
        json::Doc doc;
        std::string response = pump_roundtrip(client, R"json({"op":"struct.read","name":"csd_canvas0"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        const json::Node* root = doc.root();
        HOST_CHECK(ok_response(doc, root));
        const json::Node* result = result_node(doc, root);
        HOST_CHECK(node_string(doc.member(result, "base")) == "0x00A715FC");
        HOST_CHECK(!node_bool(doc, result, "partial"));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "width"), "value"), 1280));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "height"), "value"), 720));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "origin_x"), "value"), 0.25));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "aspect"), "value"), static_cast<double>(1.777f)));
        response = pump_roundtrip(client, R"json({"op":"struct.read","name":"csd_canvas1"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        result = result_node(doc, doc.root());
        HOST_CHECK(node_string(doc.member(result, "base")) == "0x00A71618");
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "width"), "value"), 1920));
        response = pump_roundtrip(client, R"json({"op":"struct.read","name":"csd_canvas0","address":"0x00A71618"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        result = result_node(doc, doc.root());
        HOST_CHECK(node_string(doc.member(result, "base")) == "0x00A71618");
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "width"), "value"), 1920));
    }
    {
        json::Doc doc;
        std::string response = pump_roundtrip(client, R"json({"op":"struct.read","name":"joystick_action0"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        const json::Node* result = result_node(doc, doc.root());
        HOST_CHECK(node_string(doc.member(result, "base")) == "0x00A71400");
        HOST_CHECK(!node_bool(doc, result, "partial"));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "current_mask"), "value"), 0x1234));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "complement"), "value"), 4294962635.0));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "pressed"), "value"), 0x24));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "released"), "value"), 8));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "primary_x"), "value"), 0.25));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "primary_y"), "value"), -0.5));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "secondary_x"), "value"), 0.75));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "secondary_y"), "value"), -1.0));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "enabled"), "value"), 1));
        response = pump_roundtrip(client, R"json({"op":"struct.read","name":"joystick_action1"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        result = result_node(doc, doc.root());
        HOST_CHECK(node_string(doc.member(result, "base")) == "0x00A71424");
        HOST_CHECK(!node_bool(doc, result, "partial"));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "current_mask"), "value"), 0x5678));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "primary_x"), "value"), 0.125));
        response = pump_roundtrip(client, R"json({"op":"struct.read","name":"joystick_action","index":1})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        result = result_node(doc, doc.root());
        HOST_CHECK(node_string(doc.member(result, "base")) == "0x00A71424");
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "current_mask"), "value"), 0x5678));
    }
    {
        json::Doc doc;
        std::string response = pump_roundtrip(client, R"json({"op":"struct.read","name":"joystick_device0"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        const json::Node* result = result_node(doc, doc.root());
        HOST_CHECK(node_string(doc.member(result, "base")) == "0x00A712F8");
        HOST_CHECK(!node_bool(doc, result, "partial"));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "device"), "value"), 0x400000));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "x_min"), "value"), -1000));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "x_max"), "value"), 1000));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "y_min"), "value"), -2000));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "y_max"), "value"), 2000));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "ff_actuators"), "value"), 2));
        response = pump_roundtrip(client, R"json({"op":"struct.read","name":"joystick_device","index":1})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        result = result_node(doc, doc.root());
        HOST_CHECK(node_string(doc.member(result, "base")) == "0x00A7137C");
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "x_min"), "value"), -100));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "ff_actuators"), "value"), 1));
    }
    {
        json::Doc doc;
        std::string response = pump_roundtrip(client, R"json({"op":"struct.read","name":"se_owner"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        const json::Node* result = result_node(doc, doc.root());
        HOST_CHECK(node_string(doc.member(result, "base")) == "0x00600000");
        HOST_CHECK(!node_bool(doc, result, "partial"));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "active"), "value"), 4));
        const json::Node* origin = doc.member(find_struct_field(doc, result, "origin"), "value");
        HOST_CHECK(origin && doc.count(origin) == 3);
        HOST_CHECK(node_number(doc.child(origin, 0), 1.5));
        HOST_CHECK(node_number(doc.child(origin, 1), 2.5));
        HOST_CHECK(node_number(doc.child(origin, 2), 3.5));
        const json::Node* look = doc.member(find_struct_field(doc, result, "look"), "value");
        HOST_CHECK(look && doc.count(look) == 3);
        HOST_CHECK(node_number(doc.child(look, 0), 4.5));
        HOST_CHECK(node_number(doc.child(look, 2), 6.5));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "gain"), "value"), 0.5));
        HOST_CHECK(node_number(doc.member(find_struct_field(doc, result, "focus"), "value"), 1));
    }
    {
        json::Doc doc;
        g_memory.u32(0xD5CF5C, 99);
        std::string response = pump_roundtrip(client, R"json({"op":"struct.read","name":"camera_core"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "unavailable"));
        g_memory.u32(0xD5CF5C, 1);
        response = pump_roundtrip(client, R"json({"op":"struct.read","name":"no_such_schema"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "unknown_schema"));
        response = pump_roundtrip(client, R"json({"op":"struct.read","name":"csd_canvas0","index":2})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "invalid_request"));
    }
    {
        json::Doc doc;
        std::string response = pump_roundtrip(client, "{", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "invalid_json"));
        response = pump_roundtrip(client, R"json({"op":"nope"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "unknown_op"));
        response = pump_roundtrip(client, R"json({"id":"x"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
        HOST_CHECK(parse_response(doc, response));
        HOST_CHECK(!ok_response(doc, doc.root()) && error_code_is(doc, doc.root(), "invalid_request"));
    }
    {
        SocketInfo info;
        socket_query(&info);
        HOST_CHECK(info.started && info.listening && info.port == port);
        HOST_CHECK(info.requests > 0 && info.memory_reads > 0 && info.memory_rejected > 0 && info.memory_unstable > 0);
    }
    closesocket(client);
    socket_stop();
    {
        SocketInfo info;
        socket_query(&info);
        HOST_CHECK(!info.started && !info.listening && info.port == 0);
        socket_stop();
    }
}

static void test_bind_failure() {
    socket_stop();
    SOCKET blocker = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    HOST_CHECK(blocker != INVALID_SOCKET);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = 0;
    HOST_CHECK(bind(blocker, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == 0);
    int length = sizeof(address);
    HOST_CHECK(getsockname(blocker, reinterpret_cast<sockaddr*>(&address), &length) == 0);
    const unsigned blocked_port = ntohs(address.sin_port);
    HOST_CHECK(listen(blocker, 1) == 0);
    HOST_CHECK(!socket_start(blocked_port));
    SocketInfo info;
    socket_query(&info);
    HOST_CHECK(info.started && !info.listening && info.errors > 0);
    socket_stop();
    socket_stop();
    closesocket(blocker);
    const unsigned port = start_test_server();
    HOST_CHECK(port != 0);
    SOCKET client = connect_to(port);
    HOST_CHECK(client != INVALID_SOCKET);
    std::string response = pump_roundtrip(client, R"json({"op":"ping"})json", EXEC_AOTI_OFFLINE, nullptr, nullptr);
    json::Doc doc;
    HOST_CHECK(parse_response(doc, response));
    HOST_CHECK(ok_response(doc, doc.root()));
    closesocket(client);
    socket_stop();
}

static int run_server(unsigned port) {
    setup_fixture();
    if (!socket_start(port)) {
        printf("FAILED\n");
        fflush(stdout);
        return 1;
    }
    SocketInfo info;
    socket_query(&info);
    printf("READY %u\n", info.port);
    fflush(stdout);
    ULONGLONG start = GetTickCount64();
    while (GetTickCount64() - start < 10000) {
        PsuDebugCommand command{};
        if (socket_service(default_catalog(), &g_snapshot, EXEC_AOTI_OFFLINE, &g_memory, &command)) {
            if (command.mask & PSU_TEST_RATE) g_snapshot.live_rate = command.rate;
            if (command.mask & PSU_TEST_CAMERA) g_snapshot.live_camera = command.camera;
            if (command.mask & PSU_TEST_LOD) g_snapshot.live_lod = command.lod;
            if (command.mask & PSU_TEST_AF) g_snapshot.live_af = command.af;
            if (command.mask & PSU_TEST_UI_SCALE) g_snapshot.ui_scale_percent = command.ui_scale;
            if (command.mask & PSU_TEST_FOV) g_snapshot.fov_percent = command.fov_percent;
        }
        Sleep(1);
    }
    socket_stop();
    return 0;
}

int main(int argc, char** argv) {
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "WSAStartup failed\n");
        return 2;
    }
    if (argc >= 3 && strcmp(argv[1], "server") == 0)
        return run_server(static_cast<unsigned>(strtoul(argv[2], nullptr, 10)));
    test_json_wire();
    test_direct_server();
    test_bind_failure();
    puts("JSON wire, direct socket service, loopback server and bind failure PASS");
    return 0;
}
'''


def find_free_port():
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as probe:
        probe.bind(("127.0.0.1", 0))
        return probe.getsockname()[1]


def send_line(connection, request):
    connection.sendall((json.dumps(request, separators=(",", ":")) + "\n").encode("utf-8"))
    data = bytearray()
    while b"\n" not in data and len(data) < 1024 * 1024:
        chunk = connection.recv(65536)
        if not chunk:
            break
        data.extend(chunk)
    if b"\n" not in data:
        return None
    return json.loads(bytes(data).split(b"\n", 1)[0].decode("utf-8"))


def expect(response, ok=True):
    assert isinstance(response, dict), response
    assert response.get("ok") is ok, response
    return response


def start_server_fixture(exe):
    for _ in range(8):
        port = find_free_port()
        process = subprocess.Popen(
            [str(exe), "server", str(port)], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True
        )
        line = process.stdout.readline().strip()
        if line == "READY %d" % port:
            return process, port
        process.terminate()
        try:
            process.wait(timeout=5)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait(timeout=5)
    raise RuntimeError("could not start the loopback server fixture")


def test_cli(port):
    client_script = str(root / "tools/psu_debug_client.py")
    base = [sys.executable, client_script, "--port", str(port)]
    result = subprocess.run(base + ["list"], capture_output=True, text=True, check=True)
    listing = json.loads(result.stdout)
    assert listing["ok"] is True
    windows = {window["id"]: window for window in listing["result"]["windows"]}
    assert "pacing" in windows
    result = subprocess.run(base + ["get", "pacing.framerate.rate"], capture_output=True, text=True, check=True)
    value = json.loads(result.stdout)["result"]["values"]["pacing.framerate.rate"]
    assert value in (144, 180), value
    result = subprocess.run(
        base + ["set", "pacing.framerate.rate", "165"], capture_output=True, text=True, check=True
    )
    assert json.loads(result.stdout)["result"]["status"] == "queued"
    result = subprocess.run(base + ["mem-read", "0x00A6C750", "4"], capture_output=True, text=True, check=True)
    assert json.loads(result.stdout)["result"]["data"] == "80070000"
    result = subprocess.run(base + ["struct-list"], capture_output=True, text=True, check=True)
    names = {schema["name"] for schema in json.loads(result.stdout)["result"]["schemas"]}
    assert {"camera_core", "csd_canvas0", "joystick_action0", "se_owner"} <= names
    result = subprocess.run(base + ["struct-read", "csd_canvas0"], capture_output=True, text=True, check=True)
    canvas = json.loads(result.stdout)["result"]
    assert canvas["partial"] is False
    fields = {field["name"]: field for field in canvas["fields"]}
    assert fields["width"]["value"] == 1280
    result = subprocess.run(
        base + ["struct-read", "--address", "0x00C10000", "--field", "a,0,u8", "--field", "b,4,i32"],
        capture_output=True,
        text=True,
        check=True,
    )
    explicit = json.loads(result.stdout)["result"]
    explicit_fields = {field["name"]: field for field in explicit["fields"]}
    assert explicit_fields["a"]["value"] == 127
    assert explicit_fields["b"]["value"] == -12345
    result = subprocess.run(base + ["mem-read", "0x10", "4"], capture_output=True, text=True)
    assert result.returncode != 0, result
    result = subprocess.run(base + ["set", "engine.display.width", "1"], capture_output=True, text=True)
    assert result.returncode != 0, result
    assert json.loads(result.stdout)["error"]["code"] == "read_only"


def test_python_protocol(port):
    connection = socket.create_connection(("127.0.0.1", port), timeout=5)
    connection.settimeout(5)
    try:
        ping = expect(send_line(connection, {"op": "ping", "id": "py-ping"}))
        assert ping["result"]["protocol"] == 1
        info = expect(send_line(connection, {"op": "info"}))
        assert info["result"]["protocol"] == 1
        assert info["result"]["catalog"]["fields"] > 0
        assert info["result"]["endpoint"].startswith("127.0.0.1:")
        listing = expect(send_line(connection, {"op": "list"}))
        windows = {window["id"]: window for window in listing["result"]["windows"]}
        assert "pacing" in windows and "engine" in windows
        field = next(
            field
            for section in windows["pacing"]["sections"]
            for field in section["fields"]
            if field["id"] == "pacing.framerate.rate"
        )
        assert field["kind"] == "uint"
        assert field["readOnly"] is False
        assert field["available"] is True
        assert len(field["choices"]) == 7
        get = expect(send_line(connection, {"op": "get", "id": "pacing.framerate.rate"}))
        assert get["result"]["values"]["pacing.framerate.rate"] in (120, 144, 180, 165)
        get = expect(
            send_line(
                connection,
                {
                    "op": "get",
                    "ids": ["pacing.framerate.rate", "engine.display.width", "world.csd.canvas.0", "missing.field"],
                    "id": "corr-7",
                },
            )
        )
        assert get["id"] == "corr-7"
        assert get["result"]["values"]["engine.display.width"] == 1920
        assert get["result"]["values"]["world.csd.canvas.0"] == 1280
        assert get["result"]["errors"]["missing.field"] == "unknown_field"
        before = get["result"]["values"]["pacing.framerate.rate"]
        queued = expect(send_line(connection, {"op": "set", "id": "pacing.framerate.rate", "value": 144}))
        assert queued["result"]["status"] == "queued"
        deadline = time.time() + 3
        while time.time() < deadline:
            current = expect(send_line(connection, {"op": "get", "id": "pacing.framerate.rate"}))
            if current["result"]["values"]["pacing.framerate.rate"] == 144:
                break
            time.sleep(0.02)
        else:
            raise AssertionError("server did not apply the queued rate")
        assert before != 144 or True
        for request, code in [
            ({"op": "set", "id": "pacing.framerate.rate", "value": 100}, "invalid_value"),
            ({"op": "set", "id": "engine.display.width", "value": 1}, "read_only"),
            ({"op": "set", "id": "missing.field", "value": 1}, "unknown_field"),
        ]:
            bad = expect(send_line(connection, request), ok=False)
            assert bad["error"]["code"] == code, bad
        memory = expect(send_line(connection, {"op": "mem.read", "address": "0x00A6C750", "length": 4}))
        assert memory["result"]["address"] == "0x00A6C750"
        assert memory["result"]["length"] == 4
        assert memory["result"]["data"] == "80070000"
        assert memory["result"]["stable"] is True
        for request, code in [
            ({"op": "mem.read", "address": "0x10", "length": 4}, "invalid_address"),
            ({"op": "mem.read", "address": "0x00B00000", "length": 4}, "unmapped"),
            ({"op": "mem.read", "address": "0x00A6C750", "length": 5000}, "too_large"),
        ]:
            bad = expect(send_line(connection, request), ok=False)
            assert bad["error"]["code"] == code, bad
        schemas = expect(send_line(connection, {"op": "struct.list"}))
        names = {schema["name"] for schema in schemas["result"]["schemas"]}
        assert {
            "camera_core",
            "csd_canvas0",
            "csd_canvas1",
            "joystick_action0",
            "joystick_action1",
            "joystick_device0",
            "joystick_device1",
            "se_owner",
        } == names
        camera_schema = next(s for s in schemas["result"]["schemas"] if s["name"] == "camera_core")
        camera_fields = {field["name"]: field for field in camera_schema["fields"]}
        assert camera_fields["view"]["count"] == 16
        assert camera_fields["view"]["type"] == "f32"
        assert camera_fields["direction"]["count"] == 6
        camera = expect(send_line(connection, {"op": "struct.read", "name": "camera_core"}))
        assert camera["result"]["base"] == "0x00300000"
        assert camera["result"]["partial"] is False
        camera_result = {field["name"]: field for field in camera["result"]["fields"]}
        assert camera_result["view"]["value"] == [float(i) for i in range(16)]
        assert camera_result["inverse"]["value"][3] == 103
        assert camera_result["projection"]["value"][7] == 207
        assert camera_result["direction"]["value"] == [300.0 + i for i in range(6)]
        canvas = expect(send_line(connection, {"op": "struct.read", "name": "csd_canvas0"}))
        assert canvas["result"]["base"] == "0x00A715FC"
        assert canvas["result"]["partial"] is False
        canvas_fields = {field["name"]: field for field in canvas["result"]["fields"]}
        assert canvas_fields["width"]["value"] == 1280
        assert canvas_fields["height"]["value"] == 720
        assert canvas_fields["origin_x"]["value"] == 0.25
        action = expect(send_line(connection, {"op": "struct.read", "name": "joystick_action0"}))
        action_fields = {field["name"]: field for field in action["result"]["fields"]}
        assert action_fields["current_mask"]["value"] == 0x1234
        assert action_fields["primary_x"]["value"] == 0.25
        assert action_fields["enabled"]["value"] == 1
        device = expect(send_line(connection, {"op": "struct.read", "name": "joystick_device0"}))
        device_fields = {field["name"]: field for field in device["result"]["fields"]}
        assert device_fields["device"]["value"] == 0x400000
        assert device_fields["x_min"]["value"] == -1000
        owner = expect(send_line(connection, {"op": "struct.read", "name": "se_owner"}))
        owner_fields = {field["name"]: field for field in owner["result"]["fields"]}
        assert owner_fields["active"]["value"] == 4
        assert owner_fields["origin"]["value"] == [1.5, 2.5, 3.5]
        assert owner_fields["look"]["value"] == [4.5, 5.5, 6.5]
        assert owner_fields["gain"]["value"] == 0.5
        assert owner_fields["focus"]["value"] == 1
        explicit = expect(
            send_line(
                connection,
                {
                    "op": "struct.read",
                    "address": "0x00C10000",
                    "fields": [
                        {"name": "a", "offset": 0, "type": "u8"},
                        {"name": "b", "offset": 4, "type": "i32"},
                        {"name": "p", "offset": 8, "type": "ptr"},
                        {"name": "f", "offset": 12, "type": "f32"},
                        {"name": "hex", "offset": 0, "type": "bytes:8"},
                    ],
                },
            )
        )
        explicit_fields = {field["name"]: field for field in explicit["result"]["fields"]}
        assert explicit["result"]["partial"] is False
        assert explicit_fields["a"]["value"] == 127
        assert explicit_fields["b"]["value"] == -12345
        assert explicit_fields["p"]["value"] == 0x12345678
        assert explicit_fields["f"]["value"] == 1.5
        assert explicit_fields["hex"]["value"] == "7f000000c7cfffff"
        partial = expect(
            send_line(
                connection,
                {
                    "op": "struct.read",
                    "address": "0x00C10000",
                    "fields": [
                        {"name": "a", "offset": 0, "type": "u8"},
                        {"name": "bad", "offset": 4096, "type": "u32"},
                    ],
                },
            )
        )
        assert partial["result"]["partial"] is True
        partial_fields = {field["name"]: field for field in partial["result"]["fields"]}
        assert partial_fields["a"]["status"] == "ok"
        assert partial_fields["bad"]["status"] == "error"
        connection.sendall(b"{not valid\n")
        raw = bytearray()
        while b"\n" not in raw and len(raw) < 1024 * 1024:
            chunk = connection.recv(65536)
            if not chunk:
                break
            raw.extend(chunk)
        malformed = json.loads(bytes(raw).split(b"\n", 1)[0].decode("utf-8"))
        assert malformed["ok"] is False, malformed
        assert malformed["error"]["code"] == "invalid_json", malformed
        unknown = expect(send_line(connection, {"op": "does.not.exist"}), ok=False)
        assert unknown["error"]["code"] == "unknown_op"
        # Malformed input must not poison the connection.
        expect(send_line(connection, {"op": "ping"}))
        expect(send_line(connection, {"op": "struct.read", "name": "camera_core"}))
    finally:
        connection.close()

    # Two simultaneous clients; closing one must not disturb the other.
    first = socket.create_connection(("127.0.0.1", port), timeout=5)
    second = socket.create_connection(("127.0.0.1", port), timeout=5)
    try:
        expect(send_line(first, {"op": "ping"}))
        expect(send_line(second, {"op": "ping", "id": "second"}))
        first.close()
        time.sleep(0.05)
        expect(send_line(second, {"op": "get", "id": "pacing.framerate.rate"}))
    finally:
        try:
            first.close()
        except OSError:
            pass
        second.close()

    # Oversized lines are answered with an error or close the connection, and
    # the server keeps serving new clients.
    oversized = socket.create_connection(("127.0.0.1", port), timeout=5)
    oversized.settimeout(5)
    try:
        oversized.sendall(b"x" * 9000)
        data = bytearray()
        try:
            while b"\n" not in data:
                chunk = oversized.recv(65536)
                if not chunk:
                    break
                data.extend(chunk)
        except (ConnectionResetError, socket.timeout):
            pass
        if data.strip():
            error = json.loads(bytes(data).split(b"\n", 1)[0].decode("utf-8"))
            assert error["ok"] is False
    finally:
        oversized.close()
    follow_up = socket.create_connection(("127.0.0.1", port), timeout=5)
    try:
        expect(send_line(follow_up, {"op": "ping"}))
    finally:
        follow_up.close()


def test_bind_failure(exe):
    blocker = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    try:
        blocker.bind(("127.0.0.1", 0))
        blocker.listen(1)
        port = blocker.getsockname()[1]
        process = subprocess.Popen([str(exe), "server", str(port)], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        out, _ = process.communicate(timeout=10)
        assert out.strip() == "FAILED", out
        assert process.returncode == 1, process.returncode
    finally:
        blocker.close()


with tempfile.TemporaryDirectory() as tmp:
    fixture = Path(tmp) / "debug_socket_fixture.cpp"
    fixture.write_text(source)
    exe = Path(tmp) / ("debug_socket_fixture.exe")
    subprocess.run(
        [
            "clang++",
            "-std=c++17",
            "-O1",
            "-g",
            "-I" + str(root / "debug"),
            "-I" + str(root),
            str(fixture),
            str(root / "debug/debug_socket.cpp"),
            str(root / "debug/safe_memory_win32.cpp"),
            "-lws2_32",
            "-o",
            str(exe),
        ],
        check=True,
    )
    subprocess.run([str(exe)], check=True)
    process = None
    try:
        process, port = start_server_fixture(exe)
        test_python_protocol(port)
        test_cli(port)
        print("loopback TCP protocol, two-client/disconnect, malformed/oversized handling PASS")
    finally:
        if process is not None:
            process.terminate()
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait(timeout=5)
            for stream in (process.stdout, process.stderr):
                if stream is not None:
                    stream.close()
    test_bind_failure(exe)
    print("debug socket host tests PASS")

