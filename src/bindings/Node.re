type childProcess;

type readable;

type writable;

type spawnOptions = {
  cwd: string,
  stdio: array(string),
  env: Js.Dict.t(string),
};

[@mel.scope "process"] external environment: Js.Dict.t(string) = "env";

[@mel.module "node:child_process"]
external spawn: (string, array(string), spawnOptions) => childProcess =
  "spawn";

[@mel.get] [@mel.return undefined_to_opt]
external pid: childProcess => option(int) = "pid";

[@mel.get] external stdin: childProcess => writable = "stdin";

[@mel.get] external stdout: childProcess => readable = "stdout";

[@mel.get] external stderr: childProcess => readable = "stderr";

[@mel.send] external setEncoding: (readable, string) => unit = "setEncoding";

[@mel.send]
external onData: (readable, [@mel.as "data"] _, string => unit) => unit = "on";

[@mel.send] external writeRaw: (writable, string) => bool = "write";

let write = (stream, text) => ignore(writeRaw(stream, text));

[@mel.send]
external onWriteError:
  (writable, [@mel.as "error"] _, Js.Exn.t => unit) => unit =
  "on";

[@mel.send]
external onClose:
  (
    childProcess,
    [@mel.as "close"] _,
    (Js.Null.t(int), Js.Null.t(string)) => unit
  ) =>
  unit =
  "on";

[@mel.send]
external onError: (childProcess, [@mel.as "error"] _, Js.Exn.t => unit) => unit =
  "on";

[@mel.send] external killRaw: (childProcess, string) => bool = "kill";

let kill = (child, signalName) =>
  try(ignore(killRaw(child, signalName))) {
  | _ => ()
  };

[@mel.module "node:path"]
external resolvePath: (string, string) => string = "resolve";

[@mel.module "node:os"] external homedir: unit => string = "homedir";
