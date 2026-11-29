# Notes for agents

This folder is the shared notebook of everyone (people and AI agents) who works on
CAT5 ARCADE. `AGENTS.md` in the project root holds the rules. This folder holds what was
learned along the way.

| File | What goes in it |
| --- | --- |
| [notes.md](notes.md) | Useful facts: hardware, tools, how to test, things that are easy to get wrong. |
| [problems.md](problems.md) | Problems that came up and how they were solved. |

## Read first

Before you start a task, read both files. Before you chase a bug, search `problems.md`:
it may already be solved.

## Always write back

Before you finish a task, add what the next agent would want to know:

- **A useful fact** (a pin, a command, a limit, a trick that saved time) goes into `notes.md`,
  under the heading it fits. Add a heading if none fits.
- **A problem you hit and solved** goes into `problems.md`, newest at the top, in this shape:

  ```markdown
  ## Short name of the problem
  - **Date:** 2026-11-29
  - **Seen:** what went wrong, with the exact message or what the screen or speaker did.
  - **Cause:** why it happened.
  - **Fix:** what solved it, and where (file, function, command).
  - **Checked:** how we know it works (test run, screenshot, the user listened).
  ```

- **A problem you could not solve** goes into `problems.md` too, with `**Fix:** open` and
  what you already tried, so nobody tries the same things again.

## Rules for writing here

- Short, plain English, like the code comments.
- Write facts, not a diary: no "today I did". What a commit message already says does not
  need repeating.
- Say how you know: "measured", "the user confirmed", or "a guess".
- When a note turns out wrong or old, fix or delete it. A wrong note is worse than none.
- Never write WiFi names, passwords or keys here. `src/secrets.h` stays out of git.
- If a new file is added to this folder, add it to the table above.
