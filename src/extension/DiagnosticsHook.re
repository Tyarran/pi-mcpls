let editingTools = ["write", "edit"];

let retryDelayMs = 250.;

let wait = delay =>
  Js.Promise.make((~resolve, ~reject as _) =>
    ignore(
      Js.Global.setTimeout(~f=() => resolve(. delay), int_of_float(delay)),
    )
  );

let responseOf = (outcome: Client.outcome) =>
  switch (outcome) {
  | Replied(Ok(json)) =>
    switch (McpProtocol.decodeCallResult(json)) {
    | Ok(result) => Some(Injection.Answered(result))
    | Error(message) =>
      Some(
        Injection.Rejected({
          code: 0,
          message,
        }),
      )
    }
  | Replied(Error(error)) => Some(Injection.Rejected(error))
  | Disconnected => Some(Injection.Disconnected)
  | TimedOut => None
  };

let rec poll = (client, ~arguments, ~deadline) => {
  let remaining = deadline -. Js.Date.now();
  if (remaining <= 0.) {
    Js.Promise.resolve(Some(Injection.timedOut));
  } else {
    Client.request(
      client,
      ~timeoutMs=int_of_float(Float.ceil(remaining)),
      "tools/call",
      McpProtocol.callParams(~name=ToolNames.diagnostics, arguments),
    )
    |> Js.Promise.then_(outcome =>
         switch (Option.map(Injection.step, responseOf(outcome))) {
         | Some(Done(text)) => Js.Promise.resolve(text)
         | Some(Retry) =>
           wait(
             Float.min(retryDelayMs, deadline -. Js.Date.now())
             |> Float.max(0.),
           )
           |> Js.Promise.then_(_ => poll(client, ~arguments, ~deadline))
         | None => Js.Promise.resolve(Some(Injection.timedOut))
         }
       );
  };
};

let diagnose = (session: State.session, path) => {
  let deadline =
    Js.Date.now()
    +. float_of_int(session.config.diagnosticsTimeoutSeconds * 1000);
  let filePath =
    Node.resolvePath(
      session.cwd,
      FilePath.normalize(~home=Node.homedir(), path),
    );
  let arguments = Json.object_([("file_path", Js.Json.string(filePath))]);
  session.ready
  |> Js.Promise.then_(() =>
       ToolNames.hasDiagnostics(Client.tools(session.client))
         ? poll(session.client, ~arguments, ~deadline)
         : Js.Promise.resolve(Some(Injection.unavailable))
     );
};

let patch = (event: Pi.toolResultEvent, text) =>
  Js.Undefined.return({
    Pi.content: Array.append(event.content, [|PiTool.text(text)|]),
    structuredContent: event.structuredContent,
  });

let handle = (event: Pi.toolResultEvent, _context) =>
  switch (
    List.mem(event.toolName, editingTools) && !event.isError,
    State.get(),
    Json.string(event.input, "path"),
  ) {
  | (true, Some(session), Some(path)) =>
    (
      try(diagnose(session, path)) {
      | _ => Js.Promise.resolve(Some(Injection.unavailable))
      }
    )
    |> Js.Promise.then_(text =>
         Js.Promise.resolve(
           switch (text) {
           | Some(text) => patch(event, text)
           | None => Js.Undefined.empty
           },
         )
       )
    |> Js.Promise.catch(_ =>
         Js.Promise.resolve(patch(event, Injection.unavailable))
       )
  | (false, _, _)
  | (_, None, _)
  | (_, _, None) => Js.Promise.resolve(Js.Undefined.empty)
  };

let register = pi => Pi.onToolResult(pi, handle);
