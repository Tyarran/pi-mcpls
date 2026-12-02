type error = {
  code: int,
  message: string,
};

type message =
  | Response(int, result(Js.Json.t, error))
  | Request(Js.Json.t, string)
  | Notification(string)
  | Invalid;

let decodeError = json =>
  switch (Json.int(json, "code")) {
  | Some(code) =>
    Some({
      code,
      message: Option.value(Json.string(json, "message"), ~default=""),
    })
  | None => None
  };

let response = (json, id) =>
  switch (Json.field(json, "error"), Json.field(json, "result")) {
  | (Some(error), _) =>
    switch (decodeError(error)) {
    | Some(error) => Response(id, Error(error))
    | None => Invalid
    }
  | (None, Some(result)) => Response(id, Ok(result))
  | (None, None) => Invalid
  };

let classify = json =>
  switch (Json.string(json, "method"), Json.field(json, "id")) {
  | (Some(name), Some(id)) => Request(id, name)
  | (Some(name), None) => Notification(name)
  | (None, Some(_)) =>
    switch (Json.int(json, "id")) {
    | Some(id) => response(json, id)
    | None => Invalid
    }
  | (None, None) => Invalid
  };

let decode = line =>
  switch (Json.parse(line)) {
  | Some(json) when Option.is_some(Js.Json.decodeObject(json)) =>
    classify(json)
  | Some(_)
  | None => Invalid
  };

let version = ("jsonrpc", Js.Json.string("2.0"));

let encode = fields => Js.Json.stringify(Json.object_([version, ...fields]));

let request = (~id, ~name, params) =>
  encode([
    ("id", Js.Json.number(float_of_int(id))),
    ("method", Js.Json.string(name)),
    ("params", params),
  ]);

let notification = (~name, params) =>
  encode([("method", Js.Json.string(name)), ("params", params)]);

let reply = (id, result) => encode([("id", id), ("result", result)]);

let replyError = (id, error) =>
  encode([
    ("id", id),
    (
      "error",
      Json.object_([
        ("code", Js.Json.number(float_of_int(error.code))),
        ("message", Js.Json.string(error.message)),
      ]),
    ),
  ]);

let methodNotFound = name => {
  code: (-32601),
  message: "Method not found: " ++ name,
};
