# Computer languages, stage 6: HTML and CSS

**Goal:** saved web pages give their meaning: title, text, headings, links. HTML and CSS read, written and explained, and chosen between.

**Spec:** [the design](../specs/2026-12-24-computer-languages-design.md), stage 6.

**Architecture:** a second reading mechanism beside Code.h's rows: blocks marked by tags, read forgivingly (Markup.h). It makes a
tree as a browser does; which elements stand alone, close others or are carried on is told by groups in `Data/code/HTML.txt`, not in
C++. Rows there say what each element means (`<h1> = page-heading(1, ...)`), read both ways. CSS (Style.h) is rules: what they choose, and how that looks.

## Constraints

- What a browser makes of a page is the right answer: Chromium is the reference, as gcc was for C. Real pages are fetched for checking and never committed.
- Nothing on a page is run, fetched or followed. Scripts are kept as text.
- A page can't crash TAI or make it take forever: nesting and size are bounded.
- What has no row is still kept, by its name; nothing is dropped without a word.

## Tasks

- [x] **Tree:** tags, attributes, characters by name, comments, raw text; what's left open, misnested or out of place in tables, as a browser has it
- [x] **Meaning:** concepts, rows, spacing as it's shown; written back to the same meaning
- [x] **CSS:** rules to a meaning and back; which apply to an element, so hidden text isn't given as shown
- [x] **What a page gives:** `Tai::ReadPage` (title, language, headings, links with full addresses, text); `./tai -page FILE`
- [x] **Saying:** `-explain HTML` and `-explain CSS`, English and French, read back
- [x] **Choosing:** what do I need to make the text red? (CSS) ... to add a heading? (HTML), by purposes in the dictionary
- [x] **Checks:** made-up tag soup and real pages against Chromium; tests; documents

## Review focus

- `<b>` and `<i>` closed in the wrong order; text put straight into a table; `<p>` and `<li>` left open.
- `&copy` without its semicolon, in text and in an address; numbers for characters that aren't.
- `<script>` holding `</p>` or `<!--`; a comment never closed; a page cut off in the middle of a tag.
- Relative addresses: `../a?b#c`, `//host/x`, `#here`, `<base>`.
- 100,000 nested tags; a page of many megabytes.
