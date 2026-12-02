let prefix = "lsp_";

let mirrored = name => prefix ++ name;

let diagnostics = "get_diagnostics";

let hasDiagnostics = tools =>
  List.exists((tool: McpProtocol.tool) => tool.name == diagnostics, tools);
