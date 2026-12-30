#pragma once
/* Loopback TCP JSON control surface for the debug UI. The worker thread owns
   every socket and never reads game state; the game thread drains bounded
   requests through the same catalog/Runtime contract as the overlay. */
#include "debug_contract.h"

namespace psu_debug
{
/* Port 0 resolves PSU_DEBUG_PORT, then the default 27099. Binds 127.0.0.1
   only. Returns true only when the listener is ready. Safe to call lazily or
   after socket_stop; a failed bind is reported through socket_query. */
bool socket_start(unsigned port = 0);
/* Idempotent process-safe shutdown. Joins with a timeout and never terminates
   the process or the game's threads. */
void socket_stop();
/* Copies the current socket statistics; zeroed when out is null. */
void socket_query(SocketInfo* out);
/* Cheap non-blocking game-thread pump. The first call lazily starts the
   listener on its default port. Processes at most eight queued requests and
   at most one mutation per call; returns true when a mutation was produced. */
bool socket_service(const DebugCatalog& catalog, const PsuDebugSnapshot* snapshot, unsigned executable,
                    SafeMemory* memory, PsuDebugCommand* command_out);
} // namespace psu_debug

extern "C" int psu_debug_service(PsuDebugSnapshot* snapshot, PsuDebugCommand* command, unsigned executable);
