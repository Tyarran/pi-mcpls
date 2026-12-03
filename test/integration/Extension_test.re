open Jest;
open Expect;

FakeMcpls.install(FakeMcpls.script);

let cwd = "/tmp";

let withSession = (~timeoutSeconds=2, run) => {
  let fake = FakePi.create(~timeoutSeconds, ~cwd);
  Extension.activate(FakePi.api(fake));
  FakePi.emit(fake, "session_start", Json.object_([]))
  |> Js.Promise.then_(_ => FakePi.sleep(300))
  |> Js.Promise.then_(() => run(fake))
  |> Js.Promise.then_(assertion =>
       FakePi.emit(fake, "session_shutdown", Json.object_([]))
       |> Js.Promise.then_(_ => Js.Promise.resolve(assertion))
     );
};

let edit = (fake, ~toolName=?, ~isError=?, path) =>
  FakePi.emit(
    fake,
    "tool_result",
    FakePi.editEvent(~toolName?, ~isError?, path),
  )
  |> Js.Promise.then_(result => Js.Promise.resolve(FakePi.appended(result)));

let expectAppended = (path, expected) =>
  testPromise(path, () =>
    withSession(fake =>
      edit(fake, path)
      |> Js.Promise.then_(appended =>
           Js.Promise.resolve(expect(appended) |> toEqual(expected))
         )
    )
  );

describe("mirrored tools", () => {
  testPromise("registers every mcpls tool with the lsp_ prefix", () =>
    withSession(fake =>
      Js.Promise.resolve(
        expect(FakePi.toolNames(fake))
        |> toEqual([|"lsp_get_diagnostics", "lsp_get_hover"|]),
      )
    )
  );

  testPromise("forwards calls to mcpls", () =>
    withSession(fake =>
      FakePi.execute(
        fake,
        "lsp_get_hover",
        Json.object_([("line", Js.Json.number(3.))]),
      )
      |> Js.Promise.then_(result =>
           Js.Promise.resolve(
             expect(result)
             |> toEqual(
                  Js.Json.parseExn(
                    {|{"content":[{"type":"text","text":"hover {\"line\":3}"}],"isError":false}|},
                  ),
                ),
           )
         )
    )
  );

  testPromise("fails once the session is over", () => {
    let fake = FakePi.create(~timeoutSeconds=1, ~cwd);
    Extension.activate(FakePi.api(fake));
    FakePi.emit(fake, "session_start", Json.object_([]))
    |> Js.Promise.then_(_ => FakePi.sleep(300))
    |> Js.Promise.then_(() =>
         FakePi.emit(fake, "session_shutdown", Json.object_([]))
       )
    |> Js.Promise.then_(_ =>
         FakePi.execute(fake, "lsp_get_hover", Json.object_([]))
       )
    |> Js.Promise.then_(result =>
         Js.Promise.resolve(
           expect(result)
           |> toEqual(
                Js.Json.parseExn(
                  {|{"content":[{"type":"text","text":"mcpls is not running"}],"isError":true}|},
                ),
              ),
         )
       );
  });
});

describe("diagnostics after write and edit", () => {
  expectAppended(
    "bad.py",
    [{js|Diagnostics LSP :
L2:5 error [ruff F401] unused import|js}],
  );
  expectAppended("clean.py", []);
  expectAppended("notes.md", []);
  expectAppended("starting.py", []);
  expectAppended("outside.re", []);
  expectAppended("slow.py", [Injection.timedOut]);

  testPromise("ignores other tools and failed edits", () =>
    withSession(fake =>
      edit(fake, ~toolName="bash", "bad.py")
      |> Js.Promise.then_(bash =>
           edit(fake, ~isError=true, "bad.py")
           |> Js.Promise.then_(failed =>
                Js.Promise.resolve(
                  expect((bash, failed)) |> toEqual(([], [])),
                )
              )
         )
    )
  );

  testPromise("handles write like edit", () =>
    withSession(fake =>
      edit(fake, ~toolName="write", "bad.py")
      |> Js.Promise.then_(appended =>
           Js.Promise.resolve(expect(List.length(appended)) |> toEqual(1))
         )
    )
  );

  testPromise("reports an mcpls failure without failing the edit", () => {
    FakeMcpls.setFailure(true);
    withSession(fake =>
      edit(fake, "bad.py")
      |> Js.Promise.then_(appended => {
           FakeMcpls.setFailure(false);
           Js.Promise.resolve(
             expect(appended) |> toEqual([Injection.unavailable]),
           );
         })
    );
  });
});

describe("diagnostics under the diff", () => {
  let result = texts =>
    Json.object_([
      (
        "content",
        Js.Json.array(
          Array.map(
            text =>
              Json.object_([
                ("type", Js.Json.string("text")),
                ("text", Js.Json.string(text)),
              ]),
            texts,
          ),
        ),
      ),
    ]);

  let rendered = (toolName, texts) => {
    let fake = FakePi.create(~timeoutSeconds=1, ~cwd);
    Extension.activate(FakePi.api(fake));
    FakePi.renderResult(fake, toolName, result(texts));
  };

  test("adds the appended diagnostics below the built-in result", () =>
    expect(
      rendered(
        "edit",
        [|
          "done",
          {js|Diagnostics LSP :
L2:5 error [ruff F401] unused import|js},
        |],
      ),
    )
    |> toEqual(
         Js.Json.parseExn(
           {|{"children":[{"base":true},{"lines":1},{"text":"<muted>Diagnostics LSP :\n<error>L2:5 error [ruff F401] unused import","paddingX":1,"paddingY":0}]}|},
         ),
       )
  );

  test("shows the timeout notice after write", () =>
    expect(rendered("write", [|"done", Injection.timedOut|]))
    |> toEqual(
         Json.object_([
           (
             "children",
             Js.Json.array([|
               Json.object_([("base", Js.Json.boolean(true))]),
               Json.object_([("lines", Js.Json.number(1.))]),
               Json.object_([
                 ("text", Js.Json.string("<warning>" ++ Injection.timedOut)),
                 ("paddingX", Js.Json.number(1.)),
                 ("paddingY", Js.Json.number(0.)),
               ]),
             |]),
           ),
         ]),
       )
  );

  testAll(
    "keeps the built-in result otherwise",
    [("edit", [|"done"|]), ("read", [|"done", Injection.timedOut|])],
    ((toolName, texts)) =>
    expect(rendered(toolName, texts))
    |> toEqual(Js.Json.parseExn({|{"base":true}|}))
  );
});

describe("prompt guideline", () =>
  testPromise("is added once", () =>
    withSession(fake => {
      let event =
        Js.Json.parseExn({|{"systemPromptOptions":{"promptGuidelines":[]}}|});
      FakePi.emit(fake, "before_agent_start", event)
      |> Js.Promise.then_(_ =>
           FakePi.emit(fake, "before_agent_start", event)
         )
      |> Js.Promise.then_(_ =>
           Js.Promise.resolve(
             expect(event)
             |> toEqual(
                  Json.object_([
                    (
                      "systemPromptOptions",
                      Json.object_([
                        (
                          "promptGuidelines",
                          Js.Json.array([|
                            Js.Json.string(Injection.guideline),
                          |]),
                        ),
                      ]),
                    ),
                  ]),
                ),
           )
         );
    })
  )
);

describe("/mcpls-doctor", () =>
  testPromise("shows the extension state and the mcpls doctor report", () =>
    withSession(fake =>
      FakePi.runCommand(fake, "mcpls-doctor")
      |> Js.Promise.then_(notifications => {
           let text = String.concat("\n", Array.to_list(notifications));
           Js.Promise.resolve(
             expect((
               Json.contains(~part={js|mcpls : ✅ connecté|js}, text),
               Json.contains(~part="Version : fake-mcpls 1.0.0", text),
               Json.contains(~part="Tools lsp_* : 2", text),
               Json.contains(~part="verdict : healthy", text),
             ))
             |> toEqual((true, true, true, true)),
           );
         })
    )
  )
);
