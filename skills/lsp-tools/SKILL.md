---
name: lsp-tools
description: How to use the lsp_* code intelligence tools of pi-mcpls (definitions, references, hover, symbols, call and type hierarchies, rename, code actions, formatting, diagnostics). Use before navigating or refactoring code with lsp_* tools.
---

# Using the lsp_* tools

The `lsp_*` tools are answered by language servers through mcpls. They only read code: rename, code actions and formatting return edits that you apply yourself with `edit` or `write`.

## Diagnostics are automatic

After every `write` or `edit`, the diagnostics of the changed file are appended to the tool result:

- nothing appended: the file is clean, or no language server covers it;
- `Diagnostics LSP :` followed by one line per diagnostic, `L<line>:<column> <severity> [<source> <code>] <message>`;
- `⏳ diagnostics non disponibles (timeout)`: the server did not answer in time, the file was not checked;
- `⚠️ diagnostics indisponibles (erreur mcpls)`: mcpls is not running or failed, the file was not checked.

Call `lsp_get_diagnostics` only for files you did not just edit. Only an empty list with `availability: "published"` means a file is clean.

## Positions

`line` and `character` are 1-based, in requests and in results. Columns count UTF-16 code units, which is the character count for ASCII. If a result carries `positions_degraded: "request"`, the position was sent unconverted and the answer may be about another symbol.

## Aim by name

Where a tool accepts `symbol_name` (`lsp_get_hover`, `lsp_get_definition`, `lsp_get_references`, `lsp_go_to_implementation`, `lsp_go_to_type_definition`, `lsp_prepare_call_hierarchy`, `lsp_rename_symbol`), prefer it to counting columns, optionally narrowed by `symbol_kind` and `container`. The symbol must be defined in that file. An ambiguous or unknown name fails with the candidates or the reason: narrow it, or give `line` and `character` instead. Use `lsp_get_document_symbols` or `lsp_workspace_symbol_search` to find names and files.

## Typical flows

- Find a symbol: `lsp_workspace_symbol_search` → `lsp_get_definition` → `lsp_get_references`.
- Understand a call graph: `lsp_prepare_call_hierarchy`, then `lsp_get_incoming_calls` or `lsp_get_outgoing_calls` with a returned item.
- Understand a type: `lsp_prepare_type_hierarchy`, then `lsp_get_supertypes` or `lsp_get_subtypes`.
- Rename: `lsp_prepare_rename` → `lsp_rename_symbol`, then apply every returned change.

## Read incompleteness signals

- `indexing_in_progress: true`: the server was still loading; call again before concluding that something is unused or clean.
- `truncated: true`: more results exist than were returned.
- `out_of_workspace: true`: the location is outside the project (standard library, dependency).
- `workspace_root` next to relative `uri` values: resolve them against it and pass absolute paths as `file_path`.
- A retryable error (server initializing, workspace indexing): wait and call again.
- `context: "enclosing_symbol"` names the function around each location or diagnostic; ask for it only when you need it, it costs one request per file.

## Apply returned edits

`lsp_rename_symbol`, `lsp_get_code_actions`, `lsp_format_document` and `lsp_format_range` only propose edits. Apply the changes in order with `edit`, including file operations. If `dropped` is not empty, the edit is incomplete: do not apply it blindly.

## Support and recovery

`lsp_get_tool_support` shows which tools work for which languages. `lsp_get_server_messages` and `lsp_get_server_logs` explain a server that stays silent. `lsp_restart_server` restarts a wedged server; use it as a last resort. Tools missing from your tool list are disabled in the mcpls configuration.
