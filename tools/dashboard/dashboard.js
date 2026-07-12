const state = {
  summary: null,
  functions: [],
  assemblyMap: null,
  selectedAddress: null,
  detail: null,
};

const $ = (selector) => document.querySelector(selector);

function escapeHtml(value) {
  return String(value)
    .replaceAll("&", "&amp;")
    .replaceAll("<", "&lt;")
    .replaceAll(">", "&gt;")
    .replaceAll('"', "&quot;")
    .replaceAll("'", "&#039;");
}

async function api(path, options) {
  try {
    const response = await fetch(path, options);
    if (!response.ok) throw new Error(`${response.status} ${response.statusText}`);
    $("#connection-status").hidden = true;
    return response.json();
  } catch (error) {
    const status = $("#connection-status");
    status.textContent = "Dashboard server is unavailable. Restart tools/progress_dashboard.py, then click Refresh index.";
    status.hidden = false;
    throw error;
  }
}

function metric(label, value, detail, percent = null) {
  const meter = percent === null
    ? ""
    : `<div class="meter"><span style="width:${Math.max(0, Math.min(100, percent))}%"></span></div>`;
  return `<article class="metric">
    <div class="metric-label">${escapeHtml(label)}</div>
    <div class="metric-value">${escapeHtml(value)}</div>
    <div class="metric-detail" title="${escapeHtml(detail)}">${escapeHtml(detail)}</div>
    ${meter}
  </article>`;
}

function renderSummary(summary) {
  state.summary = summary;
  const git = summary.git;
  $("#build-meta").innerHTML = [
    `<span class="mono">${escapeHtml(summary.binary.name)}</span>`,
    `<span class="mono">${escapeHtml(summary.binary.sha256.slice(0, 12))}</span>`,
    `<span>${escapeHtml(git.branch)}@${escapeHtml(git.commit_short)}</span>`,
    git.dirty ? `<span class="danger-text">DIRTY (${git.dirty_paths.length} paths)</span>` : `<span>clean</span>`,
  ].join(" · ");

  const m = summary.metrics;
  $("#metrics").innerHTML = [
    metric("Original listing", "100%", `${summary.binary.load_image_bytes.toLocaleString()} load-image bytes`, 100),
    metric("Game candidates", m.game_functions, "heuristic function census"),
    metric("Semantic symbols", `${m.semantic_symbols_percent}%`, `${m.semantic_symbols}/${m.game_functions} ledger rows`, m.semantic_symbols_percent),
    metric("Cited in Rust", `${m.citation_ported_percent}%`, `${m.citation_ported}/${m.game_functions}; citation proxy`, m.citation_ported_percent),
    metric("Dynamically reached", `${m.coverage_hit_percent}%`, `${m.coverage_hit_functions}/${m.game_functions} candidate functions`, m.coverage_hit_percent),
    metric("Citation gaps", m.citation_gaps, `${m.coverage_block_entries} covered block entries`),
  ].join("");
  $("#warnings").textContent = `Metric caveats: ${summary.warnings.join("  •  ")}`;
}

function setActiveView(view) {
  const mapActive = view === "map";
  $("#map-view").hidden = !mapActive;
  $("#explorer-view").hidden = mapActive;
  $("#map-tab").classList.toggle("active", mapActive);
  $("#explorer-tab").classList.toggle("active", !mapActive);
  if (mapActive) history.replaceState(null, "", "#map");
}

function sectionTitle(section) {
  return `${section.name} · 0x${section.start.toString(16).padStart(5, "0")}–0x${section.end.toString(16).padStart(5, "0")} · ${section.size}B`;
}

function inspectMapSection(section) {
  const detail = $("#map-section-detail");
  const canOpen = section.function_address !== null;
  detail.innerHTML = `
    <div class="map-section-name">${escapeHtml(section.name)}</div>
    <dl class="map-section-grid">
      <dt>Range</dt><dd class="mono">0x${section.start.toString(16).padStart(5, "0")}–0x${section.end.toString(16).padStart(5, "0")}</dd>
      <dt>Bytes</dt><dd>${section.size.toLocaleString()}</dd>
      <dt>Class</dt><dd>${escapeHtml(section.class)}</dd>
      <dt>Status</dt><dd>${escapeHtml(section.status)}</dd>
      <dt>Module</dt><dd>${escapeHtml(section.module)}</dd>
      <dt>Coverage</dt><dd>${section.coverage_hit ? "captured execution" : "no captured execution"}</dd>
      <dt>Rust link</dt><dd>${section.rust_mapping_claim ? "claimed by ledger/citation" : "none recorded"}</dd>
    </dl>
    ${canOpen ? `<button id="map-open-section" class="map-open-button" type="button">Open ASM ↔ Rust comparison</button>` : `<p class="warning-text">This span has no function-level Rust mapping yet.</p>`}`;
  if (canOpen) {
    $("#map-open-section").addEventListener("click", () => selectFunction(section.function_address));
  }
}

function renderAssemblyMap(assemblyMap) {
  state.assemblyMap = assemblyMap;
  $("#map-total").textContent = `${assemblyMap.size.toLocaleString()} bytes · ${assemblyMap.sections.length} sections`;
  const rowBytes = assemblyMap.row_bytes;
  const rows = [];
  for (let rowStart = 0; rowStart < assemblyMap.end; rowStart += rowBytes) {
    const rowEnd = Math.min(rowStart + rowBytes, assemblyMap.end);
    const fragments = [];
    for (let index = 0; index < assemblyMap.sections.length; index += 1) {
      const section = assemblyMap.sections[index];
      const start = Math.max(section.start, rowStart);
      const end = Math.min(section.end, rowEnd);
      if (start >= end) continue;
      const left = ((start - rowStart) / rowBytes) * 100;
      const width = ((end - start) / rowBytes) * 100;
      fragments.push(`<button type="button"
        class="map-block ${escapeHtml(section.kind)} ${section.coverage_hit ? "covered" : ""}"
        style="left:${left}%;width:${width}%"
        data-section="${index}"
        title="${escapeHtml(sectionTitle(section))}"></button>`);
    }
    const unused = rowEnd - rowStart < rowBytes
      ? `<span class="map-unused" style="left:${((rowEnd - rowStart) / rowBytes) * 100}%;right:0"></span>`
      : "";
    rows.push(`<div class="map-row">
      <span class="map-row-label">${rowStart.toString(16).padStart(5, "0")}</span>
      <div class="map-track">${fragments.join("")}${unused}</div>
    </div>`);
  }
  $("#assembly-map").innerHTML = rows.join("");
  document.querySelectorAll(".map-block").forEach((block) => {
    const section = assemblyMap.sections[Number(block.dataset.section)];
    block.addEventListener("mouseenter", () => inspectMapSection(section));
    block.addEventListener("focus", () => inspectMapSection(section));
    block.addEventListener("click", () => {
      inspectMapSection(section);
      if (section.function_address !== null) selectFunction(section.function_address);
    });
  });
  inspectMapSection(assemblyMap.sections.find((section) => section.function_address === 0x3506d) || assemblyMap.sections[0]);
}

function statusClass(fn) {
  if (fn.coverage_hit && fn.port_depth === "full") return "green";
  if (fn.citation_status === "gap") return "red";
  if (fn.citation_ported) return "purple";
  return "yellow";
}

function renderFunctionList() {
  $("#function-count").textContent = `${state.functions.length} functions shown`;
  $("#function-list").innerHTML = state.functions.map((fn) => `
    <button class="function-row ${fn.address === state.selectedAddress ? "selected" : ""}"
            type="button" data-address="${fn.address}">
      <span class="coverage-mark ${fn.coverage_hit ? "hit" : ""}" title="${fn.coverage_hit ? "Executed by captured coverage" : "No captured execution"}"></span>
      <span class="mono">${escapeHtml(fn.flat_hex)}</span>
      <span class="function-name">
        <strong>${escapeHtml(fn.semantic_name)}</strong>
        <span>${escapeHtml(fn.module)} · ${escapeHtml(fn.citation_status)} · ${fn.size}B</span>
      </span>
    </button>`).join("");

  document.querySelectorAll(".function-row").forEach((row) => {
    row.addEventListener("click", () => selectFunction(Number(row.dataset.address)));
  });
}

async function loadFunctions() {
  const params = new URLSearchParams();
  const q = $("#search").value.trim();
  const status = $("#status-filter").value;
  const coverage = $("#coverage-filter").value;
  if (q) params.set("q", q);
  if (status) params.set("status", status);
  if (coverage) params.set("coverage", coverage);
  try {
    state.functions = await api(`/api/functions?${params}`);
  } catch (error) {
    console.error(error);
    return;
  }
  renderFunctionList();
}

function splitInstruction(instruction) {
  const match = instruction.match(/^(\S+)(?:\s+(.*))?$/);
  return match ? [match[1], match[2] || ""] : [instruction, ""];
}

function renderAsm(detail) {
  $("#asm-caption").textContent = `${detail.assembly_instruction_count} decoded rows · ${detail.covered_block_entries} executed block entries`;
  $("#asm-source").innerHTML = detail.assembly.map((line) => {
    const [mnemonic, operand] = splitInstruction(line.instruction);
    const operandHtml = line.target_known
      ? `<span class="target-link" data-target="${line.target}">${escapeHtml(operand)}</span>`
      : `<span class="operand">${escapeHtml(operand)}</span>`;
    return `<div class="asm-line ${line.covered ? "covered" : ""}">
      <span class="gutter" title="${line.covered ? "Executed block entry" : "No block-entry hit"}"></span>
      <span class="asm-address">${escapeHtml(line.address_hex)}</span>
      <span class="asm-bytes">${escapeHtml(line.bytes)}</span>
      <span><span class="mnemonic">${escapeHtml(mnemonic)}</span>${operand ? " " : ""}${operandHtml}</span>
    </div>`;
  }).join("");
  document.querySelectorAll(".target-link").forEach((link) => {
    link.addEventListener("click", () => selectFunction(Number(link.dataset.target)));
  });
}

const rustKeywords = new Set([
  "as", "async", "await", "break", "const", "continue", "crate", "else", "enum",
  "extern", "false", "fn", "for", "if", "impl", "in", "let", "loop", "match",
  "mod", "move", "mut", "pub", "ref", "return", "self", "Self", "static", "struct",
  "super", "trait", "true", "type", "unsafe", "use", "where", "while",
]);

function highlightRustLine(line) {
  const commentAt = line.indexOf("//");
  const code = commentAt >= 0 ? line.slice(0, commentAt) : line;
  const comment = commentAt >= 0 ? line.slice(commentAt) : "";
  const tokens = code.split(/(\b[A-Za-z_][A-Za-z0-9_]*\b|\b0x[0-9A-Fa-f_]+\b|\b\d[\d_]*\b|"(?:[^"\\]|\\.)*")/g);
  const rendered = tokens.map((token) => {
    if (rustKeywords.has(token)) return `<span class="rust-keyword">${escapeHtml(token)}</span>`;
    if (/^"/.test(token)) return `<span class="rust-string">${escapeHtml(token)}</span>`;
    if (/^(?:0x[0-9A-Fa-f_]+|\d[\d_]*)$/.test(token)) return `<span class="rust-number">${escapeHtml(token)}</span>`;
    return escapeHtml(token);
  }).join("");
  return rendered + (comment ? `<span class="rust-comment">${escapeHtml(comment)}</span>` : "");
}

function renderMapping(index) {
  const mappings = state.detail.source_mappings;
  const mapping = mappings[index];
  if (!mapping) {
    $("#rust-source").textContent = "No Rust symbol mapping was found.\n\nThis is not proof that the behavior is absent; the current mapper uses semantic names and address citations.";
    $("#rust-git").textContent = "No source mapping";
    return;
  }
  $("#rust-source").innerHTML = mapping.source.split("\n").map(highlightRustLine).join("\n");
  const git = mapping.git;
  $("#rust-git").innerHTML = [
    `<span class="mono">${escapeHtml(mapping.path)}:${mapping.line}</span>`,
    `<span>${escapeHtml(mapping.symbol)}</span>`,
    git.commit_short ? `<span>${escapeHtml(git.commit_short)} ${escapeHtml(git.subject)}</span>` : "",
    git.dirty ? `<span class="danger-text">modified</span>` : "",
  ].filter(Boolean).join(" · ");
}

function renderMappings(detail) {
  const select = $("#mapping-select");
  if (!detail.source_mappings.length) {
    select.innerHTML = `<option>No mapping found</option>`;
    select.disabled = true;
  } else {
    select.disabled = false;
    select.innerHTML = detail.source_mappings.map((mapping, index) =>
      `<option value="${index}">${escapeHtml(mapping.path)}:${mapping.line} — ${escapeHtml(mapping.symbol)}</option>`
    ).join("");
  }
  select.onchange = () => renderMapping(Number(select.value));
  renderMapping(0);
}

function graphLabel(node) {
  const full = `${node.flat_hex} ${node.semantic_name}`;
  return full.length > 35 ? `${full.slice(0, 32)}…` : full;
}

function graphNodeSvg(node, x, y, nodeClass = "") {
  const subtitle = `${node.module} · ${node.site_count || 0} site${node.site_count === 1 ? "" : "s"}`;
  return `<g class="graph-node ${node.coverage_hit ? "covered" : ""} ${nodeClass}"
             data-address="${node.address}" tabindex="0" role="button"
             aria-label="Open ${escapeHtml(node.semantic_name)}">
    <rect x="${x}" y="${y}" width="250" height="38"></rect>
    <text x="${x + 9}" y="${y + 15}">${escapeHtml(graphLabel(node))}</text>
    <text class="graph-subtitle" x="${x + 9}" y="${y + 30}">${escapeHtml(subtitle)}</text>
  </g>`;
}

function renderCallGraph(detail) {
  const graph = detail.call_graph;
  const maxNodes = 18;
  const callers = graph.callers.slice(0, maxNodes);
  const callees = graph.callees.slice(0, maxNodes);
  const rows = Math.max(callers.length, callees.length, 1);
  const height = Math.max(180, rows * 47 + 48);
  const centerY = Math.round(height / 2 - 19);
  const leftX = 20;
  const centerX = 375;
  const rightX = 730;
  const positions = (nodes) => nodes.map((node, index) => ({
    node,
    y: 32 + index * ((height - 76) / Math.max(1, nodes.length - 1)),
  }));
  const callerPositions = positions(callers);
  const calleePositions = positions(callees);
  const edges = [
    ...callerPositions.map(({ y }) => `<path class="graph-edge" d="M ${leftX + 250} ${y + 19} C 320 ${y + 19}, 330 ${centerY + 19}, ${centerX} ${centerY + 19}"></path>`),
    ...calleePositions.map(({ y }) => `<path class="graph-edge" d="M ${centerX + 250} ${centerY + 19} C 670 ${centerY + 19}, 680 ${y + 19}, ${rightX} ${y + 19}"></path>`),
  ].join("");
  $("#call-graph").innerHTML = `<svg viewBox="0 0 1000 ${height}" aria-label="Static call graph">
    <text class="graph-column-label" x="${leftX}" y="14">Callers</text>
    <text class="graph-column-label" x="${centerX}" y="14">Selected</text>
    <text class="graph-column-label" x="${rightX}" y="14">Callees</text>
    ${edges}
    ${callerPositions.map(({ node, y }) => graphNodeSvg(node, leftX, y)).join("")}
    ${graphNodeSvg(graph.root, centerX, centerY, "root")}
    ${calleePositions.map(({ node, y }) => graphNodeSvg(node, rightX, y)).join("")}
  </svg>`;
  $("#call-graph-counts").textContent = `${graph.callers.length} callers · ${graph.callees.length} callees`;
  const truncated = [];
  if (graph.callers.length > maxNodes) truncated.push(`${graph.callers.length - maxNodes} more callers`);
  if (graph.callees.length > maxNodes) truncated.push(`${graph.callees.length - maxNodes} more callees`);
  const unresolved = [
    graph.unresolved_direct_targets.length ? `${graph.unresolved_direct_targets.length} unresolved direct target(s): ${graph.unresolved_direct_targets.join(", ")}` : "No unresolved direct targets",
    `${graph.indirect_call_sites} indirect call site(s)`,
    ...truncated,
    "Boundaries and edges are heuristic static-analysis evidence.",
  ];
  $("#call-graph-unresolved").innerHTML = unresolved.map((text) => `<span>${escapeHtml(text)}</span>`).join("");
  document.querySelectorAll(".graph-node:not(.root)").forEach((node) => {
    const open = () => selectFunction(Number(node.dataset.address));
    node.addEventListener("click", open);
    node.addEventListener("keydown", (event) => {
      if (event.key === "Enter" || event.key === " ") open();
    });
  });
}

function badge(label, color) {
  return `<span class="badge ${color}">${escapeHtml(label)}</span>`;
}

function renderDetail(detail) {
  state.detail = detail;
  $("#empty-detail").hidden = true;
  $("#detail").hidden = false;
  $("#function-title").textContent = detail.semantic_name;
  $("#function-address").textContent = `${detail.seg_off} · ${detail.flat_hex}–${detail.end_hex} · ${detail.size} bytes`;
  $("#function-badges").innerHTML = [
    badge(detail.citation_status, statusClass(detail)),
    detail.port_depth ? badge(`depth: ${detail.port_depth}`, detail.port_depth === "full" ? "purple" : "yellow") : "",
    badge(detail.coverage_hit ? "executed" : "dark", detail.coverage_hit ? "green" : "yellow"),
    detail.source_mappings.length ? badge(`${detail.source_mappings.length} Rust mapping${detail.source_mappings.length === 1 ? "" : "s"}`, "purple") : badge("unmapped", "red"),
  ].join("");
  $("#function-summary").innerHTML = [
    `<span><strong>Module:</strong> ${escapeHtml(detail.module)}</span>`,
    `<span><strong>Call sites:</strong> ${detail.in_degree}</span>`,
    `<span><strong>Scenarios:</strong> ${detail.coverage_scenarios.length}</span>`,
    `<span><strong>Ledger:</strong> ${escapeHtml(detail.port_status || "unmapped")}</span>`,
    detail.notes ? `<span><strong>Notes:</strong> ${escapeHtml(detail.notes)}</span>` : "",
  ].join("");
  renderAsm(detail);
  renderMappings(detail);
  renderCallGraph(detail);

  $("#coverage-scenarios").innerHTML = detail.coverage_scenarios.length
    ? `<div class="chip-list">${detail.coverage_scenarios.map((name) => `<span class="chip">${escapeHtml(name)}</span>`).join("")}</div>`
    : `<span class="warning-text">No captured coverage scenario entered this candidate function.</span>`;

  const citations = detail.source_citations.map((citation) =>
    `<div class="evidence-row"><span class="mono">${escapeHtml(citation.path)}:${citation.line}</span><br><span class="muted">${escapeHtml(citation.text)}</span></div>`
  ).join("");
  $("#evidence").innerHTML = `
    <div class="evidence-row"><strong>Census class:</strong> ${escapeHtml(detail.class)} <span class="warning-text">(heuristic)</span></div>
    <div class="evidence-row"><strong>Citation flags:</strong> Rust=${detail.citation_ported}, docs=${detail.citation_documented}, oracle=${detail.citation_oracle}</div>
    ${citations || '<div class="muted">No exact Rust address citations found.</div>'}`;
}

async function selectFunction(address) {
  state.selectedAddress = address;
  renderFunctionList();
  try {
    state.detail = await api(`/api/functions/${address}`);
  } catch (error) {
    console.error(error);
    return;
  }
  renderDetail(state.detail);
  setActiveView("explorer");
  history.replaceState(null, "", `#${state.detail.flat_hex}`);
}

async function refresh() {
  $("#refresh").disabled = true;
  try {
    renderSummary(await api("/api/refresh", { method: "POST" }));
    renderAssemblyMap(await api("/api/map"));
    await loadFunctions();
    if (state.selectedAddress) await selectFunction(state.selectedAddress);
  } catch (error) {
    console.error(error);
  } finally {
    $("#refresh").disabled = false;
  }
}

async function initialise() {
  renderSummary(await api("/api/summary"));
  renderAssemblyMap(await api("/api/map"));
  await loadFunctions();

  let initial = null;
  if (/^#0x[0-9a-f]+$/i.test(location.hash)) initial = Number.parseInt(location.hash.slice(1), 16);
  if (initial) await selectFunction(initial);
  else setActiveView("map");
}

let searchTimer = null;
$("#search").addEventListener("input", () => {
  clearTimeout(searchTimer);
  searchTimer = setTimeout(loadFunctions, 160);
});
$("#status-filter").addEventListener("change", loadFunctions);
$("#coverage-filter").addEventListener("change", loadFunctions);
$("#refresh").addEventListener("click", refresh);
$("#map-tab").addEventListener("click", () => setActiveView("map"));
$("#explorer-tab").addEventListener("click", () => setActiveView("explorer"));

initialise().catch((error) => {
  console.error(error);
  $("#empty-detail").textContent = `Dashboard failed to load: ${error.message}`;
});
