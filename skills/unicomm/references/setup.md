# Connect an external assistant

1. Download the Windows x64 package from [UniComm Releases](https://github.com/zyt20001205/UniComm/releases). Extract the whole archive to a writable directory and start `UniComm.exe`. Keep the bundled runtime folders in place.
2. Choose **File > Open Workspace** and select the folder for Lua scripts. Open that same folder in the assistant if it will edit files. An external assistant uses its own model provider.
3. Connect a trusted MCP client on the same machine to the Streamable HTTP endpoint `http://127.0.0.1:32167/mcp`. Keep it on loopback. A remote runtime's localhost points to that runtime. The Agensi connection delivers the skill and does not connect to the hardware.

For Codex, merge this entry into the user's MCP configuration if it is missing. Preserve other entries.

```toml
[mcp_servers.unicomm]
url = "http://127.0.0.1:32167/mcp"
```

Alternatively, use the CLI once.

```powershell
codex mcp add unicomm --url http://127.0.0.1:32167/mcp
```

## Check the connection without a device

Refresh the client's MCP tools. Call `api_list` and look for `port`. If a runtime check is requested, pass the following arguments to `run_script`.

```json
{"script":"print('Hello from UniComm')"}
```

Expect the greeting in `output` and an empty `err`. This checks Lua execution only. An empty `port_list` is valid on a fresh workspace.

- **Connection refused** — verify UniComm is running on the client's machine and its MCP service started on port 32167.
- **HTTP 405 in a browser** — the endpoint expects MCP POST requests. Test with the MCP client.
- **Missing tools** — check the client selected the local UniComm server, refresh its tool list and reconnect after starting UniComm. If tools remain unavailable, report the client error and limit work to offline preparation.
- **File not found** — check that edits are saved and use the absolute local file URL. For CSV and other relative output paths, verify the workspace selected in UniComm.
