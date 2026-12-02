type content;

type result = {
  content: array(content),
  isError: bool,
};

type definition = {
  name: string,
  label: string,
  description: string,
  parameters: Js.Json.t,
  execute: (string, Js.Json.t) => Js.Promise.t(result),
};

let text: string => content;

let fromJson: Js.Json.t => content;

let success: array(content) => result;

let failure: string => result;
