type component;

type theme;

[@mel.module "@earendil-works/pi-tui"] [@mel.new]
external container: unit => component = "Container";

[@mel.module "@earendil-works/pi-tui"] [@mel.new]
external text: (string, int, int) => component = "Text";

[@mel.module "@earendil-works/pi-tui"] [@mel.new]
external spacer: int => component = "Spacer";

[@mel.send] external addChild: (component, component) => unit = "addChild";

[@mel.send] external foreground: (theme, string, string) => string = "fg";
