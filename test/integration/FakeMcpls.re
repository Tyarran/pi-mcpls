let script = {|
const send = (message) =>
  process.stdout.write(JSON.stringify({ jsonrpc: "2.0", ...message }) + "\n");

if (process.argv.includes("doctor")) {
  process.stdout.write(JSON.stringify({
    verdict: "healthy",
    servers: [{ id: "fake", language: "python", applicability: "admitted", initialize: { outcome: "succeeded" } }],
  }));
  process.exit(0);
}

if (process.env.FAKE_MCPLS_FAIL) {
  process.stderr.write("config error\n");
  process.exit(1);
}

const diagnostic = {
  range: { start: { line: 2, character: 5 }, end: { line: 2, character: 9 } },
  severity: "error",
  code: "F401",
  source: "ruff",
  message: "unused import",
};

const published = (diagnostics) => {
  const payload = { availability: "published", diagnostics };
  return { content: [{ type: "text", text: JSON.stringify(payload) }], structuredContent: payload };
};

const attempts = {};

const diagnose = (id, file) => {
  attempts[file] = (attempts[file] || 0) + 1;
  if (file.endsWith("bad.py")) return send({ id, result: published([diagnostic]) });
  if (file.endsWith("clean.py")) return send({ id, result: published([]) });
  if (file.endsWith("slow.py")) return;
  if (file.endsWith("starting.py") && attempts[file] < 3)
    return send({ id, error: { code: -32051, message: "still initializing" } });
  if (file.endsWith("starting.py")) return send({ id, result: published([]) });
  if (file.endsWith("outside.re"))
    return send({ id, error: { code: -32602, message: `path outside workspace: ${file}` } });
  return send({ id, error: { code: -32603, message: "no LSP server configured for language: markdown" } });
};

const tools = [
  { name: "get_diagnostics", description: "Diagnostics", inputSchema: { type: "object" } },
  { name: "get_hover", description: "Hover", inputSchema: { type: "object" } },
];

let buffer = "";
process.stdin.setEncoding("utf8");
process.stdin.on("data", (chunk) => {
  buffer += chunk;
  let index;
  while ((index = buffer.indexOf("\n")) >= 0) {
    const message = JSON.parse(buffer.slice(0, index));
    buffer = buffer.slice(index + 1);
    if (message.method === "initialize")
      send({ id: message.id, result: { serverInfo: { name: "fake-mcpls", version: "1.0.0" } } });
    else if (message.method === "tools/list") {
      send({ id: "server-ping", method: "ping" });
      send({ id: message.id, result: { tools } });
    } else if (message.method === "tools/call" && message.params.name === "get_diagnostics")
      diagnose(message.id, message.params.arguments.file_path);
    else if (message.method === "tools/call")
      send({ id: message.id, result: { content: [{ type: "text", text: "hover " + JSON.stringify(message.params.arguments) }] } });
  }
});
|};

let install: string => unit = [%mel.raw
  {|function (script) {
    const fs = require("node:fs");
    const os = require("node:os");
    const path = require("node:path");
    const directory = fs.mkdtempSync(path.join(os.tmpdir(), "pi-mcpls-test-"));
    const program = path.join(directory, "fake-mcpls.cjs");
    fs.writeFileSync(program, script);
    fs.writeFileSync(
      path.join(directory, "mcpls"),
      "#!/bin/sh\nexec " + JSON.stringify(process.execPath) + " " + JSON.stringify(program) + " \"$@\"\n",
      { mode: 0o755 },
    );
    process.env.PATH = directory + path.delimiter + process.env.PATH;
  }|}
];

let setFailure: bool => unit = [%mel.raw
  {|function (failing) {
    if (failing) process.env.FAKE_MCPLS_FAIL = "1";
    else delete process.env.FAKE_MCPLS_FAIL;
  }|}
];
