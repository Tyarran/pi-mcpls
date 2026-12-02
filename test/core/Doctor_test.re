open Jest;
open Expect;

let status: Doctor.status = {
  connection: Ready,
  pid: Some(42),
  uptimeSeconds: Some(7),
  server:
    Some({
      name: "mcpls",
      version: "0.11.0",
    }),
  tools: 31,
  diagnostics: true,
  timeoutSeconds: 30,
  cwd: "/work",
  stderr: ["old line"],
};

let lines = String.concat("\n");

describe("Doctor.render", () => {
  test("renders a connected extension", () =>
    expect(Doctor.render(status))
    |> toEqual(
         lines([
           {js|🔌 pi-mcpls|js},
           {js|mcpls : ✅ connecté|js},
           "PID : 42",
           "Version : mcpls 0.11.0",
           "Uptime : 7 s",
           "Tools lsp_* : 31",
           {js|get_diagnostics : ✅|js},
           "Timeout diagnostics : 30 s",
           {js|Répertoire : /work|js},
         ]),
       )
  );

  test("renders a failure with the last stderr lines", () =>
    expect(
      Doctor.render({
        ...status,
        connection: Failed("spawn mcpls ENOENT"),
        pid: None,
        uptimeSeconds: None,
        server: None,
        tools: 0,
        diagnostics: false,
      }),
    )
    |> toEqual(
         lines([
           {js|🔌 pi-mcpls|js},
           {js|mcpls : ❌ spawn mcpls ENOENT|js},
           "PID : -",
           "Version : -",
           "Uptime : -",
           "Tools lsp_* : 0",
           {js|get_diagnostics : ❌|js},
           "Timeout diagnostics : 30 s",
           {js|Répertoire : /work|js},
           {js|Dernières lignes stderr :|js},
           "  old line",
         ]),
       )
  );
});

describe("Doctor.renderRun", () => {
  test("summarizes the JSON report", () =>
    expect(
      Doctor.renderRun({
        exitCode: Some(0),
        stdout: {|{"verdict":"healthy","servers":[{"id":"ty","language":"python","applicability":"admitted","initialize":{"outcome":"succeeded"}}]}|},
        stderr: "logs",
      }),
    )
    |> toEqual(
         lines([
           {js|🧪 mcpls doctor|js},
           "  verdict : healthy",
           "  ty (python) : admitted, initialize succeeded",
         ]),
       )
  );

  test("shows the exit code and the end of stderr on failure", () =>
    expect(
      Doctor.renderRun({
        exitCode: Some(1),
        stdout: "",
        stderr: "a\n\nb\n",
      }),
    )
    |> toEqual(
         lines([
           {js|🧪 mcpls doctor|js},
           "  code de sortie : 1",
           "  a",
           "  b",
         ]),
       )
  );
});
