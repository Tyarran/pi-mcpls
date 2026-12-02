open Jest;
open Expect;

let text = text =>
  Json.object_([
    ("type", Js.Json.string("text")),
    ("text", Js.Json.string(text)),
  ]);

describe("Display.injected", () =>
  testAll(
    "finds the text appended by pi-mcpls",
    [
      ([|text("Successfully replaced")|], None),
      (
        [|text("ok"), text("Diagnostics LSP :\nL1:1 error m")|],
        Some("Diagnostics LSP :\nL1:1 error m"),
      ),
      (
        [|text("ok"), text(Injection.timedOut)|],
        Some(Injection.timedOut),
      ),
      (
        [|text(Injection.unavailable), text("ok")|],
        Some(Injection.unavailable),
      ),
      ([|text("Diagnostics LSP : not ours")|], None),
      ([||], None),
    ],
    ((content, expected)) =>
    expect(Display.injected(content)) |> toEqual(expected)
  )
);

describe("Display.lines", () => {
  test("gives each diagnostic line a tone", () =>
    expect(
      Display.lines(
        "Diagnostics LSP :\nL1:1 error [ty x] a\nL2:3 warning b\nL4:1 info c\nL5:1 hint d",
      ),
    )
    |> toEqual([
         (Display.Heading, "Diagnostics LSP :"),
         (Display.Problem, "L1:1 error [ty x] a"),
         (Display.Caution, "L2:3 warning b"),
         (Display.Detail, "L4:1 info c"),
         (Display.Detail, "L5:1 hint d"),
       ])
  );

  test("marks the timeout and error notices", () =>
    expect((
      Display.lines(Injection.timedOut),
      Display.lines(Injection.unavailable),
    ))
    |> toEqual((
         [(Display.Caution, Injection.timedOut)],
         [(Display.Caution, Injection.unavailable)],
       ))
  );
});
