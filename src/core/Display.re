type tone =
  | Heading
  | Problem
  | Caution
  | Detail;

let textOf = item =>
  switch (Json.string(item, "type")) {
  | Some("text") => Json.string(item, "text")
  | Some(_)
  | None => None
  };

let injected = content =>
  content
  |> Array.to_list
  |> List.filter_map(textOf)
  |> List.filter(Injection.isInjected)
  |> List.rev
  |> (
    fun
    | [last, ..._] => Some(last)
    | [] => None
  );

let toneOf = line =>
  if (line == Injection.header) {
    Heading;
  } else if (line == Injection.timedOut || line == Injection.unavailable) {
    Caution;
  } else {
    switch (String.split_on_char(' ', line)) {
    | [_, "error", ..._] => Problem
    | [_, "warning", ..._] => Caution
    | _ => Detail
    };
  };

let lines = text =>
  text
  |> String.split_on_char('\n')
  |> List.map(line => (toneOf(line), line));
