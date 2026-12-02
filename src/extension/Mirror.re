let notRunning = "mcpls is not running";

let resultOf = (outcome: Client.outcome) =>
  switch (outcome) {
  | Replied(Ok(json)) =>
    switch (McpProtocol.decodeCallResult(json)) {
    | Ok(result) => {
        PiTool.content:
          Array.map(PiTool.fromJson, McpProtocol.displayable(result)),
        isError: result.isError,
      }
    | Error(message) => PiTool.failure(message)
    }
  | Replied(Error(error)) =>
    PiTool.failure(
      Printf.sprintf("mcpls error %d: %s", error.code, error.message),
    )
  | Disconnected => PiTool.failure(notRunning)
  | TimedOut => PiTool.failure("mcpls did not answer")
  };

let call = (name, arguments) =>
  switch (State.get()) {
  | Some(session) =>
    Client.request(
      session.client,
      "tools/call",
      McpProtocol.callParams(~name, arguments),
    )
    |> Js.Promise.then_(outcome => Js.Promise.resolve(resultOf(outcome)))
  | None => Js.Promise.resolve(PiTool.failure(notRunning))
  };

let definition = (tool: McpProtocol.tool): PiTool.definition => {
  let name = ToolNames.mirrored(tool.name);
  {
    name,
    label: name,
    description: tool.description,
    parameters: tool.inputSchema,
    execute: (_toolCallId, arguments) => call(tool.name, arguments),
  };
};

let register = (pi, tools) =>
  List.iter(tool => Pi.registerTool(pi, definition(tool)), tools);
