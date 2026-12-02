let json = Js.Json.parseExn;

let settings = text =>
  switch (Js.Json.decodeObject(json(text))) {
  | Some(fields) => fields
  | None => failwith("expected a JSON object")
  };

let callResult = text =>
  switch (McpProtocol.decodeCallResult(json(text))) {
  | Ok(result) => result
  | Error(message) => failwith(message)
  };
