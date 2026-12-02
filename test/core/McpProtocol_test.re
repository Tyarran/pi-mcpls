open Jest;
open Expect;

describe("McpProtocol", () => {
  test("builds initialize params", () =>
    expect(McpProtocol.initializeParams(~name="pi-mcpls", ~version="1"))
    |> toEqual(
         Helpers.json(
           {|{"protocolVersion":"2025-06-18","capabilities":{},"clientInfo":{"name":"pi-mcpls","version":"1"}}|},
         ),
       )
  );

  test("decodes the server info", () =>
    expect((
      McpProtocol.decodeServer(
        Helpers.json({|{"serverInfo":{"name":"mcpls","version":"0.11.0"}}|}),
      ),
      McpProtocol.decodeServer(Helpers.json("{}")),
    ))
    |> toEqual((
         {
           McpProtocol.name: "mcpls",
           version: "0.11.0",
         },
         {
           McpProtocol.name: "unknown",
           version: "unknown",
         },
       ))
  );

  test("decodes tools and skips nameless entries", () =>
    expect(
      McpProtocol.decodeTools(
        Helpers.json(
          {|{"tools":[{"name":"get_hover","description":"Hover","inputSchema":{"type":"object","required":["file_path"]}},{"description":"no name"},{"name":"bare"}]}|},
        ),
      ),
    )
    |> toEqual(
         Ok([
           {
             McpProtocol.name: "get_hover",
             description: "Hover",
             inputSchema:
               Helpers.json({|{"type":"object","required":["file_path"]}|}),
           },
           {
             name: "bare",
             description: "",
             inputSchema: Helpers.json({|{"type":"object"}|}),
           },
         ]),
       )
  );

  test("rejects a tools/list result without tools", () =>
    expect(McpProtocol.decodeTools(Helpers.json("{}")))
    |> toEqual(Error("tools/list returned no tools array"))
  );

  test("builds call params", () =>
    expect(
      McpProtocol.callParams(
        ~name="get_diagnostics",
        Helpers.json({|{"file_path":"/a.py"}|}),
      ),
    )
    |> toEqual(
         Helpers.json(
           {|{"name":"get_diagnostics","arguments":{"file_path":"/a.py"}}|},
         ),
       )
  );

  test("decodes a call result", () => {
    let result =
      Helpers.callResult(
        {|{"content":[{"type":"text","text":"a"},{"type":"text","text":"b"}],"structuredContent":{"x":1},"isError":true}|},
      );
    expect((
      McpProtocol.text(result),
      result.structuredContent,
      result.isError,
    ))
    |> toEqual(("a\nb", Some(Helpers.json({|{"x":1}|})), true));
  });

  test("rejects a call result without content", () =>
    expect(McpProtocol.decodeCallResult(Helpers.json("{}")))
    |> toEqual(Error("tools/call returned no content array"))
  );

  test("keeps text and images, turns other content into text", () =>
    expect(
      McpProtocol.displayable(
        Helpers.callResult(
          {|{"content":[{"type":"text","text":"a"},{"type":"image","data":"x","mimeType":"image/png"},{"type":"resource","resource":{"uri":"u"}}]}|},
        ),
      ),
    )
    |> toEqual([|
         Helpers.json({|{"type":"text","text":"a"}|}),
         Helpers.json({|{"type":"image","data":"x","mimeType":"image/png"}|}),
         Helpers.json(
           {|{"type":"text","text":"{\"type\":\"resource\",\"resource\":{\"uri\":\"u\"}}"}|},
         ),
       |])
  );
});
