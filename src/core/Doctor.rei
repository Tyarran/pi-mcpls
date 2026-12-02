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

let render: status => string;

let renderRun: run => string;
