<div align="center">

<img src="resources/icon/icon.ico" alt="UniComm icon" width="112">

<h1>UniComm</h1>

<p><strong>Build software that moves the real world.</strong></p>

<p>
UniComm is a Windows IDE for building software that talks to physical devices.
Write Lua yourself, work with the built-in Agent, or connect an external AI coding assistant through MCP.
</p>

<p>
<a href="https://github.com/zyt20001205/UniComm/releases"><img src="https://img.shields.io/github/v/release/zyt20001205/UniComm?color=%2334D058&amp;label=Version" alt="GitHub release"></a>
<a href="LICENSE"><img src="https://img.shields.io/badge/License-GPLv3-blue.svg" alt="License: GPL v3"></a>
<a href="https://www.qt.io/"><img src="https://img.shields.io/badge/Qt-6-green" alt="Qt 6"></a>
<a href="https://github.com/zyt20001205/UniComm/releases"><img src="https://img.shields.io/badge/Platform-Windows-lightgrey" alt="Platform: Windows"></a>
</p>

<p>
<strong><a href="https://github.com/zyt20001205/UniComm/releases">Download for Windows</a></strong> |
<strong><a href="https://www.bilibili.com/video/BV1vMSTz9E2s/">Watch Intro</a></strong> |
<strong><a href="#documentation">Docs</a></strong> |
<a href="#see-it-in-action">Demos</a> |
<a href="CHANGELOG.md">Changelog</a>
</p>

</div>

<p align="center">
<a href="docs/assets/screenshot/hero.png"><img src="docs/assets/screenshot/hero.png" alt="Bambu Lab A1 in UniComm: a Lua terminal shows nozzle and bed temperatures and a camera frame, and a 3D printer model has a chamber light control."></a>
</p>

<p align="center"><sub>Two views of the same Bambu Lab A1, built with UniComm. An interactive Lua terminal shows live telemetry and camera footage, while a 3D web interface controls the chamber light.</sub></p>

## What is UniComm?

Turning on a printer's light takes one command. How do you know it worked?
Read the next status report and check the camera. In UniComm, you can put
that sequence in a Lua function and call it from a key in the terminal or
a button on a 3D model.

UniComm keeps the device connections, Lua editor, debugger, and Git history
in one workspace. The code is yours to inspect, change, and run again
without another model call.

## From Hardware to Applications

Give each connection a name. If a device moves to a different COM port or
IP address, update the connection settings without changing your script.

```mermaid
flowchart TB
    devices["Serial · HID · TCP · TLS · UDP · WebSocket · Bluetooth LE · Vision"]
    devices --> ports["Named ports and common I/O"]
    ports --> builtins["Modbus · HTTP · MQTT · FTP · SMTP · IMAP"]
    ports --> custom["Direct I/O and custom protocols"]
    builtins --> lua["Lua runtime"]
    custom --> lua
    lua --> background["Background tasks"]
    lua --> terminal["Interactive terminal"]
    lua --> web["Web and 3D interfaces"]
```

Use a built-in protocol when it fits. For example, [subscribe to an MQTT topic](resources/meta/3rd/UniComm/demo/mqtt.lua)
over TCP or TLS, or [read and write Modbus RTU registers](resources/meta/3rd/UniComm/demo/modbusRtu.lua)
over serial. For a device with its own wire format, use [port I/O](resources/meta/3rd/UniComm/demo/port/common.lua)
to send bytes and read a reply by length or delimiter. A [Vision port](resources/meta/3rd/UniComm/demo/port/vision.lua)
can return a JPEG frame alongside recognition results.

## Built for AI Agents

### Built-in Agent

Give the Agent a protocol document and a task. It can look up Lua APIs,
inspect configured ports, edit a script, and check diagnostics. Depending
on the access mode, it asks for approval before editing files or running
code. You can review the changes and follow the execution trace in the IDE.

### External assistants via MCP

Connect an MCP client to UniComm's local Model Context Protocol server at
`http://127.0.0.1:32167/mcp`. The assistant can use its own editor to write
workspace files and UniComm's tools to discover devices, configure ports, inspect diagnostics,
run Lua, set breakpoints, and step through code.

The [UniComm skill](skills/unicomm/SKILL.md) includes a [connection guide](skills/unicomm/references/setup.md)
and a [first run without hardware](skills/unicomm/examples/terminal.md).

For the A1 terminal shown above, an external assistant used an existing
printer driver library to write the Lua script. It configured the connections
and ran the script through MCP. Pressing **L** toggles the light, and the
event log shows the printer's confirmation.

Connect only trusted clients. The built-in Agent's approval settings do not
apply to external MCP calls.

## One Runtime, Multiple Interfaces

The same Lua device code can serve all three uses:

- **Background tasks:** Collect readings, log events, or send alerts without building a UI.
- **Interactive terminal:** Read keyboard input, display live values, and draw camera frames at the cursor with [`io.image()`](resources/meta/3rd/UniComm/library/io.d.lua).
- **Web and 3D interfaces:** Open a local HTML page with [`ui.web()`](resources/meta/3rd/UniComm/library/ui.d.lua) and call `Thread.exec()` to handle events. JavaScript can call Lua functions, and Lua can push readings to connected pages. See the [two-way counter example](resources/meta/3rd/UniComm/demo/ui.lua).

<a id="demos"></a>

## See It in Action

**[Watch the UniComm 1.0 intro](https://www.bilibili.com/video/BV1vMSTz9E2s/)** to see
how a Lua terminal and a 3D web interface connect to the same Bambu Lab A1.

### Earlier demos

These recordings show earlier versions of UniComm.

| Demo | What happens |
|:-----|:-------------|
| [From Protocol to Proof](https://www.bilibili.com/video/BV1oybT64Edo/) | The Agent reads an ESP32 protocol, asks which serial connection to use, and runs the Lua script on real hardware after approval. The trace shows how it verified the result. |
| [Modbus telemetry to FTP](https://www.bilibili.com/video/BV1Jxby6NEVr/) | The Agent collects Modbus RTU samples in a DataTable, exports a CSV file, uploads it over FTP, and verifies the upload. |
| [ESP protocol to Bark notification](https://www.bilibili.com/video/BV1cZbQ64EYA/) | A Lua script blinks an ESP32 LED, checks its state, and sends a Bark notification when the task is complete. |

## Getting Started

1. Download the Windows x64 package from [Releases](https://github.com/zyt20001205/UniComm/releases).
2. Extract the entire package to a writable folder and run `UniComm.exe`. Keep the runtime folders beside the executable.
3. Choose **File > Open Workspace** and select a folder for your scripts.
4. Create `hello.lua` in that folder, save the following code, and choose **Exec > Run hello.lua**.

```lua
print("Hello from UniComm")
print("Configured ports:", Port.list())
```

The terminal shows the greeting and any configured ports. You don't need
hardware or an AI provider for this first run.

Next, pick a [Lua example](resources/meta/3rd/UniComm/demo) and configure the port it expects.
Check the commands and addresses before running it: some examples write to the device.

Only the built-in Agent needs an AI provider configured in UniComm. To use it,
open the Agent management window and add an OpenAI-compatible provider.

## Documentation

- [Lua API reference](resources/meta/3rd/UniComm/library) and [runnable examples](resources/meta/3rd/UniComm/demo)
- [Capability overview](docs/capabilities.md)
- [Architecture](docs/architecture.md)
- [Changelog](CHANGELOG.md)
- [Legacy technical matrix and development schedule](docs/README_legacy.md)

## Project Status

**v1.0.2** is a portable Windows x64 release.
Upgrading from v1.0.1? Check the [port migration notes](CHANGELOG.md#upgrading-from-v101)
before running scripts that rely on automatic line endings or checksums.

Some features are experimental. Review scripts before running them on real
hardware. UniComm is not a safety-certified control system.

## License

UniComm is licensed under the [GNU General Public License v3.0](LICENSE).
