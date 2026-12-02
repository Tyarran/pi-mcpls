type t = {diagnosticsTimeoutSeconds: int};

let key: string;

let default: t;

let decode: Js.Dict.t(Js.Json.t) => t;
