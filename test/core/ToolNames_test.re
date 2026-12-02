open Jest;
open Expect;

let tool = name => {
  McpProtocol.name,
  description: "",
  inputSchema: Js.Json.null,
};

describe("ToolNames", () => {
  test("prefixes mirrored tools", () =>
    expect(ToolNames.mirrored("get_hover")) |> toEqual("lsp_get_hover")
  );

  test("finds get_diagnostics", () =>
    expect((
      ToolNames.hasDiagnostics([
        tool("get_hover"),
        tool("get_diagnostics"),
      ]),
      ToolNames.hasDiagnostics([tool("lsp_get_diagnostics")]),
    ))
    |> toEqual((true, false))
  );
});
