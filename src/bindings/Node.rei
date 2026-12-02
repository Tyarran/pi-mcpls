type childProcess;

type readable;

type writable;

type spawnOptions = {
  cwd: string,
  stdio: array(string),
  env: Js.Dict.t(string),
};

let environment: Js.Dict.t(string);

let spawn: (string, array(string), spawnOptions) => childProcess;

let pid: childProcess => option(int);

let stdin: childProcess => writable;

let stdout: childProcess => readable;

let stderr: childProcess => readable;

let setEncoding: (readable, string) => unit;

let onData: (readable, string => unit) => unit;

let write: (writable, string) => unit;

let onWriteError: (writable, Js.Exn.t => unit) => unit;

let onClose:
  (childProcess, (Js.Null.t(int), Js.Null.t(string)) => unit) => unit;

let onError: (childProcess, Js.Exn.t => unit) => unit;

let kill: (childProcess, string) => unit;

let resolvePath: (string, string) => string;

let homedir: unit => string;
