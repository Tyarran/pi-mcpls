type t = {diagnosticsTimeoutSeconds: int};

let key = "pi-mcpls";

let default = { diagnosticsTimeoutSeconds: 30 };

let positiveInt = json =>
  switch (Js.Json.decodeNumber(json)) {
  | Some(number) when number >= 1. && Float.is_integer(number) =>
    Some(int_of_float(number))
  | Some(_)
  | None => None
  };

let decode = settings => {
  let timeout =
    Js.Dict.get(settings, key)
    |> Option.bind(_, Js.Json.decodeObject)
    |> Option.bind(_, fields =>
         Js.Dict.get(fields, "diagnosticsTimeoutSeconds")
       )
    |> Option.bind(_, positiveInt);
  {
    diagnosticsTimeoutSeconds:
      Option.value(timeout, ~default=default.diagnosticsTimeoutSeconds),
  };
};
