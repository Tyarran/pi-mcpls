type api;

type ui;

type context = {
  cwd: string,
  ui,
  hasUI: bool,
};

type level = [
  | `info
  | `warning
  | `error
];

type command = {
  description: string,
  handler: (string, context) => Js.Promise.t(unit),
};

type toolResultEvent = {
  toolName: string,
  input: Js.Json.t,
  content: array(PiTool.content),
  structuredContent: option(Js.Json.t),
  isError: bool,
};

type toolResultPatch = {
  content: array(PiTool.content),
  structuredContent: option(Js.Json.t),
};

type systemPromptOptions;

type beforeAgentStartEvent = {systemPromptOptions};

[@mel.send] external settings: api => Js.Dict.t(Js.Json.t) = "getSettings";

[@mel.send] external notify: (ui, string, level) => unit = "notify";

[@mel.send]
external registerTool: (api, PiTool.definition) => unit = "registerTool";

[@mel.send]
external registerCommand: (api, string, command) => unit = "registerCommand";

[@mel.get]
external promptGuidelines: systemPromptOptions => array(string) =
  "promptGuidelines";

[@mel.send] external push: (array(string), string) => int = "push";

let addPromptGuideline = (options, guideline) =>
  ignore(push(promptGuidelines(options), guideline));

[@mel.send]
external onSessionStart:
  (api, [@mel.as "session_start"] _, (Js.Json.t, context) => unit) => unit =
  "on";

[@mel.send]
external onSessionShutdown:
  (
    api,
    [@mel.as "session_shutdown"] _,
    (Js.Json.t, context) => Js.Promise.t(unit)
  ) =>
  unit =
  "on";

[@mel.send]
external onBeforeAgentStart:
  (
    api,
    [@mel.as "before_agent_start"] _,
    (beforeAgentStartEvent, context) => unit
  ) =>
  unit =
  "on";

[@mel.send]
external onToolResult:
  (
    api,
    [@mel.as "tool_result"] _,
    (toolResultEvent, context) =>
    Js.Promise.t(Js.Undefined.t(toolResultPatch))
  ) =>
  unit =
  "on";
