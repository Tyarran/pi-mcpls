let version = "0.1.0";

let stop = () => {
  Option.iter(
    (session: State.session) => Client.stop(session.client),
    State.get(),
  );
  State.clear();
};

let start = (pi, context: Pi.context) => {
  stop();
  let client = Client.start(~cwd=context.cwd);
  let ready =
    Client.initialize(client, ~version)
    |> Js.Promise.then_(() => {
         Mirror.register(pi, Client.tools(client));
         Js.Promise.resolve();
       });
  State.set({
    client,
    ready,
    config: Config.decode(Pi.settings(pi)),
    cwd: context.cwd,
  });
};

let activate = pi => {
  Pi.onSessionStart(pi, (_event, context) => start(pi, context));
  Pi.onSessionShutdown(
    pi,
    (_event, _context) => {
      stop();
      Js.Promise.resolve();
    },
  );
  DiagnosticsHook.register(pi);
  DiagnosticsView.register(pi);
  Guidance.register(pi);
  DoctorCommand.register(pi);
};
