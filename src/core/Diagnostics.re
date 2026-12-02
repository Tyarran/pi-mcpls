type severity =
  | ErrorLevel
  | WarningLevel
  | InformationLevel
  | HintLevel;

type diagnostic = {
  line: int,
  character: int,
  severity,
  code: option(string),
  source: option(string),
  message: string,
};

type report =
  | Clean
  | Pending
  | Found(list(diagnostic))
  | Unreadable(string);

let severityOf = name =>
  switch (name) {
  | "error" => Some(ErrorLevel)
  | "warning" => Some(WarningLevel)
  | "information" => Some(InformationLevel)
  | "hint" => Some(HintLevel)
  | _ => None
  };

let severityName = severity =>
  switch (severity) {
  | ErrorLevel => "error"
  | WarningLevel => "warning"
  | InformationLevel => "info"
  | HintLevel => "hint"
  };

let codeOf = item =>
  switch (Json.field(item, "code")) {
  | Some(code) =>
    switch (Js.Json.classify(code)) {
    | JSONString(text) => Some(text)
    | JSONNumber(number) => Some(Js.Float.toString(number))
    | JSONFalse
    | JSONTrue
    | JSONNull
    | JSONObject(_)
    | JSONArray(_) => None
    }
  | None => None
  };

let start = item =>
  Json.field(item, "range") |> Option.bind(_, Json.field(_, "start"));

let decodeDiagnostic = item =>
  switch (
    start(item),
    Json.string(item, "severity") |> Option.bind(_, severityOf),
    Json.string(item, "message"),
  ) {
  | (Some(start), Some(severity), Some(message)) =>
    switch (Json.int(start, "line"), Json.int(start, "character")) {
    | (Some(line), Some(character)) =>
      Some({
        line,
        character,
        severity,
        code: codeOf(item),
        source: Json.string(item, "source"),
        message,
      })
    | (None, _)
    | (_, None) => None
    }
  | (None, _, _)
  | (_, None, _)
  | (_, _, None) => None
  };

let decodeAll = items => {
  let decoded = List.filter_map(decodeDiagnostic, items);
  List.length(decoded) == List.length(items) ? Some(decoded) : None;
};

let emptyReport = payload =>
  switch (Json.string(payload, "availability")) {
  | None
  | Some("published") => Clean
  | Some(_) => Pending
  };

let decodePayload = payload =>
  switch (Json.array(payload, "diagnostics")) {
  | Some([||]) => emptyReport(payload)
  | Some(items) =>
    switch (decodeAll(Array.to_list(items))) {
    | Some(diagnostics) => Found(diagnostics)
    | None => Unreadable(Js.Json.stringify(payload))
    }
  | None => Unreadable(Js.Json.stringify(payload))
  };

let decode = (result: McpProtocol.callResult) => {
  let text = McpProtocol.text(result);
  let payload =
    switch (result.structuredContent) {
    | Some(payload) => Some(payload)
    | None => Json.parse(text)
    };
  switch (payload) {
  | Some(payload) => decodePayload(payload)
  | None => Unreadable(text)
  };
};

let oneLine = text =>
  text
  |> String.split_on_char('\n')
  |> List.map(String.trim)
  |> List.filter(part => part != "")
  |> String.concat(" ");

let tag = diagnostic =>
  switch (List.filter_map(Fun.id, [diagnostic.source, diagnostic.code])) {
  | [] => ""
  | parts => "[" ++ String.concat(" ", parts) ++ "] "
  };

let formatOne = diagnostic =>
  Printf.sprintf(
    "L%d:%d %s %s%s",
    diagnostic.line,
    diagnostic.character,
    severityName(diagnostic.severity),
    tag(diagnostic),
    oneLine(diagnostic.message),
  );

let format = diagnostics =>
  String.concat("\n", List.map(formatOne, diagnostics));
