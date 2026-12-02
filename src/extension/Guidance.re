let handle = (event: Pi.beforeAgentStartEvent, _context) =>
  switch (State.get()) {
  | Some(session)
      when
        ToolNames.hasDiagnostics(Client.tools(session.client))
        && !
             Array.mem(
               Injection.guideline,
               Pi.promptGuidelines(event.systemPromptOptions),
             ) =>
    Pi.addPromptGuideline(event.systemPromptOptions, Injection.guideline)
  | Some(_)
  | None => ()
  };

let register = pi => Pi.onBeforeAgentStart(pi, handle);
