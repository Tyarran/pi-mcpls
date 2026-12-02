# pi-mcpls

A [pi](https://pi.dev) extension that brings language-server intelligence to the agent through [mcpls](https://github.com/bug-ops/mcpls), the MCP-to-LSP bridge.

It replaces `pi-lens` with a thin layer: mcpls runs the language servers you configured, and pi-mcpls

- appends the **diagnostics of the changed file** to the result of every `write` and `edit`;
- exposes **every mcpls tool as a native pi tool** prefixed with `lsp_` (`lsp_get_definition`, `lsp_get_references`, `lsp_rename_symbol`…);
- ships the `lsp-tools` skill, which explains how to combine those tools;
- adds a `/mcpls-doctor` command to check that everything works.

## How it works

- At session start, pi-mcpls spawns its own `mcpls --trust-project-config` in the session directory and talks to it over stdio (JSON-RPC, one message per line). It stops it when the session ends. It does not go through pi's MCP support.
- The tools are mirrored from `tools/list`: names get the `lsp_` prefix, descriptions and parameter schemas are kept as mcpls sends them. A new mcpls version brings its new tools without any change here.
- After a successful `write` or `edit`, pi-mcpls calls mcpls' `get_diagnostics` on the file and waits at most `diagnosticsTimeoutSeconds`. It retries while the language server is still starting. Then it appends:
  - nothing when the file is clean or no language server covers it;
  - `Diagnostics LSP :` and one line per diagnostic, every severity: `L12:5 error [ruff F401] 'os' imported but unused` (the raw mcpls answer when it cannot be read);
  - `⏳ diagnostics non disponibles (timeout)` when the deadline passed;
  - `⚠️ diagnostics indisponibles (erreur mcpls)` when mcpls is missing, crashed, or has no `get_diagnostics` tool.
- The `write` or `edit` itself never fails because of pi-mcpls.
- In the interface, the appended text is drawn below the diff of `edit` (and below the result of `write`), colored by severity.
- A rule added to the system prompt tells the agent that it does not need `lsp_get_diagnostics` for the file it just changed.

Which language servers run, and when, is decided by your mcpls configuration. Heavy servers can start on demand and stop when idle with `start = "on_demand"` and `idle_stop_seconds` (see the [mcpls configuration guide](https://bug-ops.github.io/mcpls/guide/configuration.html)).

## Requirements

- `mcpls` on the `PATH` ([installation](https://bug-ops.github.io/mcpls/getting-started/installation.html)). Any version works: pi-mcpls only relies on MCP, `tools/list` and the `get_diagnostics` tool.
- The language servers of your projects, declared in an `mcpls.toml`: `~/.config/mcpls/mcpls.toml`, or a `mcpls.toml` at the project root (loaded because pi-mcpls passes `--trust-project-config`).
- `get_diagnostics` is answered by one server per language. Since mcpls 0.11, two servers of the same language need `handles` (for example `ty` as catch-all and `ruff` with `handles = ["format_document", "format_range", "code_actions"]`), otherwise mcpls refuses to start.
- To build: [mise](https://mise.jdx.dev), or opam 2 and Node.js ≥ 22.19 installed manually.

## Installation

```sh
git clone https://github.com/Tyarran/pi-mcpls.git ~/Projects/pi-mcpls
cd ~/Projects/pi-mcpls
mise install
opam init -a --bare            # first opam use only
opam switch create . 5.5.0 --deps-only --with-test -y
eval $(opam env)
npm ci
dune build
```

Register the extension in `~/.pi/agent/settings.json`, with a path relative to that file or absolute:

```json
{
  "packages": ["../../Projects/pi-mcpls"]
}
```

Then run `/reload` in pi.

Load pi-mcpls only once per machine, and remove what it replaces, otherwise language servers run twice:

- remove `npm:pi-lens` from `packages`;
- remove the `mcpls` server from `~/.pi/agent/mcp.json`.

## Update

```sh
cd ~/Projects/pi-mcpls
git pull
npm ci
dune build
```

Then run `/reload` in pi.

## Configuration

pi-mcpls reads the `pi-mcpls` key of pi's settings: `~/.pi/agent/settings.json`, overridden by the `.pi/settings.json` of a trusted project.

```json
{
  "pi-mcpls": {
    "diagnosticsTimeoutSeconds": 30
  }
}
```

| Key | Type | Default | Description |
|---|---|---|---|
| `diagnosticsTimeoutSeconds` | positive integer | `30` | How long a `write` or `edit` waits for diagnostics. An invalid value falls back to the default. |

Calls to `lsp_*` tools have no timeout in pi-mcpls: mcpls bounds them with `request_timeout_seconds`.

## `/mcpls-doctor`

Shows, in the interface only (nothing reaches the agent):

- the state of the extension: mcpls process, PID, version, uptime, number of `lsp_*` tools, whether `get_diagnostics` is available, the timeout and the directory, and the last lines mcpls wrote on stderr when it failed;
- a summary of `mcpls doctor` run in the session directory: verdict and state of each language server.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

[MIT](LICENSE)
