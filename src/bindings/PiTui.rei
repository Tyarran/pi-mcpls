type component;

type theme;

let container: unit => component;

let text: (string, int, int) => component;

let spacer: int => component;

let addChild: (component, component) => unit;

let foreground: (theme, string, string) => string;
