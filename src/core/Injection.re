type response =
  | Answered(McpProtocol.callResult)
  | Rejected(JsonRpc.error)
  | Disconnected;

type step =
  | Retry
  | Done(option(string));

let timedOut = {js|⏳ diagnostics non disponibles (timeout)|js};

let unavailable = {js|⚠️ diagnostics indisponibles (erreur mcpls)|js};

let guideline = "LSP diagnostics of the file changed by write or edit are appended to its result automatically; call lsp_get_diagnostics only for other files.";

let header = "Diagnostics LSP :";

let withHeader = body => header ++ "\n" ++ body;

let isInjected = text =>
  text == timedOut
  || text == unavailable
  || String.starts_with(~prefix=header ++ "\n", text);

let retryableCodes = [(-32051), (-32055)];

let notCoveredMarkers = [
  "no LSP server configured for language",
  "path outside workspace",
];

let notCovered = message =>
  List.exists(part => Json.contains(~part, message), notCoveredMarkers);

let fromReport = report =>
  switch (report) {
  | Diagnostics.Clean => Done(None)
  | Pending => Retry
  | Found(diagnostics) =>
    Done(Some(withHeader(Diagnostics.format(diagnostics))))
  | Unreadable(raw) => Done(Some(withHeader(raw)))
  };

let step = response =>
  switch (response) {
  | Answered(result) when result.isError =>
    notCovered(McpProtocol.text(result))
      ? Done(None) : Done(Some(unavailable))
  | Answered(result) => fromReport(Diagnostics.decode(result))
  | Rejected(error) when List.mem(error.code, retryableCodes) => Retry
  | Rejected(error) when notCovered(error.message) => Done(None)
  | Rejected(_)
  | Disconnected => Done(Some(unavailable))
  };
