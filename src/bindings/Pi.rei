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

type decorateResult =
  (Js.Json.t, PiTui.component, PiTui.theme, int) => PiTui.component;

let decorateToolResults: (api, array(string), decorateResult) => unit;

let settings: api => Js.Dict.t(Js.Json.t);

let notify: (ui, string, level) => unit;

let registerTool: (api, PiTool.definition) => unit;

let registerCommand: (api, string, command) => unit;

let promptGuidelines: systemPromptOptions => array(string);

let addPromptGuideline: (systemPromptOptions, string) => unit;

let onSessionStart: (api, (Js.Json.t, context) => unit) => unit;

let onSessionShutdown:
  (api, (Js.Json.t, context) => Js.Promise.t(unit)) => unit;

let onBeforeAgentStart:
  (api, (beforeAgentStartEvent, context) => unit) => unit;

let onToolResult:
  (
    api,
    (toolResultEvent, context) =>
    Js.Promise.t(Js.Undefined.t(toolResultPatch))
  ) =>
  unit;
