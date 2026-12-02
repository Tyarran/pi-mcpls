type t;

external api: t => Pi.api = "%identity";

let create: (~timeoutSeconds: int, ~cwd: string) => t = [%mel.raw
  {|function (timeoutSeconds, cwd) {
    const fake = {
      handlers: {},
      tools: new Map(),
      commands: new Map(),
      resolvers: [],
      notifications: [],
      context: null,
      on(name, handler) { this.handlers[name] = handler; },
      registerToolRenderer(resolver) { this.resolvers.push(resolver); },
      registerTool(definition) { this.tools.set(definition.name, definition); },
      registerCommand(name, command) { this.commands.set(name, command); },
      getSettings() { return { "pi-mcpls": { diagnosticsTimeoutSeconds: timeoutSeconds } }; },
    };
    fake.context = {
      cwd,
      hasUI: true,
      ui: { notify: (message) => fake.notifications.push(message) },
    };
    return fake;
  }|}
];

let emit: (t, string, Js.Json.t) => Js.Promise.t(Js.Json.t) = [%mel.raw
  {|function (fake, name, event) {
    return Promise.resolve(fake.handlers[name](event, fake.context)).then(
      (result) => (result === undefined ? null : result),
    );
  }|}
];

let toolNames: t => array(string) = [%mel.raw
  {|function (fake) { return [...fake.tools.keys()].sort(); }|}
];

let execute: (t, string, Js.Json.t) => Js.Promise.t(Js.Json.t) = [%mel.raw
  {|function (fake, name, params) { return fake.tools.get(name).execute("call", params); }|}
];

let runCommand: (t, string) => Js.Promise.t(array(string)) = [%mel.raw
  {|function (fake, name) {
    return fake.commands.get(name).handler("", fake.context).then(() => fake.notifications);
  }|}
];

let sleep: int => Js.Promise.t(unit) = [%mel.raw
  {|function (ms) { return new Promise((resolve) => setTimeout(resolve, ms)); }|}
];

let renderResult: (t, string, Js.Json.t) => Js.Json.t = [%mel.raw
  {|function (fake, toolName, result) {
    const base = {
      renderResult: (_result, _options, _theme, context) =>
        context.lastComponent ?? { base: true },
    };
    const renderers = fake.resolvers.reduce(
      (next, resolver) => resolver(toolName, () => next) ?? next,
      base,
    );
    const theme = { fg: (color, text) => "<" + color + ">" + text };
    const component = renderers.renderResult(
      result,
      { expanded: false, isPartial: false },
      theme,
      { state: {}, outputPad: 1 },
    );
    return JSON.parse(JSON.stringify(component));
  }|}
];

let editEvent = (~toolName="edit", ~isError=false, path) =>
  Json.object_([
    ("toolName", Js.Json.string(toolName)),
    ("input", Json.object_([("path", Js.Json.string(path))])),
    (
      "content",
      Js.Json.array([|
        Json.object_([
          ("type", Js.Json.string("text")),
          ("text", Js.Json.string("done")),
        ]),
      |]),
    ),
    ("isError", Js.Json.boolean(isError)),
  ]);

let appended = result =>
  switch (Json.array(result, "content")) {
  | Some(content) =>
    content
    |> Array.to_list
    |> List.filteri((index, _) => index > 0)
    |> List.filter_map(item => Json.string(item, "text"))
  | None => []
  };
