let editingTools = [|"write", "edit"|];

let color = (tone: Display.tone) =>
  switch (tone) {
  | Heading => "muted"
  | Problem => "error"
  | Caution => "warning"
  | Detail => "dim"
  };

let styled = (theme, text) =>
  Display.lines(text)
  |> List.map(((tone, line)) =>
       PiTui.foreground(theme, color(tone), line)
     )
  |> String.concat("\n");

let decorate = (result, inner, theme, outputPad) =>
  switch (Json.array(result, "content") |> Option.bind(_, Display.injected)) {
  | Some(text) =>
    let component = PiTui.container();
    PiTui.addChild(component, inner);
    PiTui.addChild(component, PiTui.spacer(1));
    PiTui.addChild(
      component,
      PiTui.text(styled(theme, text), outputPad, 0),
    );
    component;
  | None => inner
  };

let register = pi => Pi.decorateToolResults(pi, editingTools, decorate);
