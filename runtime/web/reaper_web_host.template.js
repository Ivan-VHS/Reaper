/* Reaper browser host bridge template. Generated application code never supplies JavaScript. */
(function (global) {
  "use strict";

  const PLAN_SCHEMA = "reaper.web.render-plan.v1";
  const EVENT_NAMES = Object.freeze({
    click: "click", input: "input", change: "change", submit: "submit",
    focus: "focus", blur: "blur", key_down: "keydown", key_up: "keyup",
    pointer_down: "pointerdown", pointer_up: "pointerup"
  });
  const TAGS = Object.freeze({
    screen: "section", stack: "div", row: "div", grid: "div",
    text: "span", heading: "h2", button: "button", input: "input",
    form: "form", image: "img", link: "a", list: "ul",
    list_item: "li", canvas: "canvas", component: "div", slot: "div",
    divider: "hr", modal: "dialog", menu: "nav", menu_item: "button",
    table: "table", table_row: "tr", table_cell: "td"
  });
  const PROPERTY_NAMES = new Set([
    "text", "label", "value", "placeholder", "alt", "url", "name",
    "input_type", "disabled", "checked", "required", "multiple",
    "selected", "visible", "component", "accessible_name", "role", "title",
    "read_only", "autofocus", "min", "max", "step", "tab_index", "busy", "expanded", "pressed"
  ]);
  const STYLE_NAMES = new Set([
    "layout", "direction", "align", "justify", "gap", "padding",
    "width", "height", "min_width", "max_width", "surface", "ink",
    "font_scale", "font_weight", "corner", "border", "overflow",
    "motion", "opacity", "display", "position", "grid_columns",
    "grid_rows", "z_index", "margin", "border_width", "line_height",
    "letter_spacing", "flex_grow", "flex_shrink", "grid_column_gap",
    "grid_row_gap", "aspect_ratio", "order", "outline_width",
    "overflow_x", "overflow_y", "text_align", "font_style", "text_decoration",
    "white_space", "flex_wrap", "object_fit", "border_style", "cursor",
    "visibility", "user_select", "pointer_events", "text_transform", "font_family"
  ]);
  const SURFACES = Object.freeze({
    canvas: "var(--rpr-color-canvas)",
    panel: "var(--rpr-color-panel)",
    raised: "var(--rpr-color-raised)",
    inset: "var(--rpr-color-inset)",
    "action.primary": "var(--rpr-color-action-primary)",
    "action.secondary": "var(--rpr-color-action-secondary)"
  });
  const INKS = Object.freeze({
    "text.primary": "var(--rpr-color-text-primary)",
    "text.secondary": "var(--rpr-color-text-secondary)",
    "text.muted": "var(--rpr-color-text-muted)",
    "text.inverse": "var(--rpr-color-text-inverse)",
    "text.on_action": "var(--rpr-color-text-on-action)"
  });
  const TOKEN_VALUES = Object.freeze({
    layout: new Set(["flow", "block", "flex", "grid"]),
    direction: new Set(["row", "column"]),
    align: new Set(["start", "center", "end", "stretch", "baseline"]),
    justify: new Set(["start", "center", "end", "space_between", "space_around", "space_evenly"]),
    border: new Set(["none", "subtle", "strong", "focus"]),
    overflow: new Set(["visible", "hidden", "clip", "auto", "scroll"]),
    motion: new Set(["none", "standard", "emphasized"]),
    display: new Set(["block", "inline", "flex", "grid", "none"]),
    position: new Set(["static", "relative", "absolute", "fixed", "sticky"]),
    overflow_x: new Set(["visible", "hidden", "clip", "auto", "scroll"]),
    overflow_y: new Set(["visible", "hidden", "clip", "auto", "scroll"]),
    text_align: new Set(["start", "center", "end", "justify"]),
    font_style: new Set(["normal", "italic"]),
    text_decoration: new Set(["none", "underline", "line_through", "overline"]),
    white_space: new Set(["normal", "nowrap", "pre", "pre_wrap", "pre_line"]),
    flex_wrap: new Set(["nowrap", "wrap", "wrap_reverse"]),
    object_fit: new Set(["contain", "cover", "fill", "none", "scale_down"]),
    border_style: new Set(["none", "solid", "dashed", "dotted", "double"]),
    cursor: new Set(["default", "pointer", "text", "grab", "not_allowed"]),
    visibility: new Set(["visible", "hidden"]),
    user_select: new Set(["auto", "none", "text"]),
    pointer_events: new Set(["auto", "none"]),
    text_transform: new Set(["none", "uppercase", "lowercase", "capitalize"]),
    font_family: new Set(["ui_sans", "ui_serif", "ui_mono"])
  });
  const TOKEN_CSS = Object.freeze({
    surface: SURFACES,
    ink: INKS,
    border: {
      none: "transparent",
      subtle: "var(--rpr-color-border-subtle)",
      strong: "var(--rpr-color-border-strong)",
      focus: "var(--rpr-color-focus)"
    }
  });

  function fail(message) {
    throw new TypeError("Reaper web host: " + message);
  }

  function isRecordList(value) {
    return Array.isArray(value);
  }

  function safeNodeId(value) {
    return typeof value === "string" &&
      value.length > 0 && value.length <= 128 &&
      /^[A-Za-z0-9][A-Za-z0-9_.:-]*$/.test(value);
  }

  function safeHandler(value) {
    return typeof value === "string" &&
      /^[A-Za-z_][A-Za-z0-9_]*$/.test(value);
  }

  function safeRoute(value) {
    return typeof value === "string" &&
      value.length > 0 && value.length <= 2048 &&
      value[0] === "/" && value[1] !== "/" &&
      !/[\u0000-\u0020\\]/.test(value);
  }

  function safeUrl(value) {
    if (typeof value !== "string" || value.length === 0 ||
        value.length > 4096 || /[\u0000-\u0020\u007f\\]/.test(value)) {
      return false;
    }
    if (value.startsWith("/") && !value.startsWith("//")) return true;
    if (value.startsWith("./") || value.startsWith("../") ||
        value.startsWith("#") || value.startsWith("?")) return true;
    try {
      const parsed = new URL(value, global.document.baseURI);
      return ["http:", "https:", "mailto:", "tel:"].includes(parsed.protocol);
    } catch (_) {
      return false;
    }
  }

  function numeric(value, min, max, integer) {
    return typeof value === "number" && Number.isFinite(value) &&
      value >= min && value <= max && (!integer || Number.isInteger(value));
  }

  function validateProperty(key, value, role) {
    if (!PROPERTY_NAMES.has(key)) fail("unknown property " + key);
    switch (key) {
      case "text":
      case "label":
      case "placeholder":
      case "alt":
      case "name":
      case "component":
      case "accessible_name":
      case "role":
      case "action_id":
      case "action_kind":
      case "capability":
      case "shortcut":
      case "action_target":
        if (typeof value !== "string" || value.length > 65535) fail("invalid text property " + key);
        break;
      case "title":
        if (typeof value !== "string" || value.length > 4096) fail("invalid title");
        break;
      case "url":
        if (!safeUrl(value)) fail("unsafe URL");
        if (role === "link" || role === "image") break;
        fail("URL property is not valid on this component");
        break;
      case "input_type":
        if (role !== "input" || ![
          "text", "search", "email", "password", "number", "tel", "url",
          "checkbox", "radio", "date", "time", "submit", "reset", "button"
        ].includes(value)) fail("unsupported input type");
        break;
      case "disabled":
      case "checked":
      case "required":
      case "multiple":
      case "selected":
      case "visible":
      case "busy":
      case "expanded":
      case "pressed":
      case "read_only":
      case "autofocus":
        if (typeof value !== "boolean") fail("property " + key + " must be boolean");
        break;
      case "value":
        if (!(typeof value === "string" && value.length <= 65535) &&
            !(typeof value === "number" && Number.isFinite(value))) {
          fail("invalid value property");
        }
        break;
      case "min":
      case "max":
      case "step":
      case "tab_index":
        if (!numeric(value, -2147483648, 2147483647, false) ||
            (key === "step" && value <= 0)) fail("invalid numeric property " + key);
        break;
      default:
        break;
    }
  }

  function styleToken(key, value) {
    if (key in TOKEN_VALUES) {
      if (typeof value !== "string" || !TOKEN_VALUES[key].has(value)) {
        fail("invalid token for style " + key);
      }
      return value;
    }
    if (key === "surface" || key === "ink") {
      const values = TOKEN_CSS[key];
      if (typeof value !== "string" || !Object.hasOwn(values, value)) fail("unknown " + key + " token");
      return values[value];
    }
    return null;
  }

  function setNumberStyle(element, key, value) {
    const limits = {
      gap: [0, 4096], padding: [0, 4096], width: [0, 100000],
      height: [0, 100000], min_width: [0, 100000], max_width: [0, 100000],
      font_scale: [0.25, 8], font_weight: [100, 900],
      corner: [0, 256], opacity: [0, 1], grid_columns: [1, 64],
      grid_rows: [1, 64], z_index: [-100000, 100000],
      margin: [-4096, 4096], border_width: [0, 64], line_height: [0.8, 4],
      letter_spacing: [-64, 64], flex_grow: [0, 1000], flex_shrink: [0, 1000],
      grid_column_gap: [0, 4096], grid_row_gap: [0, 4096],
      aspect_ratio: [0.01, 1000], order: [-1000, 1000], outline_width: [0, 64]
    };
    const range = limits[key];
    if (!range || !numeric(value, range[0], range[1],
        key === "font_weight" || key === "grid_columns" ||
        key === "grid_rows" || key === "z_index" || key === "order")) {
      fail("invalid numeric style " + key);
    }
    if (key === "font_weight" && value % 100 !== 0) fail("font_weight must use 100-step values");
    if (key === "font_scale") element.style.setProperty("--rpr-font-scale", String(value));
    else if (key === "gap" || key === "padding" || key === "width" ||
             key === "height" || key === "min_width" || key === "max_width" ||
             key === "corner") {
      const cssKey = {
        gap: "--rpr-gap", padding: "--rpr-padding", width: "--rpr-width",
        height: "--rpr-height", min_width: "--rpr-min-width",
        max_width: "--rpr-max-width", corner: "--rpr-corner"
      }[key];
      element.style.setProperty(cssKey, value + "px");
    } else if (key === "margin") {
      element.style.margin = value + "px";
    } else if (key === "border_width") {
      element.style.borderWidth = value + "px";
    } else if (key === "line_height") {
      element.style.lineHeight = String(value);
    } else if (key === "letter_spacing") {
      element.style.letterSpacing = value + "px";
    } else if (key === "flex_grow") {
      element.style.flexGrow = String(value);
    } else if (key === "flex_shrink") {
      element.style.flexShrink = String(value);
    } else if (key === "grid_column_gap") {
      element.style.columnGap = value + "px";
    } else if (key === "grid_row_gap") {
      element.style.rowGap = value + "px";
    } else if (key === "aspect_ratio") {
      element.style.aspectRatio = String(value);
    } else if (key === "order") {
      element.style.order = String(value);
    } else if (key === "outline_width") {
      element.style.outlineWidth = value + "px";
    } else {
      element.style.setProperty({
        font_weight: "--rpr-font-weight", opacity: "--rpr-opacity",
        grid_columns: "--rpr-grid-columns", grid_rows: "--rpr-grid-rows",
        z_index: "--rpr-z-index"
      }[key], String(value));
    }
  }

  function applyStyle(element, key, value) {
    if (!STYLE_NAMES.has(key)) fail("unknown semantic style " + key);
    const token = styleToken(key, value);
    if (token !== null) {
      if (key === "layout") element.dataset.rprLayout = token;
      else if (key === "direction") element.style.flexDirection = token;
      else if (key === "align") element.style.alignItems = token === "start" ? "flex-start" :
        token === "end" ? "flex-end" : token;
      else if (key === "justify") element.style.justifyContent = token.replaceAll("_", "-").replace("space-between", "space-between");
      else if (key === "surface") element.style.setProperty("--rpr-surface", token);
      else if (key === "ink") element.style.setProperty("--rpr-ink", token);
      else if (key === "border") {
        const borderTokens = {
          none: "transparent",
          subtle: "var(--rpr-color-border-subtle)",
          strong: "var(--rpr-color-border-strong)",
          focus: "var(--rpr-color-focus)"
        };
        element.style.setProperty("--rpr-border", borderTokens[token]);
      }
      else if (key === "overflow") element.style.overflow = token;
      else if (key === "motion") element.dataset.rprMotion = token;
      else if (key === "display") element.style.display = token;
      else if (key === "position") element.style.position = token;
      else if (key === "overflow_x") element.style.overflowX = token;
      else if (key === "overflow_y") element.style.overflowY = token;
      else if (key === "text_align") element.style.textAlign = token;
      else if (key === "font_style") element.style.fontStyle = token;
      else if (key === "text_decoration") element.style.textDecorationLine =
        token === "line_through" ? "line-through" : token;
      else if (key === "white_space") element.style.whiteSpace = token.replaceAll("_", "-");
      else if (key === "flex_wrap") element.style.flexWrap = token.replaceAll("_", "-");
      else if (key === "object_fit") element.style.objectFit = token.replaceAll("_", "-");
      else if (key === "border_style") element.style.borderStyle = token;
      else if (key === "cursor") element.style.cursor = token === "not_allowed" ? "not-allowed" : token;
      else if (key === "visibility") element.style.visibility = token;
      else if (key === "user_select") element.style.userSelect = token.replaceAll("_", "-");
      else if (key === "pointer_events") element.style.pointerEvents = token.replaceAll("_", "-");
      else if (key === "text_transform") element.style.textTransform = token;
      else if (key === "font_family") element.style.fontFamily = ({
        ui_sans: 'Inter, "Segoe UI", system-ui, sans-serif',
        ui_serif: 'Georgia, "Times New Roman", serif',
        ui_mono: 'ui-monospace, "Cascadia Code", Consolas, monospace'
      })[token];
      return;
    }
    if (typeof value === "number") {
      setNumberStyle(element, key, value);
      return;
    }
    if (key === "width" || key === "height" || key === "min_width" || key === "max_width") {
      const allowed = ["auto", "full", "fit", "min-content", "max-content"];
      if (!allowed.includes(value)) fail("unsupported dimension token");
      element.style.setProperty({
        width: "--rpr-width", height: "--rpr-height",
        min_width: "--rpr-min-width", max_width: "--rpr-max-width"
      }[key], value === "full" ? "100%" : value === "fit" ? "fit-content" : value);
      return;
    }
    fail("unsupported style value");
  }

  function applyProperty(element, role, key, value) {
    validateProperty(key, value, role);
    switch (key) {
      case "text":
        element.textContent = value;
        break;
      case "label":
        if (role === "button" || role === "menu_item" || role === "link") {
          element.textContent = value;
        } else {
          element.setAttribute("aria-label", value);
        }
        break;
      case "accessible_name":
        element.setAttribute("aria-label", value);
        break;
      case "url":
        if (role === "link") element.setAttribute("href", value);
        else if (role === "image") {
          element.setAttribute("src", value);
          element.setAttribute("decoding", "async");
          element.setAttribute("loading", "lazy");
        }
        break;
      case "input_type":
        element.setAttribute("type", value);
        break;
      case "visible":
        element.hidden = !value;
        break;
      case "busy":
        element.setAttribute("aria-busy", String(value));
        break;
      case "expanded":
        element.setAttribute("aria-expanded", String(value));
        break;
      case "pressed":
        element.setAttribute("aria-pressed", String(value));
        break;
      case "selected":
        if ("selected" in element) element.selected = value;
        element.setAttribute("aria-selected", String(value));
        break;
      case "value":
        if ("value" in element) element.value = String(value);
        else element.setAttribute("data-rpr-value", String(value));
        break;
      case "disabled":
      case "checked":
      case "required":
      case "multiple":
      case "read_only":
      case "autofocus": {
        const propertyName = key === "read_only" ? "readOnly" : key;
        if (propertyName in element) element[propertyName] = value;
        if (value) element.setAttribute(key === "read_only" ? "readonly" : key, "");
        else element.removeAttribute(key === "read_only" ? "readonly" : key);
        break;
      }
      case "min":
      case "max":
      case "step":
      case "tab_index":
        element.setAttribute(key === "tab_index" ? "tabindex" : key, String(value));
        break;
      case "placeholder":
      case "alt":
      case "name":
      case "title":
      case "component":
        element.setAttribute(key === "component" ? "data-rpr-component" : key, value);
        break;
      case "region":
        element.setAttribute("data-rpr-region", value);
        break;
      case "data_binding":
        element.setAttribute("data-rpr-binding", value);
        break;
      case "theme":
        element.setAttribute("data-rpr-theme", value);
        break;
      case "action_id":
        element.setAttribute("data-rpr-action-id", value);
        break;
      case "action_kind":
        element.setAttribute("data-rpr-action-kind", value);
        break;
      case "capability":
        element.setAttribute("data-rpr-capability", value);
        break;
      case "confirmation_required":
        element.setAttribute("data-rpr-confirmation-required", String(value));
        break;
      case "shortcut":
        element.setAttribute("data-rpr-shortcut", value);
        break;
      case "action_target":
        element.setAttribute("data-rpr-action-target", value);
        break;
      case "role":
        element.setAttribute("role", value);
        break;
      default:
        break;
    }
  }

  function validatePlan(plan, dispatch) {
    const version2 = isRecordList(plan) &&
      plan[0] === "reaper.web.render-plan.v2";
    const expectedLength = version2 ? 7 : 6;
    if (!isRecordList(plan) || plan.length !== expectedLength ||
        (!version2 && plan[0] !== PLAN_SCHEMA) || typeof plan[1] !== "string" ||
        !Array.isArray(plan[2]) || !Array.isArray(plan[3]) ||
        !Array.isArray(plan[4]) || !Array.isArray(plan[5]) ||
        (version2 && !Array.isArray(plan[6]))) {
      fail("invalid or unsupported render plan");
    }
    const instructions = plan[2];
    if (instructions.length === 0 || instructions.length > 262144) fail("instruction limit exceeded");
    const nodes = new Map();
    const parentByChild = new Map();
    const routePaths = new Set();
    const handlerSymbols = new Set();
    const actionById = new Map();
    let rootId = null;
    let hasGlobalStyle = false;

    for (const instruction of instructions) {
      if (!Array.isArray(instruction) || typeof instruction[0] !== "string") fail("invalid instruction shape");
      switch (instruction[0]) {
        case "set_global_style":
          if (hasGlobalStyle || instruction.length !== 2 || !Array.isArray(instruction[1])) fail("invalid global style");
          hasGlobalStyle = true;
          break;
        case "create_node":
          if (instruction.length !== 3 || !safeNodeId(instruction[1]) || !Object.hasOwn(TAGS, instruction[2]) ||
              nodes.has(instruction[1])) fail("invalid or duplicate node");
          nodes.set(instruction[1], { role: instruction[2], properties: [], styles: [], handlers: [] });
          if (rootId === null) rootId = instruction[1];
          break;
        case "set_property": {
          if (instruction.length !== 4 || !nodes.has(instruction[1])) fail("invalid property target");
          const node = nodes.get(instruction[1]);
          validateProperty(instruction[2], instruction[3], node.role);
          if (node.properties.includes(instruction[2])) fail("duplicate node property");
          node.properties.push(instruction[2]);
          break;
        }
        case "set_style": {
          if (instruction.length !== 4 || !nodes.has(instruction[1])) fail("invalid style target");
          const node = nodes.get(instruction[1]);
          if (!STYLE_NAMES.has(instruction[2]) || node.styles.includes(instruction[2])) fail("invalid or duplicate style");
          node.styles.push(instruction[2]);
          break;
        }
        case "bind_event": {
          if (instruction.length !== 4 || !nodes.has(instruction[1]) ||
              !Object.hasOwn(EVENT_NAMES, instruction[2]) || !safeHandler(instruction[3])) fail("invalid event binding");
          if (nodes.get(instruction[1]).handlers.includes(instruction[2])) fail("duplicate event binding");
          if (!version2 && typeof dispatch !== "function") {
            fail("v1 event handlers require an explicit Reaper dispatcher");
          }
          nodes.get(instruction[1]).handlers.push(instruction[2]);
          handlerSymbols.add(instruction[3]);
          break;
        }
        case "append_child": {
          if (instruction.length !== 3 || !nodes.has(instruction[1]) || !nodes.has(instruction[2]) ||
              instruction[1] === instruction[2] || parentByChild.has(instruction[2])) fail("invalid child attachment");
          parentByChild.set(instruction[2], instruction[1]);
          break;
        }
        case "bind_signal":
          if (instruction.length !== 4 || typeof instruction[1] !== "string" ||
              !nodes.has(instruction[2]) || !PROPERTY_NAMES.has(instruction[3])) fail("invalid signal binding");
          break;
        case "register_route":
          if (instruction.length !== 3 || !safeRoute(instruction[1]) ||
              !nodes.has(instruction[2]) || routePaths.has(instruction[1])) fail("invalid route");
          routePaths.add(instruction[1]);
          break;
        default:
          fail("unknown render opcode " + instruction[0]);
      }
    }

    if (!hasGlobalStyle || rootId === null) fail("render plan has no global style or root node");
    if (parentByChild.has(rootId) || parentByChild.size !== nodes.size - 1) fail("render tree must have exactly one root");
    for (const nodeId of nodes.keys()) {
      if (nodeId === rootId) continue;
      let parent = parentByChild.get(nodeId);
      const seen = new Set([nodeId]);
      while (parent !== undefined) {
        if (seen.has(parent)) fail("render tree contains a cycle");
        seen.add(parent);
        parent = parentByChild.get(parent);
      }
    }

    const signalById = new Map();
    for (const signal of plan[3]) {
      if (!Array.isArray(signal) || signal.length !== 5 ||
          typeof signal[0] !== "string" || signal[0].length === 0 ||
          !Number.isSafeInteger(signal[1]) || signal[1] < 0 ||
          !Array.isArray(signal[3]) || !Array.isArray(signal[4]) ||
          signalById.has(signal[0])) {
        fail("invalid signal descriptor");
      }
      signalById.set(signal[0], signal[2]);
    }

    for (const binding of plan[4]) {
      if (!Array.isArray(binding) || binding.length !== 4 ||
          binding[0] !== "reaper.web.binding.v1" || !signalById.has(binding[1]) ||
          !nodes.has(binding[2]) || !PROPERTY_NAMES.has(binding[3])) {
        fail("invalid signal binding reference");
      }
      validateProperty(binding[3], signalById.get(binding[1]), nodes.get(binding[2]).role);
    }

    const routeDescriptorPaths = new Set();
    for (const route of plan[5]) {
      if (!Array.isArray(route) || route.length !== 3 ||
          route[0] !== "reaper.web.route.v1" || !safeRoute(route[1]) ||
          !nodes.has(route[2]) || !routePaths.has(route[1]) ||
          routeDescriptorPaths.has(route[1])) {
        fail("invalid route descriptor");
      }
      routeDescriptorPaths.add(route[1]);
    }
    if (routeDescriptorPaths.size !== routePaths.size) fail("render-plan route tables do not match");

    if (version2) {
      const actionTable = plan[6];
      if (actionTable.length > 512) fail("action table limit exceeded");
      for (const descriptor of actionTable) {
        if (!Array.isArray(descriptor) || descriptor.length !== 3 ||
            descriptor[0] !== "reaper.web.action.v1" ||
            !safeHandler(descriptor[1]) || !Array.isArray(descriptor[2]) ||
            descriptor[2].length > 64 || actionById.has(descriptor[1])) {
          fail("invalid or duplicate Reaper action descriptor");
        }
        for (const operation of descriptor[2]) {
          if (!Array.isArray(operation) || operation.length < 2 || operation.length > 3) {
            fail("invalid Reaper action operation");
          }
          const opcode = operation[0];
          if (["signal_set", "signal_add", "signal_append", "signal_from_event"].includes(opcode)) {
            if (operation.length !== 3 || !signalById.has(operation[1])) {
              fail("action references an unknown signal");
            }
            const current = signalById.get(operation[1]);
            const value = operation[2];
            if (opcode === "signal_set" &&
                (!(typeof value === "string" || typeof value === "boolean" ||
                   (typeof value === "number" && Number.isFinite(value))) ||
                 typeof value !== typeof current)) {
              fail("signal_set value must match the signal type");
            }
            if (opcode === "signal_add" &&
                (typeof current !== "number" || !Number.isFinite(value) || typeof value !== "number")) {
              fail("signal_add requires finite numbers");
            }
            if (opcode === "signal_append" &&
                (typeof current !== "string" || typeof value !== "string")) {
              fail("signal_append requires text");
            }
            if (opcode === "signal_from_event") {
              if (value === "value" && typeof current !== "string") fail("event value requires a text signal");
              if (value === "checked" && typeof current !== "boolean") fail("event checked requires a boolean signal");
              if (value !== "value" && value !== "checked") fail("unsupported event payload field");
            }
          } else if (opcode === "signal_toggle") {
            if (operation.length !== 2 || typeof signalById.get(operation[1]) !== "boolean") {
              fail("signal_toggle requires a boolean signal");
            }
          } else if (opcode === "navigate") {
            if (operation.length !== 2 || !routePaths.has(operation[1])) {
              fail("action references an unknown route");
            }
          } else if (opcode === "focus") {
            const target = nodes.get(operation[1]);
            if (operation.length !== 2 || !target ||
                !["button", "input", "link", "menu_item"].includes(target.role)) {
              fail("action focus target must be a focusable node");
            }
          } else {
            fail("unsupported Reaper action opcode " + opcode);
          }
        }
        actionById.set(descriptor[1], descriptor[2]);
      }
      for (const handler of handlerSymbols) {
        if (!actionById.has(handler)) fail("event handler has no Reaper action: " + handler);
      }
    }

    return { instructions, nodes, parentByChild, rootId, version2, actionById };
  }

  function mount(container, plan, options) {
    if (!container || typeof container.replaceChildren !== "function") fail("mount target must be a DOM element");
    const settings = options || {};
    const dispatch = settings.dispatch;
    const validated = validatePlan(plan, dispatch);
    const document = container.ownerDocument;
    const fragment = document.createDocumentFragment();
    const elements = new Map();
    const eventCleanups = [];
    const signals = new Map();
    const signalBindings = new Map();
    const routes = new Map();
    let resizeObserver = null;
    let active = true;

    for (const [nodeId, descriptor] of validated.nodes) {
      const element = document.createElement(TAGS[descriptor.role]);
      element.dataset.rprNode = nodeId;
      element.dataset.rprRole = descriptor.role;
      if (descriptor.role === "button" || descriptor.role === "menu_item") element.type = "button";
      if (descriptor.role === "screen") element.classList.add("rpr-app-screen");
      if (descriptor.role === "row" || descriptor.role === "grid" || descriptor.role === "stack") {
        element.dataset.rprLayout = descriptor.role === "stack" ? "flow" : descriptor.role;
      }
      elements.set(nodeId, element);
    }

    function setSignalValue(signalId, value) {
      const targets = signalBindings.get(signalId) || [];
      for (const target of targets) applyProperty(elements.get(target.nodeId), target.role, target.property, value);
    }

    function setResponsiveWidth(width) {
      const viewport = width < 640 ? "compact" : width < 1024 ? "medium" : "wide";
      for (const element of elements.values()) element.dataset.rprViewport = viewport;
    }

    try {
      for (const instruction of validated.instructions) {
        switch (instruction[0]) {
          case "set_global_style":
            for (const entry of instruction[1]) {
              if (!Array.isArray(entry) || entry.length !== 2) fail("invalid global style entry");
              applyStyle(elements.get(validated.rootId), entry[0], entry[1]);
            }
            break;
          case "set_property":
            applyProperty(elements.get(instruction[1]), validated.nodes.get(instruction[1]).role,
              instruction[2], instruction[3]);
            break;
          case "set_style":
            applyStyle(elements.get(instruction[1]), instruction[2], instruction[3]);
            break;
          case "bind_event": {
            const element = elements.get(instruction[1]);
            const eventName = EVENT_NAMES[instruction[2]];
            const handler = instruction[3];
            const listener = function (event) {
              if (instruction[2] === "submit") event.preventDefault();
              const payload = {
                value: "value" in event.currentTarget ? event.currentTarget.value : null,
                checked: "checked" in event.currentTarget ? event.currentTarget.checked : null,
                key: typeof event.key === "string" ? event.key : null,
                x: Number.isFinite(event.clientX) ? event.clientX : null,
                y: Number.isFinite(event.clientY) ? event.clientY : null,
                button: Number.isFinite(event.button) ? event.button : null
              };
              const message = { handler, nodeId: instruction[1], kind: instruction[2], payload };
              if (validated.version2) executeAction(handler, payload);
              if (typeof dispatch === "function") dispatch(message);
            };
            element.addEventListener(eventName, listener);
            eventCleanups.push(() => element.removeEventListener(eventName, listener));
            break;
          }
          case "append_child":
            elements.get(instruction[1]).appendChild(elements.get(instruction[2]));
            break;
          case "bind_signal": {
            const signalId = instruction[1];
            const target = {
              nodeId: instruction[2],
              role: validated.nodes.get(instruction[2]).role,
              property: instruction[3]
            };
            if (!signalBindings.has(signalId)) signalBindings.set(signalId, []);
            signalBindings.get(signalId).push(target);
            break;
          }
          case "register_route":
            routes.set(instruction[1], instruction[2]);
            break;
          case "create_node":
            break;
          default:
            fail("unhandled render instruction");
        }
      }

      for (const signal of plan[3]) {
        if (!Array.isArray(signal) || signal.length !== 5 || typeof signal[0] !== "string") {
          fail("invalid signal descriptor");
        }
        signals.set(signal[0], signal[2]);
      }
      for (const [signalId, value] of signals) setSignalValue(signalId, value);
      fragment.appendChild(elements.get(validated.rootId));
      container.replaceChildren(fragment);

      const rootElement = elements.get(validated.rootId);
      setResponsiveWidth(rootElement.getBoundingClientRect().width || container.getBoundingClientRect().width);
      if (typeof global.ResizeObserver === "function") {
        resizeObserver = new global.ResizeObserver(entries => {
          for (const entry of entries) setResponsiveWidth(entry.contentRect.width);
        });
        resizeObserver.observe(rootElement);
      }

      function navigate(path, pushHistory) {
        if (!active || !routes.has(path)) return false;
        for (const [routePath, nodeId] of routes) {
          const element = elements.get(nodeId);
          // The application root is the stable mount point; route views inside
          // it may be hidden independently without hiding their parent.
          element.hidden = nodeId !== validated.rootId && routePath !== path;
        }
        rootElement.dataset.rprRoute = path;
        if (pushHistory && global.history && typeof global.history.pushState === "function") {
          global.history.pushState({ reaperRoute: path }, "", path);
        }
        return true;
      }

      function executeAction(actionId, payload) {
        const operations = validated.actionById.get(actionId);
        if (!operations) fail("unknown Reaper action " + actionId);
        const staged = new Map(signals);
        let nextRoute = null;
        let focusNode = null;
        for (const operation of operations) {
          const opcode = operation[0];
          const signalId = operation[1];
          if (opcode === "signal_set") {
            if (typeof operation[2] !== typeof staged.get(signalId)) fail("signal_set type mismatch");
            staged.set(signalId, operation[2]);
          } else if (opcode === "signal_add") {
            const current = staged.get(signalId);
            const result = current + operation[2];
            if (typeof current !== "number" || !Number.isFinite(result)) fail("signal_add overflow or type mismatch");
            staged.set(signalId, result);
          } else if (opcode === "signal_toggle") {
            const current = staged.get(signalId);
            if (typeof current !== "boolean") fail("signal_toggle type mismatch");
            staged.set(signalId, !current);
          } else if (opcode === "signal_append") {
            const current = staged.get(signalId);
            if (typeof current !== "string" || typeof operation[2] !== "string" ||
                current.length + operation[2].length > 65535) {
              fail("signal_append type or length mismatch");
            }
            staged.set(signalId, current + operation[2]);
          } else if (opcode === "signal_from_event") {
            const current = staged.get(signalId);
            const value = payload[operation[2]];
            if (typeof value !== typeof current) fail("event payload does not match signal type");
            staged.set(signalId, value);
          } else if (opcode === "navigate") {
            nextRoute = operation[1];
          } else if (opcode === "focus") {
            focusNode = operation[1];
          } else {
            fail("unsupported Reaper action opcode " + opcode);
          }
        }

        // Validate every bound target before changing the live state.
        for (const [changedId, value] of staged) {
          if (Object.is(value, signals.get(changedId))) continue;
          for (const target of signalBindings.get(changedId) || []) {
            validateProperty(target.property, value, target.role);
          }
        }
        for (const [changedId, value] of staged) {
          if (Object.is(value, signals.get(changedId))) continue;
          signals.set(changedId, value);
          setSignalValue(changedId, value);
        }
        if (nextRoute !== null && !navigate(nextRoute, true)) fail("Reaper action route could not be activated");
        if (focusNode !== null) {
          const target = elements.get(focusNode);
          if (!target || typeof target.focus !== "function") fail("Reaper action focus target is unavailable");
          target.focus();
        }
        return true;
      }

      const popstate = function () {
        const path = global.location && global.location.pathname;
        if (!navigate(path, false) && routes.size > 0) navigate(routes.keys().next().value, false);
      };
      global.addEventListener("popstate", popstate);
      for (const element of elements.values()) {
        if (element.tagName.toLowerCase() === "a") {
          const listener = function (event) {
            const path = element.getAttribute("href");
            if (path && routes.has(path)) {
              event.preventDefault();
              navigate(path, true);
            }
          };
          element.addEventListener("click", listener);
          eventCleanups.push(() => element.removeEventListener("click", listener));
        }
      }
      if (routes.size > 0) {
        const initial = routes.has(global.location && global.location.pathname)
          ? global.location.pathname : routes.keys().next().value;
        navigate(initial, false);
      }

      return Object.freeze({
        root: rootElement,
        nodes: elements,
        setSignal(signalId, value) {
          if (!active || !signals.has(signalId) ||
              typeof value !== typeof signals.get(signalId)) return false;
          try {
            for (const target of signalBindings.get(signalId) || []) {
              validateProperty(target.property, value, target.role);
            }
          } catch (_) {
            return false;
          }
          signals.set(signalId, value);
          setSignalValue(signalId, value);
          return true;
        },
        navigate(path) {
          return navigate(path, true);
        },
        unmount() {
          if (!active) return;
          active = false;
          if (resizeObserver) resizeObserver.disconnect();
          eventCleanups.forEach(cleanup => cleanup());
          global.removeEventListener("popstate", popstate);
          container.replaceChildren();
        }
      });
    } catch (error) {
      if (resizeObserver) resizeObserver.disconnect();
      eventCleanups.forEach(cleanup => cleanup());
      throw error;
    }
  }

  async function loadWasm(url, imports, expectedSha256) {
    if (typeof global.fetch !== "function" ||
        typeof global.WebAssembly !== "object") fail("WebAssembly is not available");
    const response = await global.fetch(url);
    if (!response.ok) fail("WebAssembly module request failed with HTTP " + response.status);
    const wasmBytes = await response.arrayBuffer();
    if (expectedSha256 !== undefined) {
      if (typeof expectedSha256 !== "string" || !/^[a-f0-9]{64}$/.test(expectedSha256) ||
          !global.crypto || !global.crypto.subtle) {
        fail("invalid or unavailable WebAssembly integrity metadata");
      }
      const digestBytes = await global.crypto.subtle.digest("SHA-256", wasmBytes);
      const actualDigest = Array.from(new Uint8Array(digestBytes), byte =>
        byte.toString(16).padStart(2, "0")).join("");
      if (actualDigest !== expectedSha256) fail("WebAssembly module failed SHA-256 verification");
    }
    const module = await global.WebAssembly.compile(wasmBytes);
    const moduleImports = global.WebAssembly.Module.imports(module);
    if (moduleImports.length !== 0) {
      fail("render-plan WASM module must not request ambient host imports");
    }
    const instance = await global.WebAssembly.instantiate(module, imports || {});
    const exports = instance.exports;
    if (typeof exports.reaper_web_wasm_abi_version !== "function" ||
        exports.reaper_web_wasm_abi_version() !== 1) {
      fail("unsupported WebAssembly render-plan ABI");
    }
    if (typeof exports.reaper_web_wasm_plan_smoke !== "function" ||
        exports.reaper_web_wasm_plan_smoke() !== 0) {
      fail("WebAssembly render-plan self-check failed");
    }
    if (!(exports.memory instanceof global.WebAssembly.Memory) ||
        typeof exports.reaper_web_wasm_layout_ptr !== "function" ||
        typeof exports.reaper_web_wasm_layout_count !== "function") {
      fail("WebAssembly memory layout contract is incomplete");
    }
    const layoutPointer = exports.reaper_web_wasm_layout_ptr();
    const layoutCount = exports.reaper_web_wasm_layout_count();
    const layoutEnd = layoutPointer + layoutCount * Uint32Array.BYTES_PER_ELEMENT;
    if (!Number.isSafeInteger(layoutEnd) || layoutPointer <= 0 ||
        layoutEnd > exports.memory.buffer.byteLength || layoutCount !== 48) {
      fail("WebAssembly memory layout table is invalid");
    }
    const layout = Array.from(new Uint32Array(exports.memory.buffer, layoutPointer, layoutCount));
    let applicationPlan = null;
    let handlerRuntime = null;
    if (typeof exports.reaper_web_app_abi_version === "function") {
      const appFunctions = [
        "reaper_web_app_application_id_ptr",
        "reaper_web_app_application_id_length",
        "reaper_web_app_signal_count",
        "reaper_web_app_binding_count",
        "reaper_web_app_route_count",
        "reaper_web_app_node_count",
        "reaper_web_app_handler_count",
        "reaper_web_app_instruction_capacity",
        "reaper_web_app_instruction_count",
        "reaper_web_app_plan_build",
        "reaper_web_app_node_name_ptr",
        "reaper_web_app_node_name_length",
        "reaper_web_app_handler_name_ptr",
        "reaper_web_app_handler_name_length"
      ];
      if (exports.reaper_web_app_abi_version() !== 1 ||
          appFunctions.some(name => typeof exports[name] !== "function")) {
        fail("generated Reaper application-plan ABI is incomplete");
      }
      const status = exports.reaper_web_app_plan_build();
      if (status !== 0) fail("generated Reaper application plan failed validation with status " + status);
      const readWasmText = (pointer, length, label) => {
        if (typeof global.TextDecoder !== "function" ||
            !Number.isSafeInteger(pointer) || pointer <= 0 ||
            !Number.isSafeInteger(length) || length <= 0 ||
            pointer > exports.memory.buffer.byteLength ||
            length > exports.memory.buffer.byteLength - pointer) {
          fail("invalid WASM string range for " + label);
        }
        return new global.TextDecoder("utf-8", { fatal: true }).decode(
          new Uint8Array(exports.memory.buffer, pointer, length)
        );
      };
      const applicationId = readWasmText(
        exports.reaper_web_app_application_id_ptr(),
        exports.reaper_web_app_application_id_length(),
        "application ID"
      );
      const nodeCount = exports.reaper_web_app_node_count();
      const handlerCount = exports.reaper_web_app_handler_count();
      const signalCount = exports.reaper_web_app_signal_count();
      const bindingCount = exports.reaper_web_app_binding_count();
      const routeCount = exports.reaper_web_app_route_count();
      const instructionCapacity = exports.reaper_web_app_instruction_capacity();
      const instructionCount = exports.reaper_web_app_instruction_count();
      if (typeof applicationId !== "string" || applicationId.length === 0 ||
          ![nodeCount, handlerCount, signalCount, bindingCount, routeCount,
            instructionCapacity, instructionCount].every(
              value => Number.isSafeInteger(value) && value >= 0) ||
          nodeCount < 1 || instructionCount > instructionCapacity) {
        fail("generated Reaper application-plan metrics are invalid");
      }
      applicationPlan = Object.freeze({
        abiVersion: 1,
        applicationId,
        nodeCount,
        handlerCount,
        signalCount,
        bindingCount,
        routeCount,
        instructionCapacity,
        instructionCount,
        handlerName(handlerId) {
          if (!Number.isSafeInteger(handlerId) || handlerId <= 0) return null;
          const pointer = exports.reaper_web_app_handler_name_ptr(handlerId);
          const length = exports.reaper_web_app_handler_name_length(handlerId);
          return pointer === 0 || length === 0 ? null :
            readWasmText(pointer, length, "handler name");
        },
        nodeName(nodeId) {
          if (!Number.isSafeInteger(nodeId) || nodeId <= 0) return null;
          const pointer = exports.reaper_web_app_node_name_ptr(nodeId);
          const length = exports.reaper_web_app_node_name_length(nodeId);
          return pointer === 0 || length === 0 ? null :
            readWasmText(pointer, length, "node name");
        }
      });
      if (handlerCount > 0) {
        const handlerFunctions = [
          "reaper_web_handler_abi_version",
          "reaper_web_handler_count",
          "reaper_web_handler_dispatch"
        ];
        if (handlerFunctions.some(name => typeof exports[name] !== "function") ||
            exports.reaper_web_handler_abi_version() !== 1 ||
            exports.reaper_web_handler_count() !== handlerCount) {
          fail("compiled Reaper handler runtime ABI does not match the UI document");
        }
        const eventKinds = Object.freeze({
          click: 1, input: 2, change: 3, submit: 4, focus: 5, blur: 6,
          key_down: 7, key_up: 8, pointer_down: 9, pointer_up: 10
        });
        const symbolId = (prefix, name) => {
          let hash = 2166136261;
          const value = prefix + ":" + name;
          for (let index = 0; index < value.length; index += 1) {
            hash ^= value.charCodeAt(index);
            hash = Math.imul(hash, 16777619) >>> 0;
          }
          return (hash & 0x7fffffff) || 1;
        };
        const encodePayload = payload => {
          const value = payload && payload.value;
          if (payload && typeof payload.checked === "boolean") {
            return { kind: 1, length: 1, value: payload.checked ? 1n : 0n };
          }
          if (typeof value === "boolean") {
            return { kind: 1, length: 1, value: value ? 1n : 0n };
          }
          if (typeof value === "number" && Number.isFinite(value)) {
            if (Number.isSafeInteger(value)) {
              return { kind: 2, length: 8, value: BigInt(value) };
            }
            const scaled = Math.round(value * 1000000);
            if (!Number.isSafeInteger(scaled)) fail("numeric event payload is outside the Reaper i64 bridge range");
            return { kind: 3, length: 8, value: BigInt(scaled) };
          }
          if (typeof value === "string") {
            if (typeof global.TextEncoder !== "function") fail("TextEncoder is unavailable for Reaper event payloads");
            const bytes = new global.TextEncoder().encode(value);
            let hash = 2166136261;
            for (const byte of bytes) hash = Math.imul(hash ^ byte, 16777619) >>> 0;
            return { kind: 4, length: bytes.length, value: BigInt((hash & 0x7fffffff) || 1) };
          }
          return { kind: 0, length: 0, value: 0n };
        };
        handlerRuntime = Object.freeze({
          abiVersion: 1,
          handlerCount,
          dispatch(event) {
            if (!event || typeof event.handler !== "string" ||
                typeof event.nodeId !== "string" || !Object.hasOwn(eventKinds, event.kind)) {
              fail("invalid Reaper event passed to the WASM handler runtime");
            }
            const handlerId = symbolId("handler", event.handler);
            const nodeId = symbolId("node", event.nodeId);
            if (applicationPlan.handlerName(handlerId) !== event.handler ||
                applicationPlan.nodeName(nodeId) !== event.nodeId) {
              fail("event symbol or node identity is not present in the compiled Reaper application");
            }
            const payload = encodePayload(event.payload);
            const result = exports.reaper_web_handler_dispatch(
              handlerId, BigInt(nodeId), BigInt(eventKinds[event.kind]),
              BigInt(payload.kind), BigInt(payload.length), payload.value
            );
            if (result === -9223372036854775807n) {
              fail("Reaper event handler failed its bounded native execution contract");
            }
            return result;
          }
        });
      }
    }
    return Object.freeze({
      exports,
      memory: exports.memory,
      layout: Object.freeze(layout),
      abiVersion: 1,
      applicationPlan,
      handlerRuntime,
      buildPlan(offsets) {
        if (!offsets || typeof exports.reaper_web_wasm_plan_build !== "function") {
          fail("invalid WebAssembly plan offsets");
        }
        const required = [
          "document", "instructions", "instructionCapacity",
          "scratch", "scratchCapacity", "plan", "diagnostic"
        ];
        for (const name of required) {
          if (!Number.isSafeInteger(offsets[name]) || offsets[name] < 0 ||
              offsets[name] > 0xffffffff) {
            fail("invalid WebAssembly memory offset/capacity " + name);
          }
        }
        return exports.reaper_web_wasm_plan_build(
          offsets.document,
          offsets.instructions,
          offsets.instructionCapacity,
          offsets.scratch,
          offsets.scratchCapacity,
          offsets.plan,
          offsets.diagnostic
        );
      }
    });
  }

  global.ReaperWeb = Object.freeze({
    version: 1,
    planSchema: PLAN_SCHEMA,
    mount,
    loadWasm,
    isSafeUrl: safeUrl
  });
})(typeof window !== "undefined" ? window : globalThis);
