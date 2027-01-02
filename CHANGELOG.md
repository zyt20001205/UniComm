# v1.0.2

## Upgrading from v1.0.1

- **Raw writes no longer append a suffix.** UniComm ignores the old `txSuffix` setting. If a script relied on it, include the line ending or checksum in the bytes passed to `port:write()`. For example, send `port:write("STATUS\r\n")` for a CRLF-terminated command. The built-in Modbus RTU and ASCII APIs still add their own CRC and LRC, respectively.
- **Check comparisons against `port:info()`.** Port numbers, buffer sizes and usage, BLE MTU, serial baud rate, and data bits are now numbers rather than strings. Serial `stopBits` reports the actual count (`1`, `1.5`, or `2`).
- Existing non-Vision ports default to `overflowPolicy = 0` (Close) when no policy is set. On servers this closes only the affected peer; on BLE it ends only the affected subscription.

## Ports and Protocols

- Added [`port:transaction()`](resources/meta/3rd/UniComm/demo/port/common.lua) to keep a request and its reply together when multiple Lua threads share a port. A `<close>` guard releases the lock on scope exit, including early returns and errors. It does not undo writes.
- Added three receive-buffer policies: **Close** (0), **Drop Newest** (1) to reject the entire incoming chunk, and **Drop Oldest** (2) to keep the latest bytes even if a message is split.
- Reworked buffered reads so closing a port wakes waiting readers and overwriting a full buffer prompts another delimiter check even when the byte count stays the same.
- Moved raw Lua I/O and the Modbus, HTTP, MQTT, FTP, SMTP, and IMAP clients onto a shared port handle. Modbus TCP, Modbus RTU, and MQTT now pass the original read deadline directly to the receive buffer.

## Terminal and Editor

- Closing a terminal with an active Lua thread now asks whether to terminate it. The tab closes after the thread finishes. Terminals for background jobs no longer take focus from the current tab.
- Fixed redraw artifacts around the terminal cursor.
- Added incremental document updates for language servers that support them and improved hover and navigation behavior.
- The status bar now tracks concurrent background work, including language server progress and Lua thread termination.

## Regression Tests

Added local loopback tests for [port I/O and transactions](tests/manual/port.lua),
[Modbus TCP, RTU, and ASCII](tests/manual/modbus.lua), and [HTTP](tests/manual/http.lua).
Run them in UniComm without external hardware.

# v1.0.1

## Devices and MCP

- Added HID ports for reading Input Reports and sending Output Reports. Each port targets a specific HID collection by its system path.
- Added `Port.enumerate()` in Lua and `port_enumerate` for the built-in Agent and external MCP clients. Discover serial devices, HID collections, Bluetooth LE peripherals, screens, cameras, and local network addresses before configuring a port.
- Added `hid` to `port_config_get` and `port_create`. Use the selected collection's `path` and a separate `portName`. HID discovery runs in the background.
- Fixed missing cache metadata in MCP discovery and tool-list responses for newer clients.
- Added a [UniComm skill](skills/unicomm/SKILL.md) with examples for a simulated terminal, an ESP32 serial exchange, and Modbus RTU logging to CSV.

## Lua and Web Interfaces

- Added `port:listen(callback)` for receive notifications and `Thread.exec()` / `Thread.quit()` to control the Lua event loop. A notification does not consume data or guarantee a complete message.
- Switched the web bridge to WebSocket. JavaScript can call Lua through `backend`, and Lua can call a named `frontend` function on every connected client with `page:notify()`.
- Added `bridge.d.ts` generation for the JavaScript-to-Lua interface when saving the Lua entry file.

## Editor and Build

- Updated code navigation and completion, highlighted snippet ranges, and added PowerShell and TOML keywords.
- Moved Lua Language Server, Node.js, PaddleOCR, and YOLO assets out of the source tree. CMake fetches pinned versions into `.deps` and verifies their SHA-256 checksums. These resources still ship in the Windows package.
- Source builds now require HIDAPI 0.16 or later.

## Upgrading from v1.0.0

**Existing web interfaces need changes.** See the [counter example](resources/meta/3rd/UniComm/demo/ui.lua) for both sides of the bridge.

1. In HTML, replace `/handlers.js` with `/bridge.js`.
2. In JavaScript, replace calls such as `await handlers.read()` with `await backend.read()`.
3. In Lua, call `Thread.exec()` after opening your pages with `ui.web()`. Pages close when the script ends. Closing the last page or calling `Thread.quit()` lets execution continue after `Thread.exec()`.

Reconnect external MCP clients after upgrading to refresh the tool list and port schemas.

# v1.0.0 - The Real World Update

**Build software that moves the real world.**

UniComm 1.0 lets you take the same Lua device code from a background task to
an interactive terminal or a web application. Write it yourself, work with the
built-in Agent, or connect an external coding assistant through MCP.

[Watch the 1.0 intro](https://www.bilibili.com/video/BV1vMSTz9E2s/): two interfaces
for one Bambu Lab A1, from live telemetry and camera frames to a 3D light control.

## Highlights

- Build local web interfaces with `ui.web()` and call Lua functions directly from JavaScript.
- Display images alongside text in the terminal with `io.image()`.
- Run Lua work concurrently with one-shot tasks, reusable workers, and shared channels.
- Read network camera streams and use PaddleOCR or YOLO26s on Vision ports.
- Edit Lua and web projects in the same workspace with new language servers, HTML previews, and customizable shortcuts.

## Web Interfaces

- Open a local HTML page in a UniComm tab. Include `/bridge.js` and call named Lua functions through `backend` over WebSocket. Each call returns a Promise. The generated TypeScript interface is now `Backend` in `bridge.d.ts`.
- Send one-way updates from Lua with `page:notify(name, ...)`. All connected clients of that page receive the call through `frontend[name]`.
- Pass nested objects and arrays between JavaScript and Lua. A handler can return a task to resolve the Promise when work finishes.
- Keep a script's thread alive while its pages are open. Close a page explicitly with `web:close()` or let the user close the tab.
- Preview HTML, reload it on save, and navigate with the new web toolbar. Editor previews do not expose Lua handlers.
- Optionally share a page on the LAN. **Use trusted networks only:** anyone who can reach the URL can read files under the HTML directory and call its handlers without authentication. Sharing is off by default.

## Lua Runtime and Terminal

- Added `Task.run()` for independent jobs and `Thread.start()` for workers that process queued calls in order and retain state between calls.
- Added `Channel.new()` for passing messages between threads. Bounded queues can wait for space or replace the oldest message to keep the latest sample.
- Added `json.encode()`, `json.decode()`, and `json.null` to preserve explicit nulls, handle top-level scalars, and distinguish arrays from objects.
- Switched terminal emulation to Ghostty VT and added Kitty graphics support for inline images. Lua can display encoded image bytes at the cursor and size them in terminal cells.
- Moved terminal output next to Diagnostics so scripts and their output can stay visible together.

## Vision

- Added HTTP and HTTPS camera streams, including MJPEG, alongside local cameras and screens.
- Replaced Tesseract with PaddleOCR for text detection and recognition. Added YOLO26s object detection with class and confidence filters.
- Separated capture from recognition. Scripts can read the latest cached results immediately or wait for the next recognition pass.

## Editor and Workbench

- Added language servers for HTML, CSS, JSON, and TypeScript. Improved completion snippets, signature help, rename, formatting, and semantic highlighting.
- Combined hover documentation and diagnostics in a single popup with spelling suggestions. Added technical dictionaries and inline color previews.
- Added bracket matching, search markers and previews on the scrollbar, and code previews in workspace search results.
- Restored editor view state and folded lines when reopening documents. Added configurable fonts, indentation, whitespace display, and keyboard shortcuts with conflict detection.
- Reworked menus and dock controls, added an editor context menu, and fixed overlay flicker and floating web view handling.

## Upgrading from v0.3.3

| Previous API | In v1.0.0 |
|:-------------|:----------|
| `ui.message()`, `ui.input()`, `ui.file()`, `ui.image()`, `ui.database()`, `ui.table()`, `ui.plot()` | Rebuild custom interfaces with `ui.web()` and HTML. For terminal images, use `io.image()`. |
| `thread.start(fn)` | Use `Task.run(fn)` for a single job, or create a worker with `Thread.start()` and call `worker:invoke(fn)`. |
| `thread.stop(id)`, `thread.sleep(ms)` | Keep the worker handle and call `worker:stop()`. Use `Thread.sleep(ms)` to pause the current thread. |
| `string.toJson()`, `string.fromJson()` | Use `json.encode()` and `json.decode()`. Check for `json.null` rather than `nil` when a field is explicitly null. |
| Vision `port:write()` commands | Vision ports are now read-only. Use `local results, frame = port:read(0, timeout)`. The latest JPEG may be newer than the recognition results. |
| `io.speak()` | Removed from the Lua API. |

For source builds, sync and initialize Git submodules, install the Ghostty VT
development package, and run `npm ci` in `3rd/npm` before configuring CMake.
The Windows package includes the Node.js runtime and web language servers.

# v0.3.3 - The Workbench Update

## Highlights

- Rebuilt the workbench around a shared QML engine, typed module interfaces, and more consistent models and controls.
- Reworked the Git workflow with an integrated commit panel, side-by-side diffs, push previews, and a refreshed commit graph.
- Exposed Lua breakpoints, call stacks, and stepping controls to Agent and MCP clients.
- Expanded vision preprocessing and added an in-app audio/video player.
- Unified build and install deployment and moved more dependencies to package discovery or source builds.
- Extracted the terminal core into the independently maintained `libvterm-enhanced` repository, pinned as a submodule.

## Git and Change Review

- Replaced the separate commit window with an integrated changes panel supporting file selection, amend, commit-and-push, rollback, and diff actions.
- Added read-only side-by-side diff pages with change-block overlays and synchronized scrolling, accessible from working changes and commit details.
- Reworked conflict-resolution pages and connected repository operations to a dedicated Git service.
- Added push previews with commit, file, and target details before confirming a push.
- Refined the commit graph, branch and remote indicators, HEAD marker, and ahead/behind display.
- Reworked remote and proxy management, operation continue/abort controls, and selection handling in context menus.

## Debugging and Agent

- Reworked breakpoint, call-stack, watch, and thread panels around explicit models and shared runtime state.
- Added expandable watch values and refined hot-update availability and debug-console interaction.
- Added Agent and MCP tools for listing, setting, and deleting breakpoints; starting debug sessions; inspecting threads and call stacks; and resuming or stepping execution.
- Applied permission checks to breakpoint changes and debug execution controls.
- Unified script execution around Run and Debug modes and reworked Agent integration with thread lifecycle and captured output.
- Migrated Agent management, provider, MCP, hook, and evaluation views to the shared UI infrastructure.

## Workbench and Editor

- Updated the initial layout: Explorer and Commit share the upper left, Ports and Structure share the lower left, Agent sits on the right, and output tabs sit below the editor.
- Shared the application QML engine across modules, document pages, dialogs, and script-owned UI windows.
- Replaced many injected UI-object references with registered C++ types, properties, and model bindings; centralized common type and style definitions.
- Added Explorer drag-and-drop copying and refined file selection and context-menu behavior.
- Reworked completion, signature, navigation, diagnostics, and structure views, and exposed indentation settings in the status bar.
- Added media pages with audio/video playback, seeking, elapsed-time display, and playback-speed selection.
- Reworked log rendering with configurable long-message collapsing and retained-line limits.
- Fixed editor-popup destruction order, model-role filtering compatibility, and dock-tab text elision.
- Used Scintilla text-update flags to distinguish document edits from selection and display changes.

## Ports and Terminal

- Rebuilt port management with property-based configuration, device discovery models, and shared image previews.
- Added rotation, flipping, blur, color masking, and morphology controls to vision preprocessing, with ROI feedback during selection.
- Made OCR the default recognition mode for newly configured vision ports.
- Fixed terminal IME preedit display and refined terminal initialization, shutdown, management, and context menus.
- Moved the existing enhanced terminal core to `3rd/libvterm-enhanced`, retaining static linkage and its Unicode, hyperlink, and text-style support.

## Build and Distribution

- Adopted package discovery for ICU, KDDockWidgets, Nuspell, OpenCV, QtKeychain, and Tesseract, alongside the existing Qt and OpenSSL integration.
- Switched Lua 5.5 discovery to pkg-config and deployed its runtime DLL.
- Built cmark-gfm, Lexilla, Scintilla, and SimpleBLE from source; added submodules for cmark-gfm, Lexilla, SimpleBLE, and libvterm-enhanced.
- Unified build-time and installation deployment through shared Runtime and Resources components.
- Added Qt deployment and recursive runtime-dependency scanning to collect the required DLLs and plugins.
- Removed the bundled Whisper speech-recognition implementation and model deployment; text-to-speech remains available.

## Upgrade Notes

- Agent and MCP clients should use `run_script` instead of the removed `script_exec` tool. Rediscover tool schemas after upgrading.
- Debug breakpoint tools use zero-based line numbers, matching `line_get`.
- Source checkouts now require initialized submodules, for example with `git submodule update --init --recursive`.
- Lua now links dynamically. Distribute the generated runtime files, including `lua55.dll`, with the application.
- Log configuration now uses `lineLimit` instead of `height`; existing `height` values are still read for compatibility.

# v0.3.2

## Highlights

- Added a local MCP server so external clients can discover UniComm APIs, manage ports, inspect diagnostics, and run Lua scripts.
- Expanded communication workflows with MQTT, implicit FTPS, rebuilt Bluetooth LE support, and configurable TLS for SSL and WebSocket ports.
- Added script-owned UI windows for prompts, file selection, images, key-value data, tables, and plots.
- Added a vision agent for image analysis and visual verification, with dedicated model selection.
- Added a unified Services panel for MCP, language servers, search, and network activity.
- Improved terminal selection, clipboard actions, hyperlinks, and editor assistance.

## Ports and Protocols

- Reworked Bluetooth LE discovery, characteristic and descriptor reads/writes, notification subscriptions, and per-characteristic receive buffers.
- Reworked WebSocket client/server handling and added configurable WS/WSS operation.
- Added persisted TLS settings for CA certificates, certificate chains, private keys, and key passwords, including optional client-certificate verification on servers.
- Added MQTT 3.1.1 connect, subscribe, publish, consume, and disconnect workflows. Publishing and consuming currently support QoS 0; automatic keep-alive heartbeats are not provided.
- Added implicit FTPS with protected data connections and improved FTP reply handling and compatibility fallbacks.
- Exposed UDP socket configuration to Lua and Agent tools.
- Added non-consuming port reads through `peek` and `peekUntil`, and improved buffered protocol reads and HTTP streaming.
- Expanded vision-port access from Lua and Agent tools, including OCR results, and increased the receive-buffer size limit to 64 MiB.
- Reorganized port examples by transport and expanded API annotations.

## Lua and Script UI

- Added `ui.message`, `ui.input`, and `ui.file` for script-driven user interaction.
- Added independent `ui.image`, `ui.database`, `ui.table`, and `ui.plot` windows, with handles for updating and closing them; tables also support export.
- Added function-based `thread.start` with copied captures and independent interpreter globals.
- Added JSON conversion, hashing, and encryption/decryption helpers to the `string` API.
- Expanded keyboard and mouse automation with press/release, position, movement, button selection, and scrolling operations.

## Agent

- Added the vision role and `vision_analyze` tool, with image attachments passed to the selected vision model.
- Added model input-modality display and separate primary, subagent, and vision model selection.
- Improved conversation rendering, attachment history, follow-tail controls, and Markdown tables with copy actions.
- Reworked conversation, turn, message, and tool models and simplified active terminal presentation.
- Made Agent `line_set`, undo, and redo operations save document changes to disk.

## Services

- Added a loopback MCP endpoint at `http://127.0.0.1:32167/mcp` exposing API/demo lookup, port management, diagnostics, and script execution tools.
- Added service status, uptime, event details, activity indicators, and context-menu actions.
- Added network request monitoring with active-request counts, request sources, HTTP status codes, and errors.

## Terminal and Editor

- Added terminal drag selection, double-click word selection, and selection handling across wrapped lines.
- Improved terminal copy/paste menus, bracketed paste, and OSC 8 hyperlink handling.
- Reworked completion, symbol navigation, and signature widgets, including symbol colors and theme integration.
- Refined diagnostics and port settings interfaces, including clearable, revealable, and file-browsing fields.

## Fixes and Dependencies

- Fixed delayed Scintilla callbacks accessing destroyed widgets.
- Fixed WebView native-window leakage outside its host area and unloaded QML views during shutdown.
- Fixed FTP handling of non-standard PWD responses and the MLST-to-SIZE fallback in `exists`.
- Fixed SSE parsing and moved receive-buffer clearing from port close to port open.
- Updated SimpleBLE from 1.0.0 to 1.4.0 and Lua Language Server from 3.18.2 to 3.19.2.

## API Migration

- Replace `io.message` with `ui.message`; review the new title, text, and button arguments.
- Migrate the removed docked database, data-table, and plot workflows to script-owned `ui.database`, `ui.table`, and `ui.plot` windows. The old database/data-table Agent management tools and dedicated data-agent role were removed.
- Replace `thread.start(path)` with `thread.start(function() ... end)`; captured values are copied, and globals are not shared between interpreters.
- Replace `mouse.rightClick(x, y)` with `mouse.click(x, y, "right")`.
- Review existing vision and BLE port scripts against the updated port annotations and transport-specific examples.

# v0.3.1

## Highlights

- Expanded the Agent into an observable end-to-end workflow from workspace inspection and Lua generation to permission-gated execution, tracing, and evaluation.
- Added MCP integration and configurable OpenAI-compatible providers.
- Added transactional Agent changes backed by the global undo/redo stack across documents, databases, data tables, and ports.
- Added runtime steering, lifecycle hooks, retry handling, and configurable execution guardrails.
- Reworked the Agent interface for clearer planning, change review, streaming responses, and execution activity.

## Agent Runtime

- Added custom provider creation and editing with configurable base, chat, and model endpoints.
- Added MCP server discovery, tool registration, execution, and compatibility fallback between stateless and stateful protocol variants.
- Added structured tool-result status propagation across built-in, MCP, Lua, and subagent tools.
- Added configurable limits for context compaction, consecutive tool failures, planning cadence, and total tool calls.
- Added in-turn steering that queues additional user guidance for the next model request.
- Added Lua lifecycle hooks for turn start, turn finish, permission requests, and user input requests.
- Added transient network retries with visible reconnect progress for primary and subagent runs.
- Added text and image attachments to Agent requests.
- Added a dedicated data-agent role and improved subagent result aggregation.
- Added persisted execution evaluation for turn status, timing, time to first token, token usage, model calls, and tool calls.

## Workspace Changes

- Added Agent change transactions with grouped undo, redo, rollback, and document commit handling.
- Extended undo-backed operations to documents, databases, data tables, and ports.
- Added LSP rename support for single-file and workspace-wide edits.
- Added plan and change cards for reviewing an active task and its resulting workspace modifications.
- Improved conversation rollback to restore compaction state and context usage correctly.

## Runtime and UI

- Routed embedded Lua standard input, output, and error streams through terminal sessions, with optional captured output for Agent execution.
- Added throttled streaming Markdown rendering with parsed code blocks, horizontal scrolling, and copy actions.
- Added thinking, context compaction, and reconnect activity indicators.
- Improved turn summaries, collapsed execution traces, steering messages, tool groups, and tooltips.
- Added interactive toast actions and persistent error notifications.
- Added a standalone crash-report viewer.
- Added the product introduction video project and a new real-device Agent workflow demo.
- Unified runtime and MCP client version reporting through `QApplication::applicationVersion()`.

## Fixes

- Fixed a crash when closing document pages.
- Fixed text attachment compatibility and double-wrapped tool arguments from some providers.
- Fixed Agent abort, error, and completion state handling.
- Fixed conversation rollback after context compaction and refreshed the displayed usage value.
- Fixed several Agent layout, turn tooltip, and execution-card behavior issues.

# v0.3.0-alpha1

## Highlights

- Reworked the LLM module into the new Agent module.
- Added solo/team agent workflows with supervisor, software, hardware, and general agent roles.
- Added persistent agent context, SQLite-backed history, token usage tracking, permission controls, and user input request handling.
- Expanded port support with BLE, WebSocket client/server, SSL server, and richer port configuration tools.
- Reworked editor/document internals, including code page/document page naming, search window, Scintilla coordinate cleanup, and UTF-8/UTF-16 fixes.
- Updated terminal rendering and input handling with the UniComm vterm fork.
- Refined the UI with toast notifications, setting windows, permission cards, task state icons, and theme updates.

## Agent

- Replaced the old LLM module with the Agent module.
- Added provider management based on OpenAI-compatible providers.
- Added agent roles for supervisor, software, hardware, and general workflows.
- Added solo/team strategy support.
- Added context compaction, token usage display, and SQLite-backed agent storage.
- Added `plan_update`, `request_user_input`, permission display/control, and multi-input request handling.
- Added file, memory, port, terminal, and tool-call integration for agent workflows.

## Ports and APIs

- Added Bluetooth LE support.
- Added WebSocket client and server support.
- Added SSL server support.
- Added FTP and workspace-relative standard Lua I/O.
- Reworked HTTP, IMAP, SMTP, ModbusAscii, ModbusRtu, ModbusTcp, and port APIs.
- Moved UniComm Lua annotations and demos under `resources/meta/3rd/UniComm`.
- Removed the standalone SendModule.

## Document and Editor

- Reworked Lua pages into code pages and base pages into document pages.
- Added Web page support.
- Moved assistant widgets under the document assistant/module structure.
- Added document search window support.
- Cleaned up Scintilla coordinate handling and fixed UTF-8/UTF-16 position issues.
- Improved Markdown/WebView handling and page naming/icons.

## Terminal

- Switched to the UniComm vterm fork.
- Improved terminal sizing, scrolling, input modifiers, and rendering behavior.
- Expanded terminal session management.

## UI

- Added toast notifications.
- Added agent management UI and permission cards.
- Updated status/task icons and warning/info visuals.
- Improved threadpool, database/datatable, port setting, Git, and main window interactions.
- Updated themes.

## Infrastructure and Dependencies

- Added SQLite runtime dependencies.
- Added Qt SQL and WebSockets runtime dependencies.
- Added SimpleBLE dependencies.
- Added Whisper dependencies.
- Added Lexilla dependencies.
- Updated build/dependency packaging scripts.

## Fixes

- Fixed UTF-8/UTF-16 editor position handling.
- Fixed vterm Ctrl modifier behavior.
- Fixed terminal size policy issues.
- Fixed WebView whitespace/page naming issues.
- Fixed agent abort/error state behavior.

# v0.2.0-alpha3

## Highlights

- Added a built-in Git workflow for status, log graph, diff/show, commit, push, fetch, merge/rebase, upstream detection, proxy configuration, and conflict resolution.
- Introduced a new terminal experience based on vterm/ConPTY, with ANSI/true-color rendering, UTF-8 support, cursor handling, mouse scroll, middle-click paste, and OSC 52 clipboard
  support.
- Added WebView and Markdown page support on top of the DocumentModule foundation.
- Added BigModel provider support.
- Added terminal session management and Markdown syntax highlighting support.
- Improved the desktop UI with better docking and split handles, a tree view toolbar, theme fixes, and explorer fixes.

## Git

- Added Git status, branch, remote, upstream, log graph, and file change display.
- Added commit and push windows, first-push handling, fetch support, and reset/show flows.
- Added merge/rebase and conflict resolution pages/widgets, including single-file and multi-file conflict handling.
- Added Git proxy support.
- Improved Git reliability with process queueing, file watcher handling, UTF-8 fixes, path fixes, and safer behavior during conflict resolution.

## Terminal

- Added vterm/ConPTY terminal widget infrastructure.
- Added ANSI color and true-color rendering.
- Added UTF-8 support, cursor rendering/blinking, resize behavior, scroll handling, mouse/key/modifier event routing, middle-click paste, bell callback, and OSC 52 clipboard
  support.
- Added configurable terminal sessions and batch/PowerShell icons.
- Added a terminal management window and persisted terminal configuration back to `config.json`.

## Document

- Added Markdown page support.
- Added WebView widget support.
- Added document navigation integration with status callbacks.
- Added conflict page/widget support for Git conflict resolution.
- Added Highlight.js-backed Markdown code highlighting.
- Improved Markdown HTML rendering and fixed several Markdown page issues.

## Coding

- Added BigModel provider support.
- Added agent interpreter mode for returning results to the LLM.

## UI

- Improved menu bar, status bar, tree view, split handles, docking visuals, file property dialog, and executable icon.
- Added tooltips to background task/status models.
- Fixed several layout, margin, overlay, theme, and explorer issues.

## Infrastructure

- Added background task infrastructure and status callbacks.
- Reorganized Git-related files under `service/git`.
- Added `QHtmlString` and `QFullHtmlString` conversions to `uni_cast`.
- Optimized CMake configuration and internal signal/property handling.

# v0.2.0-alpha2

## Coding

- Integrated initial LLM support with DeepSeek.

## Dependency

- Upgraded Qt from 6.10.1 to 6.11.1.

## APIs

- Rewrote ModbusAscii APIs.
- Rewrote ModbusRtu APIs.
- Added ModbusTcp support.
- Upgraded SMTP APIs.
- Added IMAP support.
- Added file operation APIs.

## Infrastructure

- Implemented the DocumentModule foundation.
- Added initial image, text, code, and PDF page support.

## UI

- Added dark theme support.
- Added password reveal-on-hover.
- Expanded the menu bar with edit and code actions.
- Added the file property dialog.

# v0.2.0-alpha1

## Infrastructure

- Switched from QScintilla to Scintilla to support newer editor features.
- Added a ring buffer class and API registration for improved port control.
- Changed the overlay to a fullscreen window for better visual presentation.

## Coding

- Added assembly view.
- Improved `textDocument/signatureHelp` support, including function overloads.
- Improved `textDocument/documentSymbol` support, with symbol breadcrumbs displayed below the coding area.

## UI

- Expanded status bar details for cursor position, EOL type, and encoding format.

# v0.1.0

## Initial release
