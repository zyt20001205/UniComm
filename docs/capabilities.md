# Capability Overview

This page is a compact map of the current UniComm surface. It is not intended to
replace API annotations or the changelog. Experimental features can change between
releases.

## Agent

- OpenAI-compatible provider management.
- Solo strategy with a general Agent.
- Team strategy with supervisor, hardware, and software roles.
- Streaming responses and reasoning display.
- Planning, permission requests, and structured user input.
- Persistent conversations, context compaction, and token usage tracking.
- Workspace search, document reading and editing, diagnostics, and memory search.
- Port inspection and configuration tools.
- Lua API discovery, example retrieval, and script execution.
- Local MCP server for external coding assistants: API lookup, port configuration, diagnostics, Lua execution, and debugging.

## Lua runtime and editor

- Embedded Lua execution with multiple worker threads.
- Lua language-server integration and UniComm API annotations.
- Completion, diagnostics, formatting, symbols, navigation, and semantic tokens.
- Breakpoints, stepping, call stacks, variable watches, and runtime value updates.
- Search and replace, document viewers, Markdown, PDF, image, and Web pages.

## Connectivity

Core transports:

- Serial port.
- TCP client and server.
- UDP socket.

Additional or experimental transports:

- TLS client and server (SSL ports).
- WebSocket client and server.
- Bluetooth LE.
- HID collections with Input and Output Reports.
- Video stream with ROI, image processing, and OCR-oriented reads.

## Protocol and service APIs

- [`Port.enumerate()`](../resources/meta/3rd/UniComm/library/port.d.lua) discovers serial devices, HID collections, Bluetooth LE peripherals, local cameras, screens, and local network addresses. Agent and MCP clients use `port_enumerate` for the same discovery.
- For HID, match the collection by vendor ID, product ID, usage page, and usage. Pass its exact `path` and a separate `portName` when creating the port. One device can expose several collections.
- Raw writes send exactly the supplied bytes. Include any required terminator or checksum yourself. Built-in protocol clients handle their own framing.
- Use [`local tx <close> = port:transaction()`](../resources/meta/3rd/UniComm/demo/port/common.lua) to keep other threads from interleaving I/O during a request and reply. Keep the scope short and do not wait for a worker that needs the same port.
- Non-Vision ports support three receive-buffer overflow policies: Close (default), Drop Newest, and Drop Oldest. See the [port API](../resources/meta/3rd/UniComm/library/port.d.lua) for the exact behavior.
- [`port:listen(fn)`](../resources/meta/3rd/UniComm/demo/port/tcpServer.lua) notifies the current Lua interpreter when data arrives. Use `Thread.exec()` to process events and `port:listen(nil)` to unregister.
- Modbus RTU, Modbus ASCII, and Modbus TCP helpers.
- HTTP and MQTT.
- FTP.
- SMTP and IMAP.
- Workspace-relative standard Lua file I/O.
- Thread, input, string, and utility APIs.

The Lua-facing declarations and examples live under
[`resources/meta/3rd/UniComm`](../resources/meta/3rd/UniComm).

## Data and application modules

- [`ui.web()`](../resources/meta/3rd/UniComm/library/ui.d.lua) opens a local HTML page. Call [`Thread.exec()`](../resources/meta/3rd/UniComm/demo/ui.lua) to process callbacks until the last tab closes or a handler calls `Thread.quit()`. Include `/bridge.js` to call named Lua functions through `backend` over WebSocket. Each call returns a Promise that resolves with the result or rejects on error. Saving the Lua entry generates the `Backend` interface in `bridge.d.ts` beside the HTML file.
- `page:notify("setCount", count)` calls `frontend.setCount(count)` on every client connected to that page, without waiting for a reply. Notifications are not buffered. On load, query `backend` for the initial state as in the [counter demo](../resources/meta/3rd/UniComm/demo/ui.lua).
- Lua threads have interactive terminals for standard input and output. [`io.image()`](../resources/meta/3rd/UniComm/library/io.d.lua) displays encoded image bytes at the cursor.
- Integrated logs and notifications.
- Terminal sessions based on ConPTY and libghostty-vt.
- Git status, history, diff, commit, push, merge/rebase, and conflict workflows.

## Detailed historical matrix

The previous README contained an exhaustive Passing/WIP matrix and a development
schedule. It is preserved in [`README_legacy.md`](README_legacy.md) as a
historical reference. Some individual statuses may be older than the current
source; use the current [changelog](../CHANGELOG.md) and implementation when an
exact feature status matters.
