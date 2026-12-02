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

type textContent = {
  [@mel.as "type"]
  kind: string,
  text: string,
};

external fromText: textContent => content = "%identity";

external fromJson: Js.Json.t => content = "%identity";

let text = text =>
  fromText({
    kind: "text",
    text,
  });

let success = content => {
  content,
  isError: false,
};

let failure = message => {
  content: [|text(message)|],
  isError: true,
};
