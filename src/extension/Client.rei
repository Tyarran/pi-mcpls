type t;

type outcome =
  | Replied(result(Js.Json.t, JsonRpc.error))
  | Disconnected
  | TimedOut;

let program: string;

let arguments: array(string);

let start: (~cwd: string) => t;

let initialize: (t, ~version: string) => Js.Promise.t(unit);

let request:
  (t, ~timeoutMs: int=?, string, Js.Json.t) => Js.Promise.t(outcome);

let stop: t => unit;

let tools: t => list(McpProtocol.tool);

let isReady: t => bool;

let status: (t, ~config: Config.t, ~cwd: string) => Doctor.status;
