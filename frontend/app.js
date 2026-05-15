const COLOR_TABLE = {
  0: "#000000",
  1: "#0000aa",
  2: "#00aa00",
  3: "#00aaaa",
  4: "#aa0000",
  5: "#aa00aa",
  6: "#aa5500",
  7: "#aaaaaa",
  8: "#555555",
  9: "#5555ff",
  10: "#55ff55",
  11: "#55ffff",
  12: "#ff5555",
  13: "#ff55ff",
  14: "#ffff55",
  15: "#ffffff"
};

const outputEl = document.getElementById("output");
const promptEl = document.getElementById("prompt");
const formEl = document.getElementById("input-form");
const inputEl = document.getElementById("command-input");

const appendLine = (text) => {
  const line = document.createElement("div");
  line.textContent = text;
  outputEl.appendChild(line);
};

const appendBlock = (text) => {
  const block = document.createElement("div");
  block.textContent = text;
  outputEl.appendChild(block);
};

const applyColors = (bg, fg) => {
  const bgHex = COLOR_TABLE[bg] || COLOR_TABLE[0];
  const fgHex = COLOR_TABLE[fg] || COLOR_TABLE[15];
  document.documentElement.style.setProperty("--bg", bgHex);
  document.documentElement.style.setProperty("--fg", fgHex);
};

const main = async () => {
  const moduleFactory = window.createCmdModule;
  if (typeof moduleFactory !== "function") {
    appendBlock("Failed to load WASM runtime.");
    return;
  }

  const Module = await moduleFactory({
    locateFile: (path) => {
      if (path.endsWith(".wasm")) {
        return "./cmd_wasm.wasm";
      }
      return path;
    }
  });
  const create = Module.cwrap("cmd_shell_create", "number", []);
  const destroy = Module.cwrap("cmd_shell_destroy", null, ["number"]);
  const execute = Module.cwrap("cmd_shell_execute", "number", ["number", "string"]);
  const prompt = Module.cwrap("cmd_shell_prompt", "number", ["number"]);
  const banner = Module.cwrap("cmd_shell_banner", "number", ["number"]);
  const bgColor = Module.cwrap("cmd_shell_background_color", "number", ["number"]);
  const fgColor = Module.cwrap("cmd_shell_foreground_color", "number", ["number"]);

  const shell = create();

  const readCString = (ptr) => {
    if (!ptr) {
      return "";
    }
    return Module.UTF8ToString(ptr);
  };

  const renderPrompt = () => {
    promptEl.textContent = readCString(prompt(shell));
  };

  const syncColors = () => {
    applyColors(bgColor(shell), fgColor(shell));
  };

  appendBlock(readCString(banner(shell)).replace(/\n$/, ""));
  appendLine("");
  syncColors();
  renderPrompt();

  formEl.addEventListener("submit", (event) => {
    event.preventDefault();

    const input = inputEl.value;
    appendLine(`${readCString(prompt(shell))}${input}`);

    const outputPtr = execute(shell, input);
    const output = readCString(outputPtr);

    if (output === "__CMD_EXIT__") {
      inputEl.value = "";
      return;
    }

    if (input.trim().toLowerCase() === "cls") {
      outputEl.textContent = "";
    } else if (output) {
      appendBlock(output);
    }

    syncColors();
    renderPrompt();
    inputEl.value = "";
    window.scrollTo(0, document.body.scrollHeight);
  });

  window.addEventListener("beforeunload", () => {
    destroy(shell);
  });

  window.addEventListener("click", () => inputEl.focus());
  inputEl.focus();
};

main();
