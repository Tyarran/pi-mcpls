type response =
  | Answered(McpProtocol.callResult)
  | Rejected(JsonRpc.error)
  | Disconnected;

type step =
  | Retry
  | Done(option(string));

let step: response => step;

let timedOut: string;

let unavailable: string;

let guideline: string;
