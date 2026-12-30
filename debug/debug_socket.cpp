/* Loopback debug socket server. One worker thread owns all Winsock handles
   and never reads game state; complete request lines are handed to the game
   thread through fixed shared slots and the game thread writes responses back
   through the same slot. The game thread never waits on the network. */
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include "debug_socket.h"
#include "debug_catalog.h"
#include "engine_anchors.h"
#include "json_wire.h"
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace psu_debug
{
namespace
{
constexpr unsigned kMaxClients = 4;
constexpr unsigned kSlots = 8;
constexpr size_t kMaxLine = 8192;
/* The full 373-field catalog list is about 80 KB with per-field source and
   bounds metadata, so the bounded response line is 128 KiB, not 64 KiB. */
constexpr size_t kMaxResponse = 131072; /* including the trailing newline */
constexpr size_t kResponseBuffer = kMaxResponse + 1;
constexpr size_t kClientOutCapacity = kMaxResponse + 1024;

struct Slot
{
    enum State : unsigned char
    {
        Free,
        RequestReady,
        ResponseReady
    };
    State state = Free;
    unsigned client = 0;
    unsigned long long connection = 0;
    unsigned long long sequence = 0;
    uint32_t request_length = 0;
    uint32_t response_length = 0;
    char request[kMaxLine + 1] = {};
    char response[kResponseBuffer] = {};
};

struct Client
{
    SOCKET socket = INVALID_SOCKET;
    bool active = false;
    bool closing = false;
    unsigned long long connection = 0;
    size_t in_length = 0;
    char in[kMaxLine + 1] = {};
    size_t out_offset = 0;
    size_t out_length = 0;
    char out[kClientOutCapacity] = {};
};

struct Server
{
    CRITICAL_SECTION lock{};
    bool started = false;
    bool listening = false;
    unsigned port = 0;
    unsigned client_count = 0;
    unsigned requests = 0;
    unsigned errors = 0;
    unsigned dropped = 0;
    unsigned memory_reads = 0;
    unsigned memory_rejected = 0;
    unsigned memory_unstable = 0;
    bool failure_logged = false;
    bool wsa_started = false;
    HANDLE worker = nullptr;
    bool worker_running = false;
    SOCKET listen_socket = INVALID_SOCKET;
    unsigned long long next_connection = 1;
    unsigned long long next_sequence = 1;
    Slot slots[kSlots];
    unsigned ready_queue[kSlots] = {};
    unsigned ready_count = 0;
    Client clients[kMaxClients];
    std::atomic<bool> stop{false};

    Server()
    {
        InitializeCriticalSection(&lock);
    }
};

Server& server()
{
    static Server instance;
    return instance;
}

void note_memory(Server& srv, MemStatus status)
{
    if (status == MemStatus::Ok)
        ++srv.memory_reads;
    else if (status == MemStatus::Unstable)
        ++srv.memory_unstable;
    else
        ++srv.memory_rejected;
}

void log_start_failure(Server& srv, const char* what, unsigned wanted, int error_code)
{
    srv.started = true;
    srv.listening = false;
    srv.port = wanted;
    ++srv.errors;
    if (!srv.failure_logged)
    {
        srv.failure_logged = true;
        char message[160];
        std::snprintf(message, sizeof(message), "PSU debug socket: %s failed (error %d)\n", what, error_code);
        OutputDebugStringA(message);
    }
}

unsigned resolve_port(unsigned port)
{
    if (port != 0)
        return port;
    char buffer[32] = {};
    const DWORD length = GetEnvironmentVariableA("PSU_DEBUG_PORT", buffer, static_cast<DWORD>(sizeof(buffer)));
    if (length > 0 && length < sizeof(buffer))
    {
        char* end = nullptr;
        const unsigned long value = std::strtoul(buffer, &end, 10);
        if (end && *end == 0 && value > 0 && value <= 65535)
            return static_cast<unsigned>(value);
    }
    return 27099u;
}

/* ------------------------------------------------------------------ */
/* Worker side: owns every socket.                                     */
/* ------------------------------------------------------------------ */

void worker_close_client(Server& srv, unsigned index)
{
    Client& client = srv.clients[index];
    const bool was_active = client.active;
    if (client.socket != INVALID_SOCKET)
    {
        closesocket(client.socket);
        client.socket = INVALID_SOCKET;
    }
    client.active = false;
    client.closing = false;
    client.connection = 0;
    client.in_length = 0;
    client.out_offset = 0;
    client.out_length = 0;
    if (was_active)
    {
        EnterCriticalSection(&srv.lock);
        if (srv.client_count > 0)
            --srv.client_count;
        LeaveCriticalSection(&srv.lock);
    }
}

void compact_output(Client& client)
{
    if (client.out_offset == 0)
        return;
    if (client.out_offset >= client.out_length)
    {
        client.out_offset = 0;
        client.out_length = 0;
        return;
    }
    const size_t pending = client.out_length - client.out_offset;
    std::memmove(client.out, client.out + client.out_offset, pending);
    client.out_length = pending;
    client.out_offset = 0;
}

void worker_queue_direct(Server& srv, unsigned index, const char* message, bool close_after)
{
    Client& client = srv.clients[index];
    if (!client.active)
        return;
    compact_output(client);
    const size_t length = std::strlen(message);
    const size_t pending = client.out_length - client.out_offset;
    const size_t room = kClientOutCapacity - pending;
    const size_t copy = length < room ? length : room;
    if (copy)
    {
        std::memcpy(client.out + client.out_length, message, copy);
        client.out_length += copy;
    }
    if (close_after)
        client.closing = true;
}

bool worker_enqueue_line(Server& srv, unsigned client_index, const char* line, size_t length)
{
    EnterCriticalSection(&srv.lock);
    int free_index = -1;
    for (unsigned i = 0; i < kSlots; ++i)
    {
        if (srv.slots[i].state == Slot::Free)
        {
            free_index = static_cast<int>(i);
            break;
        }
    }
    if (free_index < 0)
    {
        ++srv.errors;
        ++srv.dropped;
        LeaveCriticalSection(&srv.lock);
        worker_queue_direct(srv, client_index,
                            "{\"ok\":false,\"error\":{\"code\":\"busy\",\"message\":\"too many pending requests\"}}\n", true);
        return false;
    }
    Slot& slot = srv.slots[free_index];
    slot.state = Slot::RequestReady;
    slot.client = client_index;
    slot.connection = srv.clients[client_index].connection;
    slot.sequence = srv.next_sequence++;
    slot.request_length = static_cast<uint32_t>(length);
    if (length)
        std::memcpy(slot.request, line, length);
    slot.request[length] = 0;
    slot.response_length = 0;
    srv.ready_queue[srv.ready_count++] = static_cast<unsigned>(free_index);
    LeaveCriticalSection(&srv.lock);
    return true;
}

void worker_read_client(Server& srv, unsigned index)
{
    Client& client = srv.clients[index];
    if (!client.active || client.closing)
        return;
    char buffer[4096];
    for (;;)
    {
        const int received = recv(client.socket, buffer, static_cast<int>(sizeof(buffer)), 0);
        if (received == 0)
        {
            worker_close_client(srv, index);
            return;
        }
        if (received < 0)
        {
            const int error_code = WSAGetLastError();
            if (error_code == WSAEWOULDBLOCK)
                return;
            EnterCriticalSection(&srv.lock);
            ++srv.errors;
            LeaveCriticalSection(&srv.lock);
            worker_close_client(srv, index);
            return;
        }
        for (int k = 0; k < received; ++k)
        {
            const char ch = buffer[k];
            if (ch == '\n')
            {
                size_t length = client.in_length;
                if (length > 0 && client.in[length - 1] == '\r')
                    --length;
                client.in_length = 0;
                worker_enqueue_line(srv, index, client.in, length);
                if (!client.active || client.closing)
                    return;
                continue;
            }
            if (client.in_length >= kMaxLine)
            {
                EnterCriticalSection(&srv.lock);
                ++srv.errors;
                ++srv.dropped;
                LeaveCriticalSection(&srv.lock);
                worker_queue_direct(
                    srv, index,
                    "{\"ok\":false,\"error\":{\"code\":\"too_large\",\"message\":\"request line exceeds 8192 bytes\"}}\n",
                    true);
                client.in_length = 0;
                return;
            }
            client.in[client.in_length++] = ch;
        }
    }
}

void worker_flush_client(Server& srv, unsigned index)
{
    Client& client = srv.clients[index];
    if (!client.active)
        return;
    while (client.out_offset < client.out_length)
    {
        const int sent = send(client.socket, client.out + client.out_offset,
                              static_cast<int>(client.out_length - client.out_offset), 0);
        if (sent > 0)
        {
            client.out_offset += static_cast<size_t>(sent);
            continue;
        }
        if (sent == 0)
        {
            worker_close_client(srv, index);
            return;
        }
        const int error_code = WSAGetLastError();
        if (error_code == WSAEWOULDBLOCK)
            break;
        EnterCriticalSection(&srv.lock);
        ++srv.errors;
        LeaveCriticalSection(&srv.lock);
        worker_close_client(srv, index);
        return;
    }
    if (client.out_offset == client.out_length)
    {
        client.out_offset = 0;
        client.out_length = 0;
        if (client.closing)
            worker_close_client(srv, index);
    }
    else if (client.out_offset > kClientOutCapacity / 2)
    {
        compact_output(client);
    }
}

void worker_accept_clients(Server& srv)
{
    for (;;)
    {
        const SOCKET incoming = accept(srv.listen_socket, nullptr, nullptr);
        if (incoming == INVALID_SOCKET)
        {
            const int error_code = WSAGetLastError();
            if (error_code != WSAEWOULDBLOCK && error_code != WSAECONNRESET)
            {
                EnterCriticalSection(&srv.lock);
                ++srv.errors;
                LeaveCriticalSection(&srv.lock);
            }
            return;
        }
        int slot = -1;
        for (unsigned i = 0; i < kMaxClients; ++i)
        {
            if (!srv.clients[i].active)
            {
                slot = static_cast<int>(i);
                break;
            }
        }
        if (slot < 0)
        {
            closesocket(incoming);
            EnterCriticalSection(&srv.lock);
            ++srv.errors;
            ++srv.dropped;
            LeaveCriticalSection(&srv.lock);
            continue;
        }
        u_long nonblocking = 1;
        if (ioctlsocket(incoming, FIONBIO, &nonblocking) != 0)
        {
            closesocket(incoming);
            EnterCriticalSection(&srv.lock);
            ++srv.errors;
            LeaveCriticalSection(&srv.lock);
            continue;
        }
        BOOL no_delay = TRUE;
        (void)setsockopt(incoming, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&no_delay),
                         sizeof(no_delay));
        Client& client = srv.clients[slot];
        client.socket = incoming;
        client.active = true;
        client.closing = false;
        client.connection = srv.next_connection++;
        client.in_length = 0;
        client.out_offset = 0;
        client.out_length = 0;
        EnterCriticalSection(&srv.lock);
        ++srv.client_count;
        LeaveCriticalSection(&srv.lock);
    }
}

void worker_ingest_responses(Server& srv)
{
    for (;;)
    {
        int found = -1;
        unsigned long long oldest = 0;
        EnterCriticalSection(&srv.lock);
        for (unsigned i = 0; i < kSlots; ++i)
        {
            const Slot& slot = srv.slots[i];
            if (slot.state != Slot::ResponseReady)
                continue;
            if (found < 0 || slot.sequence < oldest)
            {
                found = static_cast<int>(i);
                oldest = slot.sequence;
            }
        }
        if (found < 0)
        {
            LeaveCriticalSection(&srv.lock);
            return;
        }
        Slot& slot = srv.slots[found];
        const unsigned client_index = slot.client;
        const bool deliver = client_index < kMaxClients && srv.clients[client_index].active &&
                             srv.clients[client_index].connection == slot.connection &&
                             !srv.clients[client_index].closing;
        if (!deliver)
        {
            slot.state = Slot::Free;
            slot.response_length = 0;
            LeaveCriticalSection(&srv.lock);
            continue;
        }
        Client& client = srv.clients[client_index];
        compact_output(client);
        const size_t pending = client.out_length - client.out_offset;
        if (pending + slot.response_length > kClientOutCapacity)
        {
            LeaveCriticalSection(&srv.lock);
            return;
        }
        if (slot.response_length)
            std::memcpy(client.out + client.out_length, slot.response, slot.response_length);
        client.out_length += slot.response_length;
        slot.state = Slot::Free;
        slot.response_length = 0;
        LeaveCriticalSection(&srv.lock);
    }
}

DWORD WINAPI worker_main(LPVOID parameter)
{
    Server& srv = *static_cast<Server*>(parameter);
    while (!srv.stop.load(std::memory_order_relaxed))
    {
        worker_ingest_responses(srv);
        for (unsigned i = 0; i < kMaxClients; ++i)
        {
            if (srv.clients[i].active)
                worker_flush_client(srv, i);
        }
        fd_set read_set;
        fd_set write_set;
        FD_ZERO(&read_set);
        FD_ZERO(&write_set);
        if (srv.listen_socket != INVALID_SOCKET)
            FD_SET(srv.listen_socket, &read_set);
        for (unsigned i = 0; i < kMaxClients; ++i)
        {
            Client& client = srv.clients[i];
            if (!client.active)
                continue;
            if (!client.closing)
                FD_SET(client.socket, &read_set);
            if (client.out_offset < client.out_length)
                FD_SET(client.socket, &write_set);
        }
        timeval timeout{};
        timeout.tv_sec = 0;
        timeout.tv_usec = 10000;
        const int ready = select(0, &read_set, &write_set, nullptr, &timeout);
        if (ready == SOCKET_ERROR)
        {
            const int error_code = WSAGetLastError();
            if (error_code == WSAEINTR)
                continue;
            EnterCriticalSection(&srv.lock);
            ++srv.errors;
            LeaveCriticalSection(&srv.lock);
            Sleep(10);
            continue;
        }
        if (ready <= 0)
            continue;
        if (srv.listen_socket != INVALID_SOCKET && FD_ISSET(srv.listen_socket, &read_set))
            worker_accept_clients(srv);
        for (unsigned i = 0; i < kMaxClients; ++i)
        {
            if (!srv.clients[i].active)
                continue;
            const SOCKET socket = srv.clients[i].socket;
            if (FD_ISSET(socket, &read_set))
                worker_read_client(srv, i);
            if (!srv.clients[i].active || srv.clients[i].socket != socket)
                continue;
            if (FD_ISSET(socket, &write_set))
                worker_flush_client(srv, i);
        }
    }
    for (unsigned i = 0; i < kMaxClients; ++i)
    {
        if (srv.clients[i].active)
            worker_close_client(srv, i);
    }
    if (srv.listen_socket != INVALID_SOCKET)
    {
        closesocket(srv.listen_socket);
        srv.listen_socket = INVALID_SOCKET;
    }
    EnterCriticalSection(&srv.lock);
    srv.listening = false;
    srv.client_count = 0;
    srv.worker_running = false;
    LeaveCriticalSection(&srv.lock);
    return 0;
}

/* ------------------------------------------------------------------ */
/* Game-thread side: request handling.                                 */
/* ------------------------------------------------------------------ */

const char* kind_name(Kind kind)
{
    switch (kind)
    {
    case Kind::Bool:
        return "bool";
    case Kind::Int:
        return "int";
    case Kind::UInt:
        return "uint";
    case Kind::UInt64:
        return "uint64";
    case Kind::Float:
        return "float";
    case Kind::Text:
        return "text";
    case Kind::Action:
        return "action";
    }
    return "text";
}

void write_value(json::Writer& writer, const Value& value)
{
    switch (value.kind)
    {
    case Kind::Bool:
        writer.boolean(value.b);
        break;
    case Kind::Int:
        writer.integer(value.i);
        break;
    case Kind::UInt:
        writer.uinteger(value.u);
        break;
    case Kind::UInt64:
        writer.uinteger(value.u);
        break;
    case Kind::Float:
        writer.number(value.f);
        break;
    case Kind::Text:
        writer.string(value.text);
        break;
    case Kind::Action:
        writer.boolean(value.b);
        break;
    default:
        writer.null_value();
        break;
    }
}

void write_field_descriptor(json::Writer& writer, const FieldDef& field, const Runtime& runtime)
{
    writer.begin_object();
    writer.key("id");
    writer.string(field.id ? field.id : "");
    writer.key("label");
    writer.string(field.label ? field.label : "");
    writer.key("kind");
    writer.string(kind_name(field.kind));
    writer.key("flags");
    writer.uinteger(field.flags);
    writer.key("readOnly");
    writer.boolean((field.flags & F_READ_ONLY) != 0 || field.write == nullptr);
    writer.key("sessionOnly");
    writer.boolean((field.flags & F_SESSION_ONLY) != 0);
    writer.key("available");
    writer.boolean(field_available(field, runtime));
    writer.key("source");
    writer.string(field.source ? field.source : "");
    switch (field.kind)
    {
    case Kind::Int:
        writer.key("min");
        writer.integer(field.min_i);
        writer.key("max");
        writer.integer(field.max_i);
        break;
    case Kind::UInt:
        writer.key("min");
        writer.uinteger(field.min_i < 0 ? 0u : static_cast<uint64_t>(field.min_i));
        writer.key("max");
        writer.uinteger(field.max_u);
        break;
    case Kind::UInt64:
        writer.key("max");
        writer.uinteger(field.max_u);
        break;
    case Kind::Float:
        writer.key("min");
        writer.number(field.min_f);
        writer.key("max");
        writer.number(field.max_f);
        break;
    default:
        break;
    }
    if (field.choices && field.choice_count)
    {
        writer.key("choices");
        writer.begin_array();
        for (unsigned i = 0; i < field.choice_count; ++i)
        {
            writer.begin_object();
            writer.key("label");
            writer.string(field.choices[i].label ? field.choices[i].label : "");
            writer.key("value");
            writer.integer(field.choices[i].value);
            writer.end_object();
        }
        writer.end_array();
    }
    writer.end_object();
}

const char* status_message(FieldStatus status)
{
    switch (status)
    {
    case FieldStatus::Ok:
        return "ok";
    case FieldStatus::Unknown:
        return "unknown field";
    case FieldStatus::Unavailable:
        return "field unavailable";
    case FieldStatus::ReadOnly:
        return "field is read-only";
    case FieldStatus::Invalid:
        return "value does not match the field type or range";
    default:
        return "field write failed";
    }
}

const char* memory_message(MemStatus status)
{
    switch (status)
    {
    case MemStatus::Ok:
        return "ok";
    case MemStatus::Invalid:
        return "address is outside the readable range";
    case MemStatus::Unmapped:
        return "memory is not mapped";
    case MemStatus::Unstable:
        return "memory changed while reading";
    default:
        return "length exceeds limit";
    }
}

bool is_scalar_node(const json::Node* node)
{
    if (!node)
        return false;
    switch (node->type)
    {
    case json::Type::Null:
    case json::Type::Bool:
    case json::Type::Int:
    case json::Type::Float:
    case json::Type::String:
        return true;
    default:
        return false;
    }
}

void write_scalar_node(json::Writer& writer, const json::Node& node)
{
    switch (node.type)
    {
    case json::Type::Null:
        writer.null_value();
        break;
    case json::Type::Bool:
        writer.boolean(node.boolean);
        break;
    case json::Type::Int:
        writer.integer(node.integer);
        break;
    case json::Type::Float:
        writer.number(node.real);
        break;
    case json::Type::String:
        writer.string(node.string, node.length);
        break;
    default:
        writer.null_value();
        break;
    }
}

void write_id_member(json::Writer& writer, const json::Node* id)
{
    if (!is_scalar_node(id))
        return;
    writer.key("id");
    write_scalar_node(writer, *id);
}

const json::Node* member_last(const json::Doc& doc, const json::Node* object, const char* key)
{
    if (!object || object->type != json::Type::Object || !key)
        return nullptr;
    const size_t length = std::strlen(key);
    const json::Node* found = nullptr;
    const size_t count = doc.count(object);
    for (size_t i = 0; i < count; ++i)
    {
        const json::Node* child = doc.child(object, i);
        if (child && child->key_length == length && std::memcmp(child->key, key, length) == 0)
            found = child;
    }
    return found;
}

void write_error_body(json::Writer& writer, const json::Node* id, const char* code, const char* message)
{
    writer.begin_object();
    writer.key("ok");
    writer.boolean(false);
    write_id_member(writer, id);
    writer.key("error");
    writer.begin_object();
    writer.key("code");
    writer.string(code);
    writer.key("message");
    writer.string(message);
    writer.end_object();
    writer.end_object();
}

void respond_error(json::Writer& writer, const json::Node* id, const char* code, const char* message)
{
    writer.reset();
    write_error_body(writer, id, code, message);
}

void begin_ok(json::Writer& writer, const json::Node* id)
{
    writer.begin_object();
    writer.key("ok");
    writer.boolean(true);
    write_id_member(writer, id);
    writer.key("result");
}

uint32_t finish_response(json::Writer& writer, const json::Node* id, char* out, size_t out_capacity)
{
    if (!writer.ok())
    {
        writer.reset();
        write_error_body(writer, id, "too_large", "response exceeds limit");
    }
    size_t length = writer.finish();
    if (length + 1 >= out_capacity)
    {
        static const char fallback[] =
            "{\"ok\":false,\"error\":{\"code\":\"too_large\",\"message\":\"response exceeds limit\"}}\n";
        const size_t n = sizeof(fallback) - 1 < out_capacity ? sizeof(fallback) - 1 : out_capacity - 1;
        std::memcpy(out, fallback, n);
        out[n] = 0;
        return static_cast<uint32_t>(n);
    }
    out[length++] = '\n';
    out[length] = 0;
    return static_cast<uint32_t>(length);
}

struct RequestResult
{
    bool deferred = false;
    bool error = false;
    uint32_t response_length = 0;
};

RequestResult done_result(bool error, uint32_t response_length)
{
    RequestResult result;
    result.deferred = false;
    result.error = error;
    result.response_length = response_length;
    return result;
}

/* ------------------------------------------------------------------ */
/* JSON value conversion helpers.                                      */
/* ------------------------------------------------------------------ */

bool node_to_u64(const json::Node& node, uint64_t& out)
{
    if (node.type == json::Type::Int)
    {
        if (node.integer < 0)
            return false;
        out = static_cast<uint64_t>(node.integer);
        return true;
    }
    if (node.type == json::Type::Float)
    {
        const double value = node.real;
        if (!std::isfinite(value) || value < 0 || std::floor(value) != value || value >= 18446744073709551616.0)
            return false;
        out = static_cast<uint64_t>(value);
        return true;
    }
    return false;
}

bool parse_hex_address(const json::Node& node, uint32_t& out)
{
    if (node.length < 3 || node.string[0] != '0' || (node.string[1] != 'x' && node.string[1] != 'X'))
        return false;
    uint64_t value = 0;
    for (size_t i = 2; i < node.length; ++i)
    {
        const char c = node.string[i];
        int digit = -1;
        if (c >= '0' && c <= '9')
            digit = c - '0';
        else if (c >= 'a' && c <= 'f')
            digit = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F')
            digit = c - 'A' + 10;
        if (digit < 0)
            return false;
        value = (value << 4) | static_cast<unsigned>(digit);
        if (value > 0xFFFFFFFFull)
            return false;
    }
    out = static_cast<uint32_t>(value);
    return true;
}

bool parse_address_node(const json::Node& node, uint32_t& out)
{
    if (node.type == json::Type::String)
        return parse_hex_address(node, out);
    uint64_t value = 0;
    if (!node_to_u64(node, value) || value > 0xFFFFFFFFull)
        return false;
    out = static_cast<uint32_t>(value);
    return true;
}

bool value_from_node(const FieldDef& field, const json::Node& node, Value& out)
{
    out = Value();
    switch (field.kind)
    {
    case Kind::Bool:
    case Kind::Action:
        if (node.type != json::Type::Bool)
            return false;
        out.kind = Kind::Bool;
        out.b = node.boolean;
        return true;
    case Kind::Int:
    {
        if (node.type == json::Type::Int)
        {
            out.kind = Kind::Int;
            out.i = node.integer;
            return true;
        }
        if (node.type == json::Type::Float)
        {
            const double value = node.real;
            if (!std::isfinite(value) || std::floor(value) != value || value < -9223372036854775808.0 ||
                value >= 9223372036854775808.0)
                return false;
            out.kind = Kind::Int;
            out.i = static_cast<int64_t>(value);
            return true;
        }
        return false;
    }
    case Kind::UInt:
    {
        uint64_t value = 0;
        if (!node_to_u64(node, value) || value > 0xFFFFFFFFull)
            return false;
        out.kind = Kind::UInt;
        out.u = value;
        return true;
    }
    case Kind::UInt64:
    {
        uint64_t value = 0;
        if (!node_to_u64(node, value))
            return false;
        out.kind = Kind::UInt64;
        out.u = value;
        return true;
    }
    case Kind::Float:
    {
        double value = 0;
        if (node.type == json::Type::Int)
            value = static_cast<double>(node.integer);
        else if (node.type == json::Type::Float)
            value = node.real;
        else
            return false;
        out.kind = Kind::Float;
        out.f = value;
        return true;
    }
    case Kind::Text:
        return false;
    }
    return false;
}

/* ------------------------------------------------------------------ */
/* Named AOTI struct schemas.                                          */
/* ------------------------------------------------------------------ */

enum class FieldFormat : unsigned char
{
    U8,
    U16,
    U32,
    U64,
    I8,
    I16,
    I32,
    I64,
    F32,
    F64,
    Ptr,
    Bytes
};

struct TypeEntry
{
    const char* name;
    FieldFormat format;
    uint32_t size;
};

const TypeEntry kTypeEntries[] = {
    {"u8", FieldFormat::U8, 1},   {"u16", FieldFormat::U16, 2}, {"u32", FieldFormat::U32, 4},
    {"u64", FieldFormat::U64, 8}, {"i8", FieldFormat::I8, 1},   {"i16", FieldFormat::I16, 2},
    {"i32", FieldFormat::I32, 4}, {"i64", FieldFormat::I64, 8}, {"f32", FieldFormat::F32, 4},
    {"f64", FieldFormat::F64, 8}, {"ptr", FieldFormat::Ptr, 4},
};

bool format_for_type(const char* name, FieldFormat& format, uint32_t& size)
{
    for (const TypeEntry& entry : kTypeEntries)
    {
        if (std::strcmp(entry.name, name) == 0)
        {
            format = entry.format;
            size = entry.size;
            return true;
        }
    }
    return false;
}

uint32_t format_size(FieldFormat format)
{
    switch (format)
    {
    case FieldFormat::U8:
    case FieldFormat::I8:
    case FieldFormat::Bytes:
        return 1;
    case FieldFormat::U16:
    case FieldFormat::I16:
        return 2;
    case FieldFormat::U32:
    case FieldFormat::I32:
    case FieldFormat::F32:
    case FieldFormat::Ptr:
        return 4;
    case FieldFormat::U64:
    case FieldFormat::I64:
    case FieldFormat::F64:
        return 8;
    }
    return 1;
}

struct SchemaField
{
    const char* name = "";
    const char* type = "";
    uint32_t offset = 0;
    uint32_t count = 1;
};

enum class SchemaBase : unsigned char
{
    CameraCore,
    CsdCanvas,
    JoystickAction,
    JoystickDevice,
    SeOwner
};

struct Schema
{
    const char* name = "";
    const char* description = "";
    SchemaBase base = SchemaBase::CameraCore;
    unsigned index = 0;
    SchemaField fields[12];
    unsigned field_count = 0;
};

void add_schema_field(Schema& schema, const char* name, const char* type, uint32_t offset, uint32_t count = 1)
{
    if (schema.field_count < 12)
        schema.fields[schema.field_count++] = {name, type, offset, count};
}

void add_canvas_fields(Schema& schema, const EngineAnchors& anchors)
{
    add_schema_field(schema, "width", "f32", anchors.canvas_width_off);
    add_schema_field(schema, "height", "f32", anchors.canvas_height_off);
    add_schema_field(schema, "inv_width", "f32", anchors.canvas_inv_width_off);
    add_schema_field(schema, "inv_height", "f32", anchors.canvas_inv_height_off);
    add_schema_field(schema, "origin_x", "f32", anchors.canvas_origin_x_off);
    add_schema_field(schema, "origin_y", "f32", anchors.canvas_origin_y_off);
    add_schema_field(schema, "aspect", "f32", anchors.canvas_aspect_off);
}

unsigned build_schemas(const EngineAnchors& anchors, Schema* schemas)
{
    unsigned count = 0;
    {
        Schema& schema = schemas[count++];
        schema.name = "camera_core";
        schema.description = "live camera core resolved from camera_index and camera_table entry+4";
        schema.base = SchemaBase::CameraCore;
        add_schema_field(schema, "view", "f32", anchors.camera_view_off, 16);
        add_schema_field(schema, "inverse", "f32", anchors.camera_inverse_off, 16);
        add_schema_field(schema, "projection", "f32", anchors.camera_projection_off, 16);
        add_schema_field(schema, "direction", "f32", anchors.camera_direction_off, 6);
    }
    for (unsigned canvas = 0; canvas < 2; ++canvas)
    {
        Schema& schema = schemas[count++];
        schema.name = canvas == 0 ? "csd_canvas0" : "csd_canvas1";
        schema.description = "native CSD canvas record";
        schema.base = SchemaBase::CsdCanvas;
        schema.index = canvas;
        add_canvas_fields(schema, anchors);
    }
    for (unsigned pad = 0; pad < 2; ++pad)
    {
        Schema& schema = schemas[count++];
        schema.name = pad == 0 ? "joystick_action0" : "joystick_action1";
        schema.description = "native joystick action state record (index*0x24)";
        schema.base = SchemaBase::JoystickAction;
        schema.index = pad;
        add_schema_field(schema, "current_mask", "u32", 0x00);
        add_schema_field(schema, "complement", "u32", 0x04);
        add_schema_field(schema, "pressed", "u32", 0x08);
        add_schema_field(schema, "released", "u32", 0x0C);
        add_schema_field(schema, "primary_x", "f32", 0x10);
        add_schema_field(schema, "primary_y", "f32", 0x14);
        add_schema_field(schema, "secondary_x", "f32", 0x18);
        add_schema_field(schema, "secondary_y", "f32", 0x1C);
        add_schema_field(schema, "enabled", "u32", 0x20);
    }
    for (unsigned pad = 0; pad < 2; ++pad)
    {
        Schema& schema = schemas[count++];
        schema.name = pad == 0 ? "joystick_device0" : "joystick_device1";
        schema.description = "native joystick device record (index*0x84)";
        schema.base = SchemaBase::JoystickDevice;
        schema.index = pad;
        add_schema_field(schema, "device", "ptr", 0x2C);
        add_schema_field(schema, "x_min", "i32", 0x6C);
        add_schema_field(schema, "x_max", "i32", 0x70);
        add_schema_field(schema, "y_min", "i32", 0x74);
        add_schema_field(schema, "y_max", "i32", 0x78);
        add_schema_field(schema, "ff_actuators", "u32", 0x7C);
    }
    {
        Schema& schema = schemas[count++];
        schema.name = "se_owner";
        schema.description = "SE owner resolved from [audio_se_owner_ptr]";
        schema.base = SchemaBase::SeOwner;
        add_schema_field(schema, "active", "u32", anchors.se_active_count_off);
        add_schema_field(schema, "origin", "f32", anchors.se_listener_origin_off, 3);
        add_schema_field(schema, "look", "f32", anchors.se_listener_look_off, 3);
        add_schema_field(schema, "gain", "f32", anchors.se_gain_off);
        add_schema_field(schema, "focus", "u8", anchors.se_focus_off);
    }
    return count;
}

void write_schema(json::Writer& writer, const Schema& schema)
{
    writer.begin_object();
    writer.key("name");
    writer.string(schema.name);
    writer.key("description");
    writer.string(schema.description);
    writer.key("fields");
    writer.begin_array();
    for (unsigned i = 0; i < schema.field_count; ++i)
    {
        const SchemaField& field = schema.fields[i];
        writer.begin_object();
        writer.key("name");
        writer.string(field.name);
        writer.key("type");
        writer.string(field.type);
        writer.key("offset");
        writer.uinteger(field.offset);
        writer.key("count");
        writer.uinteger(field.count);
        writer.end_object();
    }
    writer.end_array();
    writer.end_object();
}

struct ReadField
{
    char name[192] = {};
    char type[16] = {};
    uint32_t offset = 0;
    uint32_t size = 0;
    uint32_t count = 1;
    FieldFormat format = FieldFormat::U32;
};

enum class FieldParse
{
    Ok,
    Invalid,
    TooLarge
};

FieldParse parse_field_type(const json::Node& node, ReadField& field)
{
    const char* text = node.string;
    const size_t length = node.length;
    for (const TypeEntry& entry : kTypeEntries)
    {
        const size_t name_length = std::strlen(entry.name);
        if (length == name_length && std::memcmp(text, entry.name, name_length) == 0)
        {
            field.format = entry.format;
            field.size = entry.size;
            field.count = 1;
            std::memcpy(field.type, entry.name, name_length + 1);
            return FieldParse::Ok;
        }
    }
    static const char kPrefix[] = "bytes:";
    if (length > 6 && std::memcmp(text, kPrefix, 6) == 0)
    {
        uint64_t bytes = 0;
        for (size_t i = 6; i < length; ++i)
        {
            const char c = text[i];
            if (c < '0' || c > '9')
                return FieldParse::Invalid;
            bytes = bytes * 10 + static_cast<unsigned>(c - '0');
            if (bytes > 1000000)
                return FieldParse::TooLarge;
        }
        if (bytes == 0)
            return FieldParse::Invalid;
        if (bytes > 64)
            return FieldParse::TooLarge;
        field.format = FieldFormat::Bytes;
        field.size = static_cast<uint32_t>(bytes);
        field.count = 1;
        std::snprintf(field.type, sizeof(field.type), "bytes:%u", static_cast<unsigned>(bytes));
        return FieldParse::Ok;
    }
    return FieldParse::Invalid;
}

void write_typed_scalar(json::Writer& writer, FieldFormat format, const unsigned char* raw)
{
    switch (format)
    {
    case FieldFormat::U8:
    {
        uint8_t value = 0;
        std::memcpy(&value, raw, sizeof(value));
        writer.uinteger(value);
        break;
    }
    case FieldFormat::U16:
    {
        uint16_t value = 0;
        std::memcpy(&value, raw, sizeof(value));
        writer.uinteger(value);
        break;
    }
    case FieldFormat::U32:
    {
        uint32_t value = 0;
        std::memcpy(&value, raw, sizeof(value));
        writer.uinteger(value);
        break;
    }
    case FieldFormat::U64:
    {
        uint64_t value = 0;
        std::memcpy(&value, raw, sizeof(value));
        writer.uinteger(value);
        break;
    }
    case FieldFormat::I8:
    {
        int8_t value = 0;
        std::memcpy(&value, raw, sizeof(value));
        writer.integer(value);
        break;
    }
    case FieldFormat::I16:
    {
        int16_t value = 0;
        std::memcpy(&value, raw, sizeof(value));
        writer.integer(value);
        break;
    }
    case FieldFormat::I32:
    {
        int32_t value = 0;
        std::memcpy(&value, raw, sizeof(value));
        writer.integer(value);
        break;
    }
    case FieldFormat::I64:
    {
        int64_t value = 0;
        std::memcpy(&value, raw, sizeof(value));
        writer.integer(value);
        break;
    }
    case FieldFormat::F32:
    {
        float value = 0;
        std::memcpy(&value, raw, sizeof(value));
        writer.number(static_cast<double>(value));
        break;
    }
    case FieldFormat::F64:
    {
        double value = 0;
        std::memcpy(&value, raw, sizeof(value));
        writer.number(value);
        break;
    }
    case FieldFormat::Ptr:
    {
        uint32_t value = 0;
        std::memcpy(&value, raw, sizeof(value));
        writer.uinteger(value);
        break;
    }
    case FieldFormat::Bytes:
        break;
    }
}

void write_typed_value(json::Writer& writer, const ReadField& field, const unsigned char* raw)
{
    if (field.format == FieldFormat::Bytes)
    {
        static const char digits[] = "0123456789abcdef";
        char hex[129];
        const size_t length = field.size > 64 ? 64 : field.size;
        for (size_t i = 0; i < length; ++i)
        {
            hex[i * 2] = digits[raw[i] >> 4];
            hex[i * 2 + 1] = digits[raw[i] & 0x0F];
        }
        hex[length * 2] = 0;
        writer.string(hex, length * 2);
        return;
    }
    const uint32_t element_size = format_size(field.format);
    if (field.count > 1)
    {
        writer.begin_array();
        for (uint32_t i = 0; i < field.count; ++i)
            write_typed_scalar(writer, field.format, raw + i * element_size);
        writer.end_array();
    }
    else
    {
        write_typed_scalar(writer, field.format, raw);
    }
}

void write_struct_field(json::Writer& writer, Server& srv, SafeMemory* memory, uint32_t base, const ReadField& field,
                        bool& partial)
{
    unsigned char raw[64] = {};
    bool ok = false;
    const char* error_code = nullptr;
    if (!memory)
    {
        error_code = "unavailable";
    }
    else
    {
        const uint64_t address = static_cast<uint64_t>(base) + field.offset;
        if (address > 0xFFFFFFFFull)
        {
            error_code = "invalid_address";
        }
        else if (field.size == 0 || field.size > 64)
        {
            error_code = "too_large";
        }
        else
        {
            const MemStatus status = memory->read(static_cast<uint32_t>(address), raw, field.size);
            note_memory(srv, status);
            if (status == MemStatus::Ok)
                ok = true;
            else
                error_code = mem_status_name(status);
        }
    }
    if (!ok)
        partial = true;
    writer.begin_object();
    writer.key("name");
    writer.string(field.name);
    writer.key("type");
    writer.string(field.type);
    writer.key("status");
    writer.string(ok ? "ok" : "error");
    writer.key("value");
    if (ok)
        write_typed_value(writer, field, raw);
    else
        writer.null_value();
    if (!ok)
    {
        writer.key("error");
        writer.string(error_code ? error_code : "failed");
    }
    writer.end_object();
}

bool read_u32_checked(Server& srv, SafeMemory* memory, uint32_t address, uint32_t& out)
{
    if (!memory)
        return false;
    const MemStatus status = memory->read(address, &out, sizeof(out));
    note_memory(srv, status);
    return status == MemStatus::Ok;
}

bool resolve_named_base(Server& srv, SafeMemory* memory, const EngineAnchors& anchors, const Schema& schema,
                        uint32_t& base)
{
    switch (schema.base)
    {
    case SchemaBase::CameraCore:
    {
        uint32_t index = 0;
        uint32_t entry = 0;
        uint32_t core = 0;
        if (!read_u32_checked(srv, memory, anchors.camera_index, index) || index >= 10)
            return false;
        if (!read_u32_checked(srv, memory, anchors.camera_table + index * 4u, entry) || !entry)
            return false;
        if (!read_u32_checked(srv, memory, entry + 4u, core) || !core)
            return false;
        base = core;
        return true;
    }
    case SchemaBase::CsdCanvas:
        base = schema.index ? anchors.csd_canvas1 : anchors.csd_canvas0;
        return true;
    case SchemaBase::JoystickAction:
        base = anchors.joystick_actions + schema.index * 0x24u;
        return true;
    case SchemaBase::JoystickDevice:
        base = anchors.joystick_devices + schema.index * 0x84u;
        return true;
    case SchemaBase::SeOwner:
    {
        uint32_t owner = 0;
        if (!read_u32_checked(srv, memory, anchors.audio_se_owner_ptr, owner) || !owner)
            return false;
        base = owner;
        return true;
    }
    }
    return false;
}

struct RequestContext
{
    Server* srv = nullptr;
    const DebugCatalog* catalog = nullptr;
    const PsuDebugSnapshot* snapshot = nullptr;
    unsigned executable = 0;
    SafeMemory* memory = nullptr;
    PsuDebugCommand* command_out = nullptr;
    const SocketInfo* info = nullptr;
    PsuDebugCommand unused_command{};
    Runtime read_runtime{};
};

void init_context(RequestContext& ctx, Server& srv, const DebugCatalog& catalog, const PsuDebugSnapshot* snapshot,
                  unsigned executable, SafeMemory* memory, PsuDebugCommand* command_out, const SocketInfo& info)
{
    ctx.srv = &srv;
    ctx.catalog = &catalog;
    ctx.snapshot = snapshot;
    ctx.executable = executable;
    ctx.memory = memory;
    ctx.command_out = command_out;
    ctx.info = &info;
    ctx.unused_command = PsuDebugCommand{};
    ctx.read_runtime = Runtime{};
    ctx.read_runtime.snapshot = snapshot;
    ctx.read_runtime.command = &ctx.unused_command;
    ctx.read_runtime.memory = memory;
    ctx.read_runtime.socket = &info;
    ctx.read_runtime.executable = executable;
    ctx.read_runtime.writable = false;
}

RequestResult handle_list(RequestContext& ctx, const json::Node* id, char* out, size_t out_capacity)
{
    json::Writer writer(out, kMaxResponse);
    begin_ok(writer, id);
    writer.begin_object();
    writer.key("windows");
    writer.begin_array();
    const DebugCatalog& catalog = *ctx.catalog;
    for (std::size_t wi = 0; wi < catalog.window_count(); ++wi)
    {
        const WindowDef* window = catalog.window_at(wi);
        if (!window)
            continue;
        writer.begin_object();
        writer.key("id");
        writer.string(window->id ? window->id : "");
        writer.key("title");
        writer.string(window->title ? window->title : "");
        writer.key("sections");
        writer.begin_array();
        for (std::size_t si = 0; si < catalog.section_count(); ++si)
        {
            const SectionDef* section = catalog.section_at(si);
            if (!section || std::strcmp(section->window, window->id) != 0)
                continue;
            writer.begin_object();
            writer.key("id");
            writer.string(section->id ? section->id : "");
            writer.key("title");
            writer.string(section->title ? section->title : "");
            writer.key("fields");
            writer.begin_array();
            for (std::size_t fi = 0; fi < catalog.field_count(); ++fi)
            {
                const FieldDef* field = catalog.field_at(fi);
                if (!field || std::strcmp(field->window, window->id) != 0 ||
                    std::strcmp(field->section, section->id) != 0)
                    continue;
                write_field_descriptor(writer, *field, ctx.read_runtime);
            }
            writer.end_array();
            writer.end_object();
        }
        writer.end_array();
        writer.end_object();
    }
    writer.end_array();
    writer.end_object();
    writer.end_object();
    return done_result(false, finish_response(writer, id, out, out_capacity));
}

RequestResult handle_get(RequestContext& ctx, const json::Doc& doc, const json::Node* root, const json::Node* id,
                         const json::Node* field_id, char* out, size_t out_capacity)
{
    json::Writer writer(out, kMaxResponse);
    const json::Node* ids_node = doc.member(root, "ids");
    const json::Node* single_node = field_id;
    const json::Node* list[128] = {};
    size_t count = 0;
    if (ids_node)
    {
        if (ids_node->type != json::Type::Array)
        {
            respond_error(writer, id, "invalid_request", "'ids' must be an array of field ids");
            return done_result(true, finish_response(writer, id, out, out_capacity));
        }
        count = doc.count(ids_node);
        if (count > 128)
        {
            respond_error(writer, id, "too_large", "too many field ids");
            return done_result(true, finish_response(writer, id, out, out_capacity));
        }
        for (size_t i = 0; i < count; ++i)
        {
            const json::Node* entry = doc.child(ids_node, i);
            if (!entry || entry->type != json::Type::String)
            {
                respond_error(writer, id, "invalid_request", "'ids' entries must be strings");
                return done_result(true, finish_response(writer, id, out, out_capacity));
            }
            list[i] = entry;
        }
    }
    else if (single_node)
    {
        if (single_node->type != json::Type::String)
        {
            respond_error(writer, id, "invalid_request", "'id' must be a string");
            return done_result(true, finish_response(writer, id, out, out_capacity));
        }
        list[0] = single_node;
        count = 1;
    }
    else
    {
        respond_error(writer, id, "invalid_request", "get requires 'id' or 'ids'");
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    Value values[128];
    FieldStatus statuses[128] = {};
    for (size_t i = 0; i < count; ++i)
        statuses[i] = get_field(*ctx.catalog, list[i]->string, ctx.read_runtime, values[i]);
    begin_ok(writer, id);
    writer.begin_object();
    writer.key("values");
    writer.begin_object();
    for (size_t i = 0; i < count; ++i)
    {
        if (statuses[i] != FieldStatus::Ok)
            continue;
        writer.key(list[i]->string);
        write_value(writer, values[i]);
    }
    writer.end_object();
    writer.key("errors");
    writer.begin_object();
    for (size_t i = 0; i < count; ++i)
    {
        if (statuses[i] == FieldStatus::Ok)
            continue;
        writer.key(list[i]->string);
        writer.string(field_status_name(statuses[i]));
    }
    writer.end_object();
    writer.end_object();
    writer.end_object();
    return done_result(false, finish_response(writer, id, out, out_capacity));
}

RequestResult handle_set(RequestContext& ctx, const json::Doc& doc, const json::Node* root, const json::Node* id,
                         const json::Node* field_id, char* out, size_t out_capacity, bool& produced)
{
    json::Writer writer(out, kMaxResponse);
    const json::Node* id_node = field_id;
    const json::Node* value_node = doc.member(root, "value");
    if (!id_node || id_node->type != json::Type::String || !value_node)
    {
        respond_error(writer, id, "invalid_request", "set requires string 'id' and 'value'");
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    if (!ctx.command_out)
    {
        respond_error(writer, id, "unavailable", "command output unavailable");
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    const FieldDef* field = ctx.catalog->find(id_node->string);
    if (!field)
    {
        respond_error(writer, id, "unknown_field", "unknown field");
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    if ((field->flags & F_READ_ONLY) || !field->write)
    {
        respond_error(writer, id, "read_only", "field is read-only");
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    if (!field_available(*field, ctx.read_runtime))
    {
        respond_error(writer, id, "unavailable", "field unavailable");
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    Value value;
    if (!value_from_node(*field, *value_node, value))
    {
        respond_error(writer, id, "invalid_value", "value does not match the field type");
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    PsuDebugCommand command{};
    Runtime runtime = ctx.read_runtime;
    runtime.command = &command;
    runtime.writable = true;
    const FieldStatus status = set_field(*ctx.catalog, id_node->string, value, runtime);
    if (status != FieldStatus::Ok)
    {
        respond_error(writer, id, field_status_name(status), status_message(status));
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    *ctx.command_out = command;
    produced = true;
    begin_ok(writer, id);
    writer.begin_object();
    writer.key("status");
    writer.string("queued");
    writer.end_object();
    writer.end_object();
    return done_result(false, finish_response(writer, id, out, out_capacity));
}

RequestResult handle_mem_read(RequestContext& ctx, const json::Doc& doc, const json::Node* root, const json::Node* id,
                              char* out, size_t out_capacity)
{
    json::Writer writer(out, kMaxResponse);
    const json::Node* address_node = doc.member(root, "address");
    const json::Node* length_node = doc.member(root, "length");
    uint32_t address = 0;
    if (!address_node || !parse_address_node(*address_node, address))
    {
        respond_error(writer, id, "invalid_address", "address must be 0x... string or 32-bit number");
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    uint64_t length64 = 0;
    if (!length_node || !node_to_u64(*length_node, length64))
    {
        ++ctx.srv->memory_rejected;
        respond_error(writer, id, "invalid_request", "length must be a non-negative integer");
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    if (length64 == 0)
    {
        ++ctx.srv->memory_rejected;
        respond_error(writer, id, "invalid_address", "length must be non-zero");
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    if (length64 > SafeMemory::kMaxRead)
    {
        ++ctx.srv->memory_rejected;
        respond_error(writer, id, "too_large", "length exceeds limit");
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    if (!ctx.memory)
    {
        ++ctx.srv->memory_rejected;
        respond_error(writer, id, "unavailable", "memory backend unavailable");
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    const uint32_t length = static_cast<uint32_t>(length64);
    unsigned char data[SafeMemory::kMaxRead] = {};
    const MemStatus status = ctx.memory->read(address, data, length);
    note_memory(*ctx.srv, status);
    if (status != MemStatus::Ok)
    {
        respond_error(writer, id, mem_status_name(status), memory_message(status));
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    static const char digits[] = "0123456789abcdef";
    char hex[SafeMemory::kMaxRead * 2 + 1];
    for (uint32_t i = 0; i < length; ++i)
    {
        hex[i * 2] = digits[data[i] >> 4];
        hex[i * 2 + 1] = digits[data[i] & 0x0F];
    }
    hex[length * 2] = 0;
    char address_text[16];
    std::snprintf(address_text, sizeof(address_text), "0x%08X", static_cast<unsigned>(address));
    begin_ok(writer, id);
    writer.begin_object();
    writer.key("address");
    writer.string(address_text);
    writer.key("length");
    writer.uinteger(length);
    writer.key("data");
    writer.string(hex, length * 2);
    writer.key("stable");
    writer.boolean(true);
    writer.end_object();
    writer.end_object();
    return done_result(false, finish_response(writer, id, out, out_capacity));
}

RequestResult handle_struct_list(RequestContext& ctx, const json::Node* id, char* out, size_t out_capacity)
{
    json::Writer writer(out, kMaxResponse);
    const EngineAnchors* anchors = engine_anchors(ctx.executable);
    if (!anchors)
    {
        respond_error(writer, id, "unavailable", "named structs require the AOTI offline executable");
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    Schema schemas[8];
    const unsigned count = build_schemas(*anchors, schemas);
    begin_ok(writer, id);
    writer.begin_object();
    writer.key("schemas");
    writer.begin_array();
    for (unsigned i = 0; i < count; ++i)
        write_schema(writer, schemas[i]);
    writer.end_array();
    writer.end_object();
    writer.end_object();
    return done_result(false, finish_response(writer, id, out, out_capacity));
}

RequestResult handle_struct_read(RequestContext& ctx, const json::Doc& doc, const json::Node* root,
                                 const json::Node* id, char* out, size_t out_capacity)
{
    json::Writer writer(out, kMaxResponse);
    const json::Node* name_node = doc.member(root, "name");
    const json::Node* address_node = doc.member(root, "address");
    ReadField read_fields[64];
    unsigned field_count = 0;
    uint32_t base = 0;
    bool partial = false;
    if (name_node)
    {
        if (name_node->type != json::Type::String || name_node->length == 0)
        {
            respond_error(writer, id, "invalid_request", "'name' must be a non-empty string");
            return done_result(true, finish_response(writer, id, out, out_capacity));
        }
        const json::Node* index_node = doc.member(root, "index");
        uint64_t requested_index = 0;
        if (index_node && (!node_to_u64(*index_node, requested_index) || requested_index > 1))
        {
            respond_error(writer, id, "invalid_request", "'index' must be 0 or 1");
            return done_result(true, finish_response(writer, id, out, out_capacity));
        }
        const EngineAnchors* anchors = engine_anchors(ctx.executable);
        if (!anchors)
        {
            respond_error(writer, id, "unavailable", "named structs require the AOTI offline executable");
            return done_result(true, finish_response(writer, id, out, out_capacity));
        }
        if (!ctx.memory)
        {
            respond_error(writer, id, "unavailable", "memory backend unavailable");
            return done_result(true, finish_response(writer, id, out, out_capacity));
        }
        Schema schemas[8];
        const unsigned schema_count = build_schemas(*anchors, schemas);
        const Schema* schema = nullptr;
        for (unsigned i = 0; i < schema_count; ++i)
        {
            if (std::strcmp(schemas[i].name, name_node->string) == 0)
            {
                schema = &schemas[i];
                break;
            }
        }
        if (!schema)
        {
            static const char* const kBaseNames[] = {"joystick_action", "joystick_device", "csd_canvas"};
            const char* base_name = nullptr;
            for (const char* candidate : kBaseNames)
            {
                if (std::strcmp(candidate, name_node->string) == 0)
                {
                    base_name = candidate;
                    break;
                }
            }
            if (base_name)
            {
                char target[32];
                std::snprintf(target, sizeof(target), "%s%llu", base_name,
                              static_cast<unsigned long long>(requested_index));
                for (unsigned i = 0; i < schema_count; ++i)
                {
                    if (std::strcmp(schemas[i].name, target) == 0)
                    {
                        schema = &schemas[i];
                        break;
                    }
                }
            }
        }
        if (!schema)
        {
            respond_error(writer, id, "unknown_schema", "unknown named struct");
            return done_result(true, finish_response(writer, id, out, out_capacity));
        }
        if (address_node)
        {
            if (!parse_address_node(*address_node, base))
            {
                respond_error(writer, id, "invalid_address", "address must be 0x... string or 32-bit number");
                return done_result(true, finish_response(writer, id, out, out_capacity));
            }
        }
        else if (!resolve_named_base(*ctx.srv, ctx.memory, *anchors, *schema, base))
        {
            respond_error(writer, id, "unavailable", "schema base could not be resolved");
            return done_result(true, finish_response(writer, id, out, out_capacity));
        }
        for (unsigned i = 0; i < schema->field_count; ++i)
        {
            const SchemaField& source = schema->fields[i];
            ReadField& target = read_fields[field_count];
            FieldFormat format = FieldFormat::U32;
            uint32_t element_size = 0;
            if (!format_for_type(source.type, format, element_size))
            {
                respond_error(writer, id, "invalid_request", "schema has an unsupported field type");
                return done_result(true, finish_response(writer, id, out, out_capacity));
            }
            const uint64_t total = static_cast<uint64_t>(element_size) * source.count;
            if (source.count == 0 || total > 64)
            {
                respond_error(writer, id, "too_large", "schema field exceeds 64 bytes");
                return done_result(true, finish_response(writer, id, out, out_capacity));
            }
            const size_t name_length = std::strlen(source.name);
            if (name_length >= sizeof(target.name))
            {
                respond_error(writer, id, "invalid_request", "schema field name is too long");
                return done_result(true, finish_response(writer, id, out, out_capacity));
            }
            std::memcpy(target.name, source.name, name_length + 1);
            const size_t type_length = std::strlen(source.type);
            std::memcpy(target.type, source.type, type_length + 1);
            target.offset = source.offset;
            target.size = static_cast<uint32_t>(total);
            target.count = source.count;
            target.format = format;
            ++field_count;
        }
    }
    else
    {
        if (!address_node)
        {
            respond_error(writer, id, "invalid_request", "struct.read requires 'name' or 'address'");
            return done_result(true, finish_response(writer, id, out, out_capacity));
        }
        if (!parse_address_node(*address_node, base))
        {
            respond_error(writer, id, "invalid_address", "address must be 0x... string or 32-bit number");
            return done_result(true, finish_response(writer, id, out, out_capacity));
        }
        const json::Node* fields_node = doc.member(root, "fields");
        if (!fields_node || fields_node->type != json::Type::Array)
        {
            respond_error(writer, id, "invalid_request", "explicit struct.read requires a 'fields' array");
            return done_result(true, finish_response(writer, id, out, out_capacity));
        }
        const size_t count = doc.count(fields_node);
        if (count == 0)
        {
            respond_error(writer, id, "invalid_request", "'fields' must not be empty");
            return done_result(true, finish_response(writer, id, out, out_capacity));
        }
        if (count > 64)
        {
            respond_error(writer, id, "too_large", "at most 64 fields are allowed");
            return done_result(true, finish_response(writer, id, out, out_capacity));
        }
        if (!ctx.memory)
        {
            respond_error(writer, id, "unavailable", "memory backend unavailable");
            return done_result(true, finish_response(writer, id, out, out_capacity));
        }
        for (size_t i = 0; i < count; ++i)
        {
            const json::Node* field_node = doc.child(fields_node, i);
            if (!field_node || field_node->type != json::Type::Object)
            {
                respond_error(writer, id, "invalid_request", "each field must be an object");
                return done_result(true, finish_response(writer, id, out, out_capacity));
            }
            ReadField& field = read_fields[i];
            const json::Node* name_value = doc.member(field_node, "name");
            if (name_value && name_value->type != json::Type::String)
            {
                respond_error(writer, id, "invalid_request", "field 'name' must be a string");
                return done_result(true, finish_response(writer, id, out, out_capacity));
            }
            if (name_value && name_value->length > 0)
            {
                if (name_value->length >= sizeof(field.name))
                {
                    respond_error(writer, id, "invalid_request", "field name is too long");
                    return done_result(true, finish_response(writer, id, out, out_capacity));
                }
                std::memcpy(field.name, name_value->string, name_value->length);
                field.name[name_value->length] = 0;
            }
            else
            {
                std::snprintf(field.name, sizeof(field.name), "field%u", static_cast<unsigned>(i));
            }
            const json::Node* offset_node = doc.member(field_node, "offset");
            uint64_t offset = 0;
            if (!offset_node || !node_to_u64(*offset_node, offset) || offset > 0xFFFFFFFFull)
            {
                respond_error(writer, id, "invalid_address", "field 'offset' must be a non-negative 32-bit integer");
                return done_result(true, finish_response(writer, id, out, out_capacity));
            }
            if (static_cast<uint64_t>(base) + offset > 0xFFFFFFFFull)
            {
                respond_error(writer, id, "invalid_address", "field address exceeds the 32-bit address space");
                return done_result(true, finish_response(writer, id, out, out_capacity));
            }
            field.offset = static_cast<uint32_t>(offset);
            const json::Node* type_node = doc.member(field_node, "type");
            if (!type_node || type_node->type != json::Type::String)
            {
                respond_error(writer, id, "invalid_request", "field 'type' must be a string");
                return done_result(true, finish_response(writer, id, out, out_capacity));
            }
            const FieldParse parsed = parse_field_type(*type_node, field);
            if (parsed == FieldParse::TooLarge)
            {
                respond_error(writer, id, "too_large", "field size exceeds 64 bytes");
                return done_result(true, finish_response(writer, id, out, out_capacity));
            }
            if (parsed != FieldParse::Ok)
            {
                respond_error(writer, id, "invalid_request", "unsupported field type");
                return done_result(true, finish_response(writer, id, out, out_capacity));
            }
            ++field_count;
        }
    }
    char base_text[16];
    std::snprintf(base_text, sizeof(base_text), "0x%08X", static_cast<unsigned>(base));
    begin_ok(writer, id);
    writer.begin_object();
    writer.key("base");
    writer.string(base_text);
    writer.key("fields");
    writer.begin_array();
    for (unsigned i = 0; i < field_count; ++i)
        write_struct_field(writer, *ctx.srv, ctx.memory, base, read_fields[i], partial);
    writer.end_array();
    writer.key("partial");
    writer.boolean(partial);
    writer.end_object();
    writer.end_object();
    return done_result(false, finish_response(writer, id, out, out_capacity));
}

RequestResult handle_ping(const json::Node* id, char* out, size_t out_capacity)
{
    json::Writer writer(out, kMaxResponse);
    begin_ok(writer, id);
    writer.begin_object();
    writer.key("pong");
    writer.boolean(true);
    writer.key("protocol");
    writer.uinteger(1);
    writer.end_object();
    writer.end_object();
    return done_result(false, finish_response(writer, id, out, out_capacity));
}

RequestResult handle_info(RequestContext& ctx, const json::Node* id, char* out, size_t out_capacity)
{
    json::Writer writer(out, kMaxResponse);
    const SocketInfo* info = ctx.info;
    const unsigned port = info ? info->port : 0;
    char endpoint[64];
    std::snprintf(endpoint, sizeof(endpoint), "127.0.0.1:%u", port);
    begin_ok(writer, id);
    writer.begin_object();
    writer.key("name");
    writer.string("psu-debug");
    writer.key("endpoint");
    writer.string(endpoint);
    writer.key("protocol");
    writer.uinteger(1);
    writer.key("executable");
    writer.uinteger(ctx.executable);
    writer.key("started");
    writer.boolean(info ? info->started : false);
    writer.key("listening");
    writer.boolean(info ? info->listening : false);
    writer.key("port");
    writer.uinteger(port);
    writer.key("clients");
    writer.uinteger(info ? info->clients : 0);
    writer.key("catalog");
    writer.begin_object();
    writer.key("windows");
    writer.uinteger(static_cast<uint64_t>(ctx.catalog->window_count()));
    writer.key("sections");
    writer.uinteger(static_cast<uint64_t>(ctx.catalog->section_count()));
    writer.key("fields");
    writer.uinteger(static_cast<uint64_t>(ctx.catalog->field_count()));
    writer.end_object();
    writer.key("socket");
    writer.begin_object();
    writer.key("clients");
    writer.uinteger(info ? info->clients : 0);
    writer.key("requests");
    writer.uinteger(info ? info->requests : 0);
    writer.key("errors");
    writer.uinteger(info ? info->errors : 0);
    writer.key("dropped");
    writer.uinteger(info ? info->dropped : 0);
    writer.key("memory_reads");
    writer.uinteger(info ? info->memory_reads : 0);
    writer.key("memory_rejected");
    writer.uinteger(info ? info->memory_rejected : 0);
    writer.key("memory_unstable");
    writer.uinteger(info ? info->memory_unstable : 0);
    writer.end_object();
    writer.end_object();
    writer.end_object();
    return done_result(false, finish_response(writer, id, out, out_capacity));
}

RequestResult process_request(Server& srv, const DebugCatalog& catalog, const PsuDebugSnapshot* snapshot,
                              unsigned executable, SafeMemory* memory, PsuDebugCommand* command_out,
                              const SocketInfo& info, const char* line, uint32_t line_length, char* out,
                              size_t out_capacity, bool& produced)
{
    json::Doc doc;
    if (!doc.parse(line, line_length))
    {
        json::Writer writer(out, kMaxResponse);
        respond_error(writer, nullptr, "invalid_json", "malformed JSON request");
        return done_result(true, finish_response(writer, nullptr, out, out_capacity));
    }
    const json::Node* root = doc.root();
    if (!root || root->type != json::Type::Object)
    {
        json::Writer writer(out, kMaxResponse);
        respond_error(writer, nullptr, "invalid_request", "request must be a JSON object");
        return done_result(true, finish_response(writer, nullptr, out, out_capacity));
    }
    const json::Node* id = doc.member(root, "id");
    const json::Node* op = doc.member(root, "op");
    if (!op || op->type != json::Type::String)
    {
        json::Writer writer(out, kMaxResponse);
        respond_error(writer, id, "invalid_request", "missing 'op' string");
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
    auto op_is = [&](const char* name) -> bool
    {
        const size_t length = std::strlen(name);
        return op->length == length && std::memcmp(op->string, name, length) == 0;
    };
    if (op_is("set") && command_out && command_out->mask != 0)
    {
        RequestResult result;
        result.deferred = true;
        return result;
    }
    RequestContext ctx;
    init_context(ctx, srv, catalog, snapshot, executable, memory, command_out, info);
    /* Documented requests may carry both a correlation "id" and a field "id";
       the first member is echoed and the last one selects the field. */
    const json::Node* field_id = member_last(doc, root, "id");
    if (!field_id)
        field_id = id;
    if (op_is("ping"))
        return handle_ping(id, out, out_capacity);
    if (op_is("info"))
        return handle_info(ctx, id, out, out_capacity);
    if (op_is("list"))
        return handle_list(ctx, id, out, out_capacity);
    if (op_is("get"))
        return handle_get(ctx, doc, root, id, field_id, out, out_capacity);
    if (op_is("set"))
        return handle_set(ctx, doc, root, id, field_id, out, out_capacity, produced);
    if (op_is("mem.read"))
        return handle_mem_read(ctx, doc, root, id, out, out_capacity);
    if (op_is("struct.list"))
        return handle_struct_list(ctx, id, out, out_capacity);
    if (op_is("struct.read"))
        return handle_struct_read(ctx, doc, root, id, out, out_capacity);
    {
        json::Writer writer(out, kMaxResponse);
        respond_error(writer, id, "unknown_op", "unknown operation");
        return done_result(true, finish_response(writer, id, out, out_capacity));
    }
}
} // namespace

/* ------------------------------------------------------------------ */
/* Public API.                                                         */
/* ------------------------------------------------------------------ */

bool socket_start(unsigned port)
{
    Server& srv = server();
    EnterCriticalSection(&srv.lock);
    if (srv.started && srv.listening)
    {
        LeaveCriticalSection(&srv.lock);
        return true;
    }
    if (srv.started && srv.worker)
    {
        LeaveCriticalSection(&srv.lock);
        return false;
    }
    srv.started = true;
    srv.listening = false;
    srv.port = 0;
    srv.client_count = 0;
    srv.requests = 0;
    srv.errors = 0;
    srv.dropped = 0;
    srv.memory_reads = 0;
    srv.memory_rejected = 0;
    srv.memory_unstable = 0;
    srv.ready_count = 0;
    for (unsigned i = 0; i < kSlots; ++i)
    {
        srv.slots[i].state = Slot::Free;
        srv.slots[i].request_length = 0;
        srv.slots[i].response_length = 0;
        srv.slots[i].client = 0;
        srv.slots[i].connection = 0;
        srv.slots[i].sequence = 0;
        srv.ready_queue[i] = 0;
    }
    for (unsigned i = 0; i < kMaxClients; ++i)
    {
        srv.clients[i].active = false;
        srv.clients[i].closing = false;
        srv.clients[i].socket = INVALID_SOCKET;
        srv.clients[i].in_length = 0;
        srv.clients[i].out_offset = 0;
        srv.clients[i].out_length = 0;
        srv.clients[i].connection = 0;
    }
    srv.stop.store(false, std::memory_order_relaxed);
    const unsigned wanted = resolve_port(port);
    if (wanted == 0 || wanted > 65535)
    {
        log_start_failure(srv, "port validation", wanted, 0);
        LeaveCriticalSection(&srv.lock);
        return false;
    }
    if (!srv.wsa_started)
    {
        WSADATA wsa{};
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
        {
            log_start_failure(srv, "WSAStartup", wanted, WSAGetLastError());
            LeaveCriticalSection(&srv.lock);
            return false;
        }
        srv.wsa_started = true;
    }
    const SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET)
    {
        log_start_failure(srv, "socket", wanted, WSAGetLastError());
        LeaveCriticalSection(&srv.lock);
        return false;
    }
    int exclusive = 1;
    (void)setsockopt(listener, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&exclusive),
                     sizeof(exclusive));
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(static_cast<u_short>(wanted));
    if (bind(listener, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0)
    {
        const int error_code = WSAGetLastError();
        closesocket(listener);
        log_start_failure(srv, "bind", wanted, error_code);
        LeaveCriticalSection(&srv.lock);
        return false;
    }
    if (listen(listener, 4) != 0)
    {
        const int error_code = WSAGetLastError();
        closesocket(listener);
        log_start_failure(srv, "listen", wanted, error_code);
        LeaveCriticalSection(&srv.lock);
        return false;
    }
    u_long nonblocking = 1;
    if (ioctlsocket(listener, FIONBIO, &nonblocking) != 0)
    {
        const int error_code = WSAGetLastError();
        closesocket(listener);
        log_start_failure(srv, "ioctlsocket", wanted, error_code);
        LeaveCriticalSection(&srv.lock);
        return false;
    }
    sockaddr_in bound{};
    int bound_length = sizeof(bound);
    unsigned actual = wanted;
    if (getsockname(listener, reinterpret_cast<sockaddr*>(&bound), &bound_length) == 0)
        actual = ntohs(bound.sin_port);
    srv.listen_socket = listener;
    srv.port = actual;
    srv.listening = true;
    srv.failure_logged = false;
    HANDLE worker = CreateThread(nullptr, 0, worker_main, &srv, 0, nullptr);
    if (!worker)
    {
        const int error_code = static_cast<int>(GetLastError());
        srv.listen_socket = INVALID_SOCKET;
        srv.listening = false;
        closesocket(listener);
        log_start_failure(srv, "CreateThread", wanted, error_code);
        LeaveCriticalSection(&srv.lock);
        return false;
    }
    srv.worker = worker;
    srv.worker_running = true;
    LeaveCriticalSection(&srv.lock);
    return true;
}

void socket_stop()
{
    Server& srv = server();
    HANDLE worker = nullptr;
    EnterCriticalSection(&srv.lock);
    if (!srv.started && !srv.worker)
    {
        LeaveCriticalSection(&srv.lock);
        return;
    }
    srv.stop.store(true, std::memory_order_relaxed);
    worker = srv.worker;
    LeaveCriticalSection(&srv.lock);
    bool joined = true;
    if (worker)
    {
        const DWORD wait = WaitForSingleObject(worker, 5000);
        if (wait == WAIT_OBJECT_0)
            CloseHandle(worker);
        else
            joined = false;
    }
    EnterCriticalSection(&srv.lock);
    if (joined)
    {
        srv.worker = nullptr;
        srv.worker_running = false;
        srv.started = false;
        srv.listening = false;
        srv.port = 0;
        srv.client_count = 0;
        srv.ready_count = 0;
        for (unsigned i = 0; i < kSlots; ++i)
        {
            srv.slots[i].state = Slot::Free;
            srv.slots[i].request_length = 0;
            srv.slots[i].response_length = 0;
        }
        for (unsigned i = 0; i < kMaxClients; ++i)
        {
            srv.clients[i].active = false;
            srv.clients[i].closing = false;
            srv.clients[i].socket = INVALID_SOCKET;
            srv.clients[i].in_length = 0;
            srv.clients[i].out_offset = 0;
            srv.clients[i].out_length = 0;
        }
        srv.stop.store(false, std::memory_order_relaxed);
    }
    LeaveCriticalSection(&srv.lock);
}

void socket_query(SocketInfo* out)
{
    if (!out)
        return;
    Server& srv = server();
    EnterCriticalSection(&srv.lock);
    out->started = srv.started;
    out->listening = srv.listening;
    out->port = srv.port;
    out->clients = srv.client_count;
    out->requests = srv.requests;
    out->errors = srv.errors;
    out->dropped = srv.dropped;
    out->memory_reads = srv.memory_reads;
    out->memory_rejected = srv.memory_rejected;
    out->memory_unstable = srv.memory_unstable;
    LeaveCriticalSection(&srv.lock);
}

bool socket_service(const DebugCatalog& catalog, const PsuDebugSnapshot* snapshot, unsigned executable,
                    SafeMemory* memory, PsuDebugCommand* command_out)
{
    Server& srv = server();
    bool need_start = false;
    EnterCriticalSection(&srv.lock);
    need_start = !srv.started;
    LeaveCriticalSection(&srv.lock);
    if (need_start)
        socket_start(0);
    bool produced = false;
    EnterCriticalSection(&srv.lock);
    if (!srv.started || !srv.listening)
    {
        LeaveCriticalSection(&srv.lock);
        return false;
    }
    SocketInfo info;
    info.started = srv.started;
    info.listening = srv.listening;
    info.port = srv.port;
    info.clients = srv.client_count;
    info.requests = srv.requests;
    info.errors = srv.errors;
    info.dropped = srv.dropped;
    info.memory_reads = srv.memory_reads;
    info.memory_rejected = srv.memory_rejected;
    info.memory_unstable = srv.memory_unstable;
    unsigned processed = 0;
    while (processed < kSlots && srv.ready_count > 0)
    {
        const unsigned index = srv.ready_queue[0];
        Slot& slot = srv.slots[index];
        if (slot.state != Slot::RequestReady)
        {
            for (unsigned i = 1; i < srv.ready_count; ++i)
                srv.ready_queue[i - 1] = srv.ready_queue[i];
            --srv.ready_count;
            ++processed;
            continue;
        }
        const RequestResult result =
            process_request(srv, catalog, snapshot, executable, memory, command_out, info, slot.request,
                            slot.request_length, slot.response, sizeof(slot.response), produced);
        if (result.deferred)
            break;
        for (unsigned i = 1; i < srv.ready_count; ++i)
            srv.ready_queue[i - 1] = srv.ready_queue[i];
        --srv.ready_count;
        slot.response_length = result.response_length;
        slot.state = Slot::ResponseReady;
        ++srv.requests;
        if (result.error)
            ++srv.errors;
        ++processed;
    }
    LeaveCriticalSection(&srv.lock);
    return produced;
}
} // namespace psu_debug

extern "C" int psu_debug_service(PsuDebugSnapshot* snapshot, PsuDebugCommand* command, unsigned executable)
{
    if (!command)
        return 0;
    psu_debug::socket_service(psu_debug::default_catalog(), snapshot, executable, psu_debug::psu_debug_win32_memory(),
                              command);
    return command->mask != 0 ? 1 : 0;
}
