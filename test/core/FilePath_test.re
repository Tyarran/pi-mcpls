open Jest;
open Expect;

describe("FilePath.normalize", () =>
  testAll(
    "expands the home directory and drops a leading @",
    [
      ("src/a.py", "src/a.py"),
      ("/abs/a.py", "/abs/a.py"),
      ("@src/a.py", "src/a.py"),
      ("~", "/home/me"),
      ("~/a.py", "/home/me/a.py"),
      ("@~/a.py", "/home/me/a.py"),
      ("~other/a.py", "~other/a.py"),
      ("", ""),
    ],
    ((path, expected)) =>
    expect(FilePath.normalize(~home="/home/me", path)) |> toEqual(expected)
  )
);
