open Jest;
open Expect;

describe("Config.decode", () => {
  testAll(
    "reads diagnosticsTimeoutSeconds",
    [
      ({|{}|}, 30),
      ({|{"pi-mcpls": {}}|}, 30),
      ({|{"pi-mcpls": {"diagnosticsTimeoutSeconds": 5}}|}, 5),
      ({|{"pi-mcpls": {"diagnosticsTimeoutSeconds": 0}}|}, 30),
      ({|{"pi-mcpls": {"diagnosticsTimeoutSeconds": 2.5}}|}, 30),
      ({|{"pi-mcpls": {"diagnosticsTimeoutSeconds": "10"}}|}, 30),
      ({|{"pi-mcpls": true}|}, 30),
    ],
    ((text, expected)) =>
    expect(Config.decode(Helpers.settings(text)).diagnosticsTimeoutSeconds)
    |> toEqual(expected)
  )
});
