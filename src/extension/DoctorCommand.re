let timeoutMs = 60000;

let runDoctor = cwd =>
  Js.Promise.make((~resolve, ~reject as _) => {
    let stdout = ref("");
    let stderr = ref("");
    let timer = ref(None);
    let finished = ref(false);
    let finish = (exitCode, extra) =>
      if (! finished^) {
        finished := true;
        Option.iter(Js.Global.clearTimeout, timer^);
        resolve(. {
          Doctor.exitCode,
          stdout: stdout^,
          stderr: stderr^ ++ extra,
        });
      };
    switch (
      Node.spawn(
        Client.program,
        Array.append(Client.arguments, [|"doctor"|]),
        {
          cwd,
          stdio: [|"ignore", "pipe", "pipe"|],
          env: Node.environment,
        },
      )
    ) {
    | child =>
      let collect = (stream, output) => {
        Node.setEncoding(stream, "utf8");
        Node.onData(stream, chunk => output := output^ ++ chunk);
      };
      collect(Node.stdout(child), stdout);
      collect(Node.stderr(child), stderr);
      Node.onError(child, error =>
        finish(None, Option.value(Js.Exn.message(error), ~default=""))
      );
      Node.onClose(child, (code, _signal) =>
        finish(Js.Null.toOption(code), "")
      );
      timer :=
        Some(
          Js.Global.setTimeout(
            ~f=
              () => {
                Node.kill(child, "SIGKILL");
                finish(None, "mcpls doctor timed out");
              },
            timeoutMs,
          ),
        );
    | exception error => finish(None, Printexc.to_string(error))
    };
  });

let status = (pi, cwd) =>
  switch (State.get()) {
  | Some(session) =>
    Client.status(session.client, ~config=session.config, ~cwd=session.cwd)
  | None => {
      Doctor.connection: Stopped,
      pid: None,
      uptimeSeconds: None,
      server: None,
      tools: 0,
      diagnostics: false,
      timeoutSeconds:
        Config.decode(Pi.settings(pi)).diagnosticsTimeoutSeconds,
      cwd,
      stderr: [],
    }
  };

let handler = (pi, _arguments, context: Pi.context) =>
  runDoctor(context.cwd)
  |> Js.Promise.then_(run => {
       Pi.notify(
         context.ui,
         Doctor.render(status(pi, context.cwd))
         ++ "\n\n"
         ++ Doctor.renderRun(run),
         `info,
       );
       Js.Promise.resolve();
     });

let register = pi =>
  Pi.registerCommand(
    pi,
    "mcpls-doctor",
    {
      description: "Show the state of pi-mcpls and run mcpls doctor",
      handler: handler(pi),
    },
  );
