open Jest;
open Expect;

let pushAll = chunks =>
  List.fold_left(
    ((buffer, lines), chunk) => {
      let (buffer, more) = LineBuffer.push(buffer, chunk);
      (buffer, lines @ more);
    },
    (LineBuffer.empty, []),
    chunks,
  )
  |> snd;

describe("LineBuffer.push", () => {
  testAll(
    "splits chunks into complete lines",
    [
      (["a\n"], ["a"]),
      (["a\nb\n"], ["a", "b"]),
      (["a", "b\n"], ["ab"]),
      (["a\nb"], ["a"]),
      (["a\nb", "c\n"], ["a", "bc"]),
      (["a\r\n"], ["a"]),
      (["\n  \na\n"], ["a"]),
      ([], []),
    ],
    ((chunks, expected)) =>
    expect(pushAll(chunks)) |> toEqual(expected)
  )
});
