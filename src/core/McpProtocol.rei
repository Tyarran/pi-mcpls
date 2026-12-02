type server = {
  name: string,
  version: string,
};

type tool = {
  name: string,
  description: string,
  inputSchema: Js.Json.t,
};

type callResult = {
  content: array(Js.Json.t),
  structuredContent: option(Js.Json.t),
  isError: bool,
};

let protocolVersion: string;

let initializeParams: (~name: string, ~version: string) => Js.Json.t;

let decodeServer: Js.Json.t => server;

let decodeTools: Js.Json.t => result(list(tool), string);

let callParams: (~name: string, Js.Json.t) => Js.Json.t;

let decodeCallResult: Js.Json.t => result(callResult, string);

let text: callResult => string;

let displayable: callResult => array(Js.Json.t);
