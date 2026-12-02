let field = (json, name) =>
  Js.Json.decodeObject(json) |> Option.bind(_, Js.Dict.get(_, name));

let string = (json, name) =>
  field(json, name) |> Option.bind(_, Js.Json.decodeString);

let int = (json, name) =>
  field(json, name)
  |> Option.bind(_, Js.Json.decodeNumber)
  |> Option.bind(_, number =>
       Float.is_integer(number) ? Some(int_of_float(number)) : None
     );

let bool = (json, name) =>
  field(json, name) |> Option.bind(_, Js.Json.decodeBoolean);

let array = (json, name) =>
  field(json, name) |> Option.bind(_, Js.Json.decodeArray);

let parse = text =>
  switch (Js.Json.parseExn(text)) {
  | json => Some(json)
  | exception _ => None
  };

let object_ = fields => Js.Json.object_(Js.Dict.fromList(fields));

let contains = (~part, text) => {
  let partLength = String.length(part);
  let rec from = index =>
    index
    + partLength <= String.length(text)
    && (String.sub(text, index, partLength) == part || from(index + 1));
  from(0);
};
