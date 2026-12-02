type connection =
  | Starting
  | Ready
  | Stopped
  | Failed(string);

type status = {
  connection,
  pid: option(int),
  uptimeSeconds: option(int),
  server: option(McpProtocol.server),
  tools: int,
  diagnostics: bool,
  timeoutSeconds: int,
  cwd: string,
  stderr: list(string),
};

type run = {
  exitCode: option(int),
  stdout: string,
  stderr: string,
};

let connectionText = connection =>
  switch (connection) {
  | Starting => {js|⏳ démarrage|js}
  | Ready => {js|✅ connecté|js}
  | Stopped => {js|⏹️ arrêté|js}
  | Failed(reason) => {js|❌ |js} ++ reason
  };

let orDash = value => Option.value(value, ~default="-");

let check = flag => flag ? {js|✅|js} : {js|❌|js};

let stderrLines = status =>
  switch (status.connection, status.stderr) {
  | (Failed(_), [_, ..._] as lines) => [
      {js|Dernières lignes stderr :|js},
      ...List.map(line => "  " ++ line, lines),
    ]
  | (Failed(_), [])
  | (Starting | Ready | Stopped, _) => []
  };

let render = status =>
  String.concat(
    "\n",
    [
      {js|🔌 pi-mcpls|js},
      "mcpls : " ++ connectionText(status.connection),
      "PID : " ++ orDash(Option.map(string_of_int, status.pid)),
      "Version : "
      ++ orDash(
           Option.map(
             (server: McpProtocol.server) =>
               server.name ++ " " ++ server.version,
             status.server,
           ),
         ),
      "Uptime : "
      ++ orDash(
           Option.map(
             seconds => string_of_int(seconds) ++ " s",
             status.uptimeSeconds,
           ),
         ),
      "Tools lsp_* : " ++ string_of_int(status.tools),
      "get_diagnostics : " ++ check(status.diagnostics),
      "Timeout diagnostics : " ++ string_of_int(status.timeoutSeconds) ++ " s",
      {js|Répertoire : |js} ++ status.cwd,
      ...stderrLines(status),
    ],
  );

let serverLine = server =>
  Printf.sprintf(
    "  %s (%s) : %s, initialize %s",
    orDash(Json.string(server, "id")),
    orDash(Json.string(server, "language")),
    orDash(Json.string(server, "applicability")),
    orDash(
      Json.field(server, "initialize")
      |> Option.bind(_, Json.string(_, "outcome")),
    ),
  );

let lastLines = (count, text) => {
  let lines =
    text
    |> String.split_on_char('\n')
    |> List.filter(line => String.trim(line) != "");
  let skip = max(0, List.length(lines) - count);
  List.filteri((index, _) => index >= skip, lines);
};

let failureLines = run => [
  "  code de sortie : " ++ orDash(Option.map(string_of_int, run.exitCode)),
  ...List.map(line => "  " ++ line, lastLines(10, run.stderr)),
];

let renderRun = run => {
  let report =
    Json.parse(run.stdout)
    |> Option.bind(_, json =>
         Json.string(json, "verdict")
         |> Option.map(verdict =>
              [
                "  verdict : " ++ verdict,
                ...Option.value(Json.array(json, "servers"), ~default=[||])
                   |> Array.to_list
                   |> List.map(serverLine),
              ]
            )
       );
  String.concat(
    "\n",
    [
      {js|🧪 mcpls doctor|js},
      ...Option.value(report, ~default=failureLines(run)),
    ],
  );
};
