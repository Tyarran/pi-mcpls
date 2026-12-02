type tone =
  | Heading
  | Problem
  | Caution
  | Detail;

let injected: array(Js.Json.t) => option(string);

let lines: string => list((tone, string));
