type session = {
  client: Client.t,
  ready: Js.Promise.t(unit),
  config: Config.t,
  cwd: string,
};

let get: unit => option(session);

let set: session => unit;

let clear: unit => unit;
