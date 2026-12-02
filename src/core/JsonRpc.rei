type error = {
  code: int,
  message: string,
};

type message =
  | Response(int, result(Js.Json.t, error))
  | Request(Js.Json.t, string)
  | Notification(string)
  | Invalid;

let decode: string => message;

let request: (~id: int, ~name: string, Js.Json.t) => string;

let notification: (~name: string, Js.Json.t) => string;

let reply: (Js.Json.t, Js.Json.t) => string;

let replyError: (Js.Json.t, error) => string;

let methodNotFound: string => error;
