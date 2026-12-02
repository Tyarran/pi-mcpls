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

let decode: McpProtocol.callResult => report;

let format: list(diagnostic) => string;
