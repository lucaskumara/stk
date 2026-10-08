import { describe, expect, it } from "vitest";
import { parseConfig, toQueryString } from "./config";
import { countdownMeta } from "./countdown/meta";

describe("parseConfig", () => {
  it("uses defaults when params are missing", () => {
    expect(parseConfig(countdownMeta, {})).toEqual({
      title: "Starting Soon",
      minutes: 5,
      done: "We're live!",
      accent: "#8b5cf6",
      text: "#ffffff",
      style: "card",
    });
  });

  it("clamps numbers and rejects invalid values", () => {
    const config = parseConfig(countdownMeta, { minutes: "999", accent: "red", style: "bogus" });
    expect(config.minutes).toBe(180);
    expect(config.accent).toBe("#8b5cf6");
    expect(config.style).toBe("card");
  });

  it("accepts colors with or without a leading #", () => {
    expect(parseConfig(countdownMeta, { accent: "FF0000" }).accent).toBe("#ff0000");
    expect(parseConfig(countdownMeta, new URLSearchParams("accent=%2300ff00")).accent).toBe("#00ff00");
  });
});

describe("toQueryString", () => {
  it("round-trips through parseConfig and omits defaults", () => {
    const config = { ...parseConfig(countdownMeta, {}), title: "BRB", minutes: 10, accent: "#ff0000" };
    const qs = toQueryString(countdownMeta, config);
    expect(qs).toBe("?title=BRB&minutes=10&accent=ff0000");
    expect(parseConfig(countdownMeta, new URLSearchParams(qs))).toEqual(config);
  });
});
