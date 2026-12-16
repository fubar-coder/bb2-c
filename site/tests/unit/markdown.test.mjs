// Unit tests of src/lib/markdown.mjs, run by `npm test` (node --test; the
// ctest site_unit).
import assert from "node:assert/strict";
import { test } from "node:test";
import { unlabelledBlocks } from "../../src/lib/markdown.mjs";

test("unlabelledBlocks gives the lines of the fences without a language", () => {
  assert.deepEqual(unlabelledBlocks("a\n\n```\nx\n```\n\n```basic\nEnd\n```\n\n~~~\ny\n~~~\n"), [3, 11]);
});

test("unlabelledBlocks finds an indented fence and one with blanks or CRLF after it", () => {
  assert.deepEqual(unlabelledBlocks("1. a\n\n   ```  \n   x\n   ```\n"), [3]);
  assert.deepEqual(unlabelledBlocks("```\r\nx\r\n```\r\n"), [1]);
});

test("unlabelledBlocks takes a closing fence and a fence inside a block for no opening one", () => {
  assert.deepEqual(unlabelledBlocks("```text\nx\n```\n"), []);
  assert.deepEqual(unlabelledBlocks("````text\n```\nx\n```\n````\n"), []);
});
