// Unit tests of src/lib/fix-overview.mjs, run by `npm test` (node --test;
// the ctest site_unit).
import assert from "node:assert/strict";
import { test } from "node:test";
import { overviewRows, plainify } from "../../src/lib/fix-overview.mjs";

test("plainify removes HTML tags", () => {
  assert.equal(plainify("a <b>bold</b> <a href=\"x\">link</a>"), "a bold link");
  assert.equal(plainify("a line<br/>break"), "a linebreak");
});

test("plainify keeps < and > that are no tag", () => {
  assert.equal(plainify("the same as `<=`, not \"not equal\""), "the same as `<=`, not \"not equal\"");
  assert.equal(plainify("`<` and `>` compare"), "`<` and `>` compare");
  assert.equal(plainify("a < b > c"), "a < b > c");
});

test("plainify leaves no tag that removing another one joins", () => {
  assert.equal(plainify("<scr<b>ipt>x"), "x");
  assert.equal(plainify("<<b>i>x</<b>i>"), "x");
});

test("plainify of nothing is empty", () => {
  assert.equal(plainify(undefined), "");
  assert.equal(plainify(null), "");
});

test("a group row lists its issues in order and sorts by the lowest", () => {
  const row = (fields) => ({ severity: 1, topic: "Compiler", library: "Compiler", command: "", short: "S.", page: "expressions", anchor: "a", ...fields });
  const rows = overviewRows({
    rows: [row({ issue: 50 }), row({ issues: [70, 20, 40], title: "Group" }), row({ issue: 30, severity: 2 }), row({ issue: 10 })],
  });
  assert.deepEqual(
    rows.map((r) => r.issues),
    [[10], [20, 40, 70], [50], [30]],
  );
  assert.equal(rows[1].fixKey, "Group S.");
});

test("a group row leads to its page and to the list of its issues there", () => {
  const row = (fields) => ({ severity: 1, topic: "Compiler", library: "Compiler", command: "", short: "S.", ...fields });
  const [single, group] = overviewRows({
    rows: [row({ issue: 10, page: "expressions", anchor: "a" }), row({ issues: [20, 30], title: "Group", page: "expressions/group", anchor: "issues" })],
  });
  assert.equal(single.href, "/docs/compared-with-original/expressions/#a");
  assert.equal(single.issuesHref, null);
  assert.equal(group.href, "/docs/compared-with-original/expressions/group/");
  assert.equal(group.issuesHref, "/docs/compared-with-original/expressions/group/#issues");
});
