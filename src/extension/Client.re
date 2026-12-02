type outcome =
  | Replied(result(Js.Json.t, JsonRpc.error))
  | Disconnected
  | TimedOut;

type t = {
  child: Node.childProcess,
  startedAt: float,
  pending: Hashtbl.t(int, outcome => unit),
  mutable buffer: LineBuffer.t,
  mutable nextId: int,
  mutable connection: Doctor.connection,
  mutable server: option(McpProtocol.server),
  mutable tools: list(McpProtocol.tool),
  mutable stderr: list(string),
};

let program = "mcpls";

let arguments = [|"--trust-project-config"|];

let initializeTimeoutMs = 30000;

let stderrLimit = 20;

let isAlive = client =>
  switch (client.connection) {
  | Starting
  | Ready => true
  | Stopped
  | Failed(_) => false
  };

let isReady = client =>
  switch (client.connection) {
  | Ready => true
  | Starting
  | Stopped
  | Failed(_) => false
  };

let tools = client => client.tools;

let settleAll = (client, outcome) => {
  let settles =
    Hashtbl.fold((_, settle, all) => [settle, ...all], client.pending, []);
  Hashtbl.reset(client.pending);
  List.iter(settle => settle(outcome), settles);
};

let fail = (client, reason) =>
  if (isAlive(client)) {
    client.connection = Failed(reason);
    client.tools = [];
    settleAll(client, Disconnected);
    Node.kill(client.child, "SIGTERM");
  };

let send = (client, line) =>
  if (isAlive(client)) {
    Node.write(Node.stdin(client.child), line ++ "\n");
  };

let rememberStderr = (client, chunk) => {
  let lines =
    client.stderr
    @ List.filter(
        line => String.trim(line) != "",
        String.split_on_char('\n', chunk),
      );
  let skip = max(0, List.length(lines) - stderrLimit);
  client.stderr = List.filteri((index, _) => index >= skip, lines);
};

let handle = (client, line) =>
  switch (JsonRpc.decode(line)) {
  | Response(id, result) =>
    Option.iter(
      settle => settle(Replied(result)),
      Hashtbl.find_opt(client.pending, id),
    )
  | Request(id, "ping") =>
    send(client, JsonRpc.reply(id, Json.object_([])))
  | Request(id, name) =>
    send(client, JsonRpc.replyError(id, JsonRpc.methodNotFound(name)))
  | Notification(_)
  | Invalid => ()
  };

let receive = (client, chunk) => {
  let (buffer, lines) = LineBuffer.push(client.buffer, chunk);
  client.buffer = buffer;
  List.iter(handle(client), lines);
};

let exitReason = (code, signalName) =>
  switch (Js.Null.toOption(code), Js.Null.toOption(signalName)) {
  | (Some(code), _) => "mcpls exited with code " ++ string_of_int(code)
  | (None, Some(signalName)) => "mcpls was killed by " ++ signalName
  | (None, None) => "mcpls exited"
  };

let errorMessage = error =>
  Option.value(Js.Exn.message(error), ~default="mcpls failed");

let start = (~cwd) => {
  let child =
    Node.spawn(
      program,
      arguments,
      {
        cwd,
        stdio: [|"pipe", "pipe", "pipe"|],
        env: Node.environment,
      },
    );
  let client = {
    child,
    startedAt: Js.Date.now(),
    pending: Hashtbl.create(16),
    buffer: LineBuffer.empty,
    nextId: 1,
    connection: Starting,
    server: None,
    tools: [],
    stderr: [],
  };
  Node.onError(child, error => fail(client, errorMessage(error)));
  Node.onClose(child, (code, signalName) =>
    fail(client, exitReason(code, signalName))
  );
  Node.onWriteError(Node.stdin(child), error =>
    fail(client, errorMessage(error))
  );
  let stdout = Node.stdout(child);
  Node.setEncoding(stdout, "utf8");
  Node.onData(stdout, receive(client));
  let stderr = Node.stderr(child);
  Node.setEncoding(stderr, "utf8");
  Node.onData(stderr, rememberStderr(client));
  client;
};

let request = (client, ~timeoutMs=?, name, params) =>
  Js.Promise.make((~resolve, ~reject as _) =>
    if (isAlive(client)) {
      let id = client.nextId;
      client.nextId = id + 1;
      let timer = ref(None);
      let settle = outcome => {
        Hashtbl.remove(client.pending, id);
        Option.iter(Js.Global.clearTimeout, timer^);
        resolve(. outcome);
      };
      Hashtbl.replace(client.pending, id, settle);
      timer :=
        Option.map(
          delay =>
            Js.Global.setTimeout(~f=() => settle(TimedOut), max(delay, 0)),
          timeoutMs,
        );
      send(client, JsonRpc.request(~id, ~name, params));
    } else {
      resolve(. Disconnected);
    }
  );

let failure = (client, step, outcome) =>
  switch (outcome) {
  | Replied(Error(error: JsonRpc.error)) =>
    fail(client, step ++ " failed: " ++ error.message)
  | TimedOut => fail(client, step ++ " timed out")
  | Replied(Ok(_))
  | Disconnected => ()
  };

let listTools = client =>
  request(
    client,
    ~timeoutMs=initializeTimeoutMs,
    "tools/list",
    Json.object_([]),
  )
  |> Js.Promise.then_(outcome => {
       switch (outcome) {
       | Replied(Ok(result)) =>
         switch (McpProtocol.decodeTools(result)) {
         | Ok(tools) when isAlive(client) =>
           client.tools = tools;
           client.connection = Ready;
         | Ok(_) => ()
         | Error(message) => fail(client, message)
         }
       | Replied(Error(_))
       | Disconnected
       | TimedOut => failure(client, "tools/list", outcome)
       };
       Js.Promise.resolve();
     });

let initialize = (client, ~version) =>
  request(
    client,
    ~timeoutMs=initializeTimeoutMs,
    "initialize",
    McpProtocol.initializeParams(~name="pi-mcpls", ~version),
  )
  |> Js.Promise.then_(outcome =>
       switch (outcome) {
       | Replied(Ok(result)) =>
         client.server = Some(McpProtocol.decodeServer(result));
         send(
           client,
           JsonRpc.notification(
             ~name="notifications/initialized",
             Json.object_([]),
           ),
         );
         listTools(client);
       | Replied(Error(_))
       | Disconnected
       | TimedOut =>
         failure(client, "initialize", outcome);
         Js.Promise.resolve();
       }
     )
  |> Js.Promise.catch(error => {
       fail(client, Js.String.make(error));
       Js.Promise.resolve();
     });

let stop = client =>
  if (isAlive(client)) {
    client.connection = Stopped;
    client.tools = [];
    settleAll(client, Disconnected);
    Node.kill(client.child, "SIGTERM");
  };

let status = (client, ~config: Config.t, ~cwd): Doctor.status => {
  let alive = isAlive(client);
  {
    connection: client.connection,
    pid: alive ? Node.pid(client.child) : None,
    uptimeSeconds:
      alive
        ? Some(int_of_float((Js.Date.now() -. client.startedAt) /. 1000.))
        : None,
    server: client.server,
    tools: List.length(client.tools),
    diagnostics: ToolNames.hasDiagnostics(client.tools),
    timeoutSeconds: config.diagnosticsTimeoutSeconds,
    cwd,
    stderr: client.stderr,
  };
};
