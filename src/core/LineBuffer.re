type t = string;

let empty = "";

let withoutCarriageReturn = line => {
  let length = String.length(line);
  length > 0 && line.[length - 1] == '\r'
    ? String.sub(line, 0, length - 1) : line;
};

let isBlank = line => String.trim(line) == "";

let rec split = (parts, lines) =>
  switch (parts) {
  | [] => ("", List.rev(lines))
  | [rest] => (rest, List.rev(lines))
  | [line, ...others] => split(others, [line, ...lines])
  };

let push = (buffer, chunk) => {
  let (rest, lines) =
    split(String.split_on_char('\n', buffer ++ chunk), []);
  (
    rest,
    lines
    |> List.map(withoutCarriageReturn)
    |> List.filter(line => !isBlank(line)),
  );
};
