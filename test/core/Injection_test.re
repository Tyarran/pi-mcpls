open Jest;
open Expect;

let answered = text => Injection.Answered(Helpers.callResult(text));

let rejected = (code, message): Injection.response =>
  Rejected({
    code,
    message,
  });

describe("Injection.step", () =>
  testAll(
    "decides what to append",
    [
      (
        answered(
          {|{"content":[],"structuredContent":{"availability":"published","diagnostics":[]}}|},
        ),
        Injection.Done(None),
      ),
      (
        answered(
          {|{"content":[],"structuredContent":{"availability":"pending","diagnostics":[]}}|},
        ),
        Injection.Retry,
      ),
      (
        answered(
          {|{"content":[],"structuredContent":{"diagnostics":[{"range":{"start":{"line":1,"character":1}},"severity":"warning","source":"ruff","code":"F401","message":"unused"}]}}|},
        ),
        Injection.Done(
          Some("Diagnostics LSP :\nL1:1 warning [ruff F401] unused"),
        ),
      ),
      (
        answered({|{"content":[{"type":"text","text":"raw"}]}|}),
        Injection.Done(Some("Diagnostics LSP :\nraw")),
      ),
      (
        answered(
          {|{"content":[{"type":"text","text":"no LSP server configured for language: markdown"}],"isError":true}|},
        ),
        Injection.Done(None),
      ),
      (
        answered(
          {|{"content":[{"type":"text","text":"boom"}],"isError":true}|},
        ),
        Injection.Done(Some(Injection.unavailable)),
      ),
      (rejected(-32051, "still initializing"), Injection.Retry),
      (rejected(-32055, "not started"), Injection.Retry),
      (
        rejected(-32603, "no LSP server configured for language: plaintext"),
        Injection.Done(None),
      ),
      (
        rejected(-32602, "path outside workspace: /elsewhere/a.re"),
        Injection.Done(None),
      ),
      (
        answered(
          {|{"content":[{"type":"text","text":"path outside workspace: /elsewhere/a.re"}],"isError":true}|},
        ),
        Injection.Done(None),
      ),
      (
        rejected(-32603, "boom"),
        Injection.Done(Some(Injection.unavailable)),
      ),
      (Injection.Disconnected, Injection.Done(Some(Injection.unavailable))),
    ],
    ((response, expected)) =>
    expect(Injection.step(response)) |> toEqual(expected)
  )
);

describe("Injection messages", () =>
  test("match the agreed wording", () =>
    expect((Injection.timedOut, Injection.unavailable))
    |> toEqual((
         {js|⏳ diagnostics non disponibles (timeout)|js},
         {js|⚠️ diagnostics indisponibles (erreur mcpls)|js},
       ))
  )
);
