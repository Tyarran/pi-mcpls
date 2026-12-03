# Contributing to pi-mcpls

This guide describes how the code is organized and the rules every change follows. The goal is simple, readable code that uses the idioms of Reason and OCaml, with the domain expressed in types.

## Setup

```sh
mise install
opam switch create . 5.5.0 --deps-only --with-test -y
eval $(opam env)
npm ci
```

| Command | Effect |
|---|---|
| `dune build` | Build the extension and the tests |
| `npm test` | Build and run every Jest suite |
| `npm run fmt` | Format the Reason sources (`dune build @fmt --auto-promote`) |

The CI checks formatting, builds and runs the tests on every push.

## Architecture

```
src/
├── core/         Pure domain logic. Knows nothing about pi, Node or mcpls processes.
├── bindings/     Typed externals for pi and Node. No logic.
└── extension/    Wires the core to pi: the mcpls client, events, tools and the command.
skills/
└── lsp-tools/    The skill shipped with the extension.
test/
├── core/         Unit tests of the core modules.
└── integration/  Tests of the extension against a fake pi and a fake mcpls.
```

Dependencies only point downwards: `extension` uses `core` and `bindings`; `core` and `bindings` never use `extension`; `core` never uses `bindings`.

### Core

| Module | Responsibility |
|---|---|
| `Json` | Typed field access, parsing and building of JSON values |
| `Config` | The `pi-mcpls` settings, decoded into a record with defaults |
| `LineBuffer` | Splits the stdout chunks of mcpls into complete lines |
| `JsonRpc` | Encodes and decodes JSON-RPC 2.0 messages |
| `McpProtocol` | The MCP messages pi-mcpls uses: `initialize`, `tools/list`, `tools/call` |
| `ToolNames` | The `lsp_` prefix and the `get_diagnostics` contract |
| `FilePath` | Normalizes the path given to `write` and `edit` (`@`, `~`) |
| `Diagnostics` | Decodes a `get_diagnostics` answer and formats it compactly |
| `Injection` | Decides what to append after an edit, and the texts shown to the model |
| `Doctor` | Texts of `/mcpls-doctor` |
| `Display` | Finds the text appended to a result and gives each line a tone for the interface |

### Bindings

`Pi`, `PiTool`, `PiTui` and `Node` declare externals and the records they exchange with JavaScript. They contain no logic beyond building the values JavaScript expects; `Pi.decorateToolResults` is the only glue, wrapping the renderer pi would use for a tool.

### Extension

| Module | Responsibility |
|---|---|
| `Client` | The mcpls process: spawn, handshake, request correlation, timeouts, failure and stop |
| `State` | The only module-level mutable state: the current session |
| `Mirror` | Registers every mcpls tool as an `lsp_*` pi tool |
| `DiagnosticsHook` | The `tool_result` handler that appends diagnostics after `write` and `edit` |
| `DiagnosticsView` | Draws the appended diagnostics below the built-in result of `write` and `edit` |
| `Guidance` | The system prompt rule about automatic diagnostics |
| `DoctorCommand` | `/mcpls-doctor` and the `mcpls doctor` run |
| `Extension` | Entry point: session lifecycle and wiring, nothing else |

## Code guidelines

### Keep the core pure

The core is a set of functions from values to values. Effects (pi calls, processes, files, time) live in `extension/`, through `bindings/`. A function that needs an effect receives its result as an argument: `FilePath.normalize(~home, path)` takes the home directory instead of asking Node.

### Parse, don't validate

Untrusted input (settings, mcpls messages, tool arguments) is decoded once, at the boundary, into precise types: a line from mcpls becomes a `JsonRpc.message`, a diagnostics answer a `Diagnostics.report`.

### Make illegal states unrepresentable

Prefer variants to booleans and options that depend on each other: the connection to mcpls is `Starting | Ready | Stopped | Failed(reason)`.

### Errors are values

- The core returns `result` or `option` and never raises.
- Error messages name the faulty value.
- In `extension/`, nothing may break pi: a missing or crashing mcpls becomes a `Failed` connection, and a failing diagnostics lookup becomes a short text appended to the edit.

### Match exhaustively

Never use a wildcard `_` on a variant defined in this project: adding a constructor must break the build where it is not handled.

### Small modules, minimal interfaces

- Every module of `src/` has a `.rei` interface exposing only what other modules use.
- A module has one responsibility, stated by its name.
- Functions stay short; extract a named function rather than nesting.

### Strings

Non-ASCII literals (emoji, accents) are written as `{js|…|js}`: plain Reason strings are byte strings, and Melange would emit them as mojibake.

### No comments

Code explains itself through names and types. Do not add comments; rename or extract instead.

### Formatting

Run `npm run fmt` before committing. The CI rejects unformatted code.

## Tests

- Every core module has a test file named after it: `test/core/Diagnostics_test.re`.
- Tests use the public interface (`.rei`) only.
- Prefer `testAll` with a table of cases to repeated tests.
- `test/integration/` loads the extension with `FakePi` and replaces `mcpls` on the `PATH` with `FakeMcpls`, a small Node script whose answers depend on the file name (`bad.py`, `clean.py`, `slow.py`, `starting.py`, `outside.re`, anything else is not covered). Extend them when the extension relies on another behavior.
- A bug fix comes with a test that fails without the fix.

## Workflow

- Version control uses [jj](https://jj-vcs.github.io/jj/).
- Commits follow [Conventional Commits](https://www.conventionalcommits.org/): `feat:`, `fix:`, `refactor:`, `test:`, `docs:`, `chore:`.
- A commit that completes an issue ends with `Closes #<number>`.
- Each commit builds, is formatted and passes the tests.
