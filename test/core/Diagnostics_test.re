open Jest;
open Expect;

let structured = payload =>
  Helpers.callResult(
    {|{"content":[{"type":"text","text":"ignored"}],"structuredContent":|}
    ++ payload
    ++ "}",
  );

let diagnostic = {|{"range":{"start":{"line":4,"character":10},"end":{"line":4,"character":15}},"severity":"error","code":"invalid-assignment","source":"ty","message":"Object of type\n  str"}|};

describe("Diagnostics.decode", () => {
  test("decodes structured diagnostics", () =>
    expect(
      Diagnostics.decode(
        structured(
          {|{"availability":"published","diagnostics":[|} ++ diagnostic ++ "]}",
        ),
      ),
    )
    |> toEqual(
         Diagnostics.Found([
           {
             line: 4,
             character: 10,
             severity: ErrorLevel,
             code: Some("invalid-assignment"),
             source: Some("ty"),
             message: "Object of type\n  str",
           },
         ]),
       )
  );

  test("falls back to the JSON text content", () =>
    expect(
      Diagnostics.decode(
        Helpers.callResult(
          {|{"content":[{"type":"text","text":"{\"diagnostics\":[{\"range\":{\"start\":{\"line\":1,\"character\":2}},\"severity\":\"hint\",\"code\":42,\"message\":\"m\"}]}"}]}|},
        ),
      ),
    )
    |> toEqual(
         Diagnostics.Found([
           {
             line: 1,
             character: 2,
             severity: HintLevel,
             code: Some("42"),
             source: None,
             message: "m",
           },
         ]),
       )
  );

  testAll(
    "reads an empty list according to availability",
    [
      ({|{"availability":"published","diagnostics":[]}|}, Diagnostics.Clean),
      ({|{"diagnostics":[]}|}, Diagnostics.Clean),
      ({|{"availability":"pending","diagnostics":[]}|}, Diagnostics.Pending),
      ({|{"availability":"evicted","diagnostics":[]}|}, Diagnostics.Pending),
    ],
    ((payload, expected)) =>
    expect(Diagnostics.decode(structured(payload))) |> toEqual(expected)
  );

  test("keeps the raw payload when a field is missing", () =>
    expect(
      Diagnostics.decode(
        structured({|{"diagnostics":[{"severity":"error","message":"m"}]}|}),
      ),
    )
    |> toEqual(
         Diagnostics.Unreadable(
           {|{"diagnostics":[{"severity":"error","message":"m"}]}|},
         ),
       )
  );

  test("keeps the raw payload for an unknown severity", () =>
    expect(
      Diagnostics.decode(
        structured(
          {|{"diagnostics":[{"range":{"start":{"line":1,"character":1}},"severity":"fatal","message":"m"}]}|},
        ),
      ),
    )
    |> toEqual(
         Diagnostics.Unreadable(
           {|{"diagnostics":[{"range":{"start":{"line":1,"character":1}},"severity":"fatal","message":"m"}]}|},
         ),
       )
  );

  test("keeps the text when it is not JSON", () =>
    expect(
      Diagnostics.decode(
        Helpers.callResult({|{"content":[{"type":"text","text":"oops"}]}|}),
      ),
    )
    |> toEqual(Diagnostics.Unreadable("oops"))
  );
});

describe("Diagnostics.format", () =>
  test("formats one compact line per diagnostic", () =>
    expect(
      Diagnostics.format([
        {
          line: 4,
          character: 10,
          severity: ErrorLevel,
          code: Some("F401"),
          source: Some("ruff"),
          message: "'os' imported\n  but unused",
        },
        {
          line: 1,
          character: 1,
          severity: InformationLevel,
          code: None,
          source: Some("ty"),
          message: "m",
        },
        {
          line: 2,
          character: 3,
          severity: WarningLevel,
          code: None,
          source: None,
          message: "w",
        },
      ]),
    )
    |> toEqual(
         "L4:10 error [ruff F401] 'os' imported but unused\nL1:1 info [ty] m\nL2:3 warning w",
       )
  )
);
