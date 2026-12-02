open Jest;
open Expect;

describe("JsonRpc.decode", () => {
  test("decodes a successful response", () =>
    expect(JsonRpc.decode({|{"jsonrpc":"2.0","id":1,"result":{"a":1}}|}))
    |> toEqual(JsonRpc.Response(1, Ok(Helpers.json({|{"a":1}|}))))
  );

  test("decodes an error response", () =>
    expect(
      JsonRpc.decode(
        {|{"jsonrpc":"2.0","id":2,"error":{"code":-32051,"message":"wait"}}|},
      ),
    )
    |> toEqual(
         JsonRpc.Response(
           2,
           Error({
             code: (-32051),
             message: "wait",
           }),
         ),
       )
  );

  test("decodes a request from the server", () =>
    expect(JsonRpc.decode({|{"jsonrpc":"2.0","id":"x","method":"ping"}|}))
    |> toEqual(JsonRpc.Request(Js.Json.string("x"), "ping"))
  );

  test("decodes a notification", () =>
    expect(
      JsonRpc.decode(
        {|{"jsonrpc":"2.0","method":"notifications/message","params":{}}|},
      ),
    )
    |> toEqual(JsonRpc.Notification("notifications/message"))
  );

  testAll(
    "rejects invalid messages",
    [
      "not json",
      "[1]",
      {|{"jsonrpc":"2.0"}|},
      {|{"jsonrpc":"2.0","id":1}|},
      {|{"jsonrpc":"2.0","id":"a","result":{}}|},
      {|{"jsonrpc":"2.0","id":1,"error":{"message":"no code"}}|},
    ],
    line =>
    expect(JsonRpc.decode(line)) |> toEqual(JsonRpc.Invalid)
  );
});

describe("JsonRpc encoding", () => {
  test("encodes a request", () =>
    expect(
      Helpers.json(
        JsonRpc.request(~id=3, ~name="tools/list", Helpers.json("{}")),
      ),
    )
    |> toEqual(
         Helpers.json(
           {|{"jsonrpc":"2.0","id":3,"method":"tools/list","params":{}}|},
         ),
       )
  );

  test("encodes a notification", () =>
    expect(
      Helpers.json(
        JsonRpc.notification(
          ~name="notifications/initialized",
          Helpers.json("{}"),
        ),
      ),
    )
    |> toEqual(
         Helpers.json(
           {|{"jsonrpc":"2.0","method":"notifications/initialized","params":{}}|},
         ),
       )
  );

  test("encodes a reply", () =>
    expect(
      Helpers.json(JsonRpc.reply(Js.Json.string("x"), Helpers.json("{}"))),
    )
    |> toEqual(Helpers.json({|{"jsonrpc":"2.0","id":"x","result":{}}|}))
  );

  test("encodes a method-not-found error", () =>
    expect(
      Helpers.json(
        JsonRpc.replyError(
          Js.Json.number(4.),
          JsonRpc.methodNotFound("roots/list"),
        ),
      ),
    )
    |> toEqual(
         Helpers.json(
           {|{"jsonrpc":"2.0","id":4,"error":{"code":-32601,"message":"Method not found: roots/list"}}|},
         ),
       )
  );
});
