type session = {
  client: Client.t,
  ready: Js.Promise.t(unit),
  config: Config.t,
  cwd: string,
};

let current = ref(None);

let get = () => current^;

let set = session => current := Some(session);

let clear = () => current := None;
