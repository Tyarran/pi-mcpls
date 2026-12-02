let withoutAt = path =>
  String.length(path) > 0 && path.[0] == '@'
    ? String.sub(path, 1, String.length(path) - 1) : path;

let expandHome = (~home, path) =>
  switch (path) {
  | "~" => home
  | _ when String.length(path) > 1 && String.sub(path, 0, 2) == "~/" =>
    home ++ String.sub(path, 1, String.length(path) - 1)
  | _ => path
  };

let normalize = (~home, path) => expandHome(~home, withoutAt(path));
