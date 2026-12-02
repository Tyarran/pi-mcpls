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

let protocolVersion = "2025-06-18";

let initializeParams = (~name, ~version) =>
  Json.object_([
    ("protocolVersion", Js.Json.string(protocolVersion)),
    ("capabilities", Json.object_([])),
    (
      "clientInfo",
      Json.object_([
        ("name", Js.Json.string(name)),
        ("version", Js.Json.string(version)),
      ]),
    ),
  ]);

let unknown = "unknown";

let decodeServer = result =>
  switch (Json.field(result, "serverInfo")) {
  | Some(info) => {
      name: Option.value(Json.string(info, "name"), ~default=unknown),
      version: Option.value(Json.string(info, "version"), ~default=unknown),
    }
  | None => {
      name: unknown,
      version: unknown,
    }
  };

let emptySchema = Json.object_([("type", Js.Json.string("object"))]);

let decodeTool = json =>
  Json.string(json, "name")
  |> Option.map(name =>
       {
         name,
         description:
           Option.value(Json.string(json, "description"), ~default=""),
         inputSchema:
           Option.value(
             Json.field(json, "inputSchema"),
             ~default=emptySchema,
           ),
       }
     );

let decodeTools = result =>
  switch (Json.array(result, "tools")) {
  | Some(tools) => Ok(tools |> Array.to_list |> List.filter_map(decodeTool))
  | None => Error("tools/list returned no tools array")
  };

let callParams = (~name, arguments) =>
  Json.object_([("name", Js.Json.string(name)), ("arguments", arguments)]);

let decodeCallResult = result =>
  switch (Json.array(result, "content")) {
  | Some(content) =>
    Ok({
      content,
      structuredContent: Json.field(result, "structuredContent"),
      isError: Option.value(Json.bool(result, "isError"), ~default=false),
    })
  | None => Error("tools/call returned no content array")
  };

let textOf = item =>
  switch (Json.string(item, "type")) {
  | Some("text") => Json.string(item, "text")
  | Some(_)
  | None => None
  };

let text = result =>
  result.content
  |> Array.to_list
  |> List.filter_map(textOf)
  |> String.concat("\n");

let textItem = text =>
  Json.object_([
    ("type", Js.Json.string("text")),
    ("text", Js.Json.string(text)),
  ]);

let displayableItem = item =>
  switch (Json.string(item, "type")) {
  | Some("text")
  | Some("image") => item
  | Some(_)
  | None => textItem(Js.Json.stringify(item))
  };

let displayable = result => Array.map(displayableItem, result.content);
