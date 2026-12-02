let field: (Js.Json.t, string) => option(Js.Json.t);

let string: (Js.Json.t, string) => option(string);

let int: (Js.Json.t, string) => option(int);

let bool: (Js.Json.t, string) => option(bool);

let array: (Js.Json.t, string) => option(array(Js.Json.t));

let parse: string => option(Js.Json.t);

let object_: list((string, Js.Json.t)) => Js.Json.t;

let contains: (~part: string, string) => bool;
