open Jest;
open Expect;

describe("Json", () => {
  let value =
    Helpers.json({|{"s": "x", "i": 3, "f": 1.5, "b": true, "a": [1]}|});

  test("reads typed fields", () =>
    expect((
      Json.string(value, "s"),
      Json.int(value, "i"),
      Json.int(value, "f"),
      Json.bool(value, "b"),
      Option.map(Array.length, Json.array(value, "a")),
      Json.string(value, "missing"),
    ))
    |> toEqual((Some("x"), Some(3), None, Some(true), Some(1), None))
  );

  test("parses JSON or returns None", () =>
    expect((Option.is_some(Json.parse("{}")), Json.parse("{")))
    |> toEqual((true, None))
  );

  testAll(
    "finds a part of a text",
    [
      ("abc", "b", true),
      ("abc", "abc", true),
      ("abc", "abcd", false),
      ("abc", "", true),
      ("", "a", false),
    ],
    ((text, part, expected)) =>
    expect(Json.contains(~part, text)) |> toEqual(expected)
  );
});
