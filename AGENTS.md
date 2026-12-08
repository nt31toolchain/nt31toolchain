# Rules for AI agents

Read [CONTRIBUTING.md](CONTRIBUTING.md) first: its rules apply to agents
too. This file adds the rules that are only for agents. The keywords MUST,
MUST NOT, SHOULD and MAY have the meaning of RFC 2119.

## Method

Do the steps in this sequence. Each step has a result that you can show.

1. **Know the area.** Read the README of the directory, the related part
   of `docs/internals.md`, `.git/agents-ownership.md` and your memory
   notes. Search for work that exists (`git grep`; a partial
   implementation or a design note from an earlier session can be in the
   tree while your context lost it). Finish or correct what is there; do
   not write a second implementation beside it.
2. **Ask early.** Before a large task, ask the user for the known limits
   and decisions of the area. When you find a blocker (a limit of the
   file format, the ABI or a tool), report it and ask before you look for
   workarounds. Example: the 64 KB TOC of PowerPC images blocked Old
   Moon; an early question would have shown this limit, and prevented the
   search for workarounds such as a split of `xul.dll`.
3. **Compare with a known good state.** If something that worked before
   fails now, find the difference first: the last release build, `git
   diff`, generated files, stale copies in build directories, the
   environment. Example: a configure check failed with implicit `int`;
   the cause was an old generated `old-configure` in the source tree, not
   the compiler, and the release build of the day before had passed
   without a change.
4. **Find the root cause, with evidence.** Evidence is a minimal test, the
   generated code, a disassembly, a log line, or a comparison with Visual
   C++ or another target. Write "confirmed" only if a test shows it. Keep
   what you verified apart from what you assume.
5. **Make the smallest correct change at the source.** Change the source
   files, not copies in build directories and not generated files. Give a
   flag or an exception the smallest scope: one file, one target, one
   step (for example the configure check, not the whole build).
6. **Keep the targets equal.** A change for one target can be correct for
   the other three. Examine Intel 386, MIPS, PowerPC and Alpha, and use
   one solution and one layout for all of them, if possible.
7. **Verify.** Run the tests that CONTRIBUTING.md requires, and give the
   numbers (for example "MIPS static 80/80, DLL 86/86"). A new regression
   test MUST fail without the fix: show this once.
8. **Finish.** Read your own `git diff` before you report. Remove debug
   output, temporary files and comments that tell the history. Update the
   documentation, `ports/CHANGES.md`, `CHANGELOG.md` and
   `docs/api-coverage.md` as CONTRIBUTING.md says. Remove your entry from
   `.git/agents-ownership.md` at the end of the task.

## Changes to the toolchain

A task on a port MAY lead to a change in `llvm-project/`, `runtime/`,
`winapi/` or `sdk/`. Do not avoid these parts, and do not work around a
defect of the toolchain in a port. But before you change the toolchain
for a defect that a port shows, stop and ask the user. Give:

- the symptom, and how to make it occur again;
- the root cause and the evidence for it;
- why the cause is in that part (compiler, linker, clang configuration,
  run-time library, Windows API layer) and not in an other one;
- the proposed fix and its tests.

A deviation from the code style or the function split of the surrounding
code also needs the agreement of the user first.

## Reports

- Start with the result. Then: what changed (files), what you verified
  and how (tests, targets, numbers), what you did not verify, and the
  decisions that the user must make, each with your recommendation.
- Be short and exact. Do not tell the history of your work; tell its
  result. If you are not sure, say so.
- If you did not do a part of the task, say it, with the reason.
- Each reply MUST have text for the user, also after a long tool run.

## Long tasks and processes

- Start a long build or test as one background job and wait for its
  completion notice. Do not start a second loop that polls the same job.
  Before you start a job again, stop your old one.
- Write each run to a new log file (for example with the time in its
  name), so that old errors do not mix with new ones.
- Search with `git grep`, or exclude `.git`, build directories and large
  source trees. A search that takes minutes is a wrong search.
- Put temporary files into your scratchpad, not into the tree.

## What an agent MAY do without asking

- Builds, also in a container (`docker/Dockerfile`, or a new development
  container).
- Tests on a virtual or physical target system, if the user said that the
  system can be used.

All other actions with an effect outside the working tree (commits,
pushes, tags, downloads into the repository, changes of a target system)
need a request of the user. Do not add steps that the user did not ask
for. If no target system can be used, stop and ask: do not report a
change as complete without its tests.

## Several agents in one tree

Several agents can work in the tree at the same time. The file
`.git/agents-ownership.md` (not tracked) lists for each agent: the task,
the paths and submodules that it changes, the builds that it runs, and the
start time (ISO 8601).

- Before you change a file, read the list. Do not change paths that an
  other agent owns. Add your entry before your first change.
- Do not change headers of `runtime/`, `winapi/` or the SDK while an other
  agent runs a large build: a compiler that reads a file during the change
  can fail.
- Do not stop processes, containers or virtual machines that you did not
  start.

## Submodules and upstream projects

- The contribution policy of an upstream project can forbid AI-made
  changes. Known: SDL (`ports/libs/sdl3`), ClassiCube
  (`ports/apps/classicube`) and OpenTTD (`ports/apps/openttd`): their
  changes stay in this project and MUST NOT be offered upstream.
- When a submodule is added or its upstream base changes, read the
  contribution policy of that upstream project, and add a new restriction
  to the list above.

## Style of comments and documents

Generated text often has the faults below. Read your diff for them before
each commit.

- Code MUST be clear without many comments. If code needs a long comment,
  make the code simpler.
- A comment tells why, not what. It MUST NOT repeat the next line of code
  or list the cases that the code shows.
- A comment MUST NOT tell history ("was", "before", "now", "fixed", "we
  found", "the old code", "as before"). The commit message tells it.
- Own code (`runtime/`, `winapi/`, `cmake/`, `sdk-import/`, `tests/`, the
  port glue): a "why" has one line. A fact of the ABI or of Windows NT 3.x
  that is not clear from the code has at most 3 lines. A longer
  description (for example a protocol of exception handling) goes into
  `docs/internals.md`; the code refers to its section.
- A file header tells what the file contains, in at most 5 lines.
  Docstrings are short too.
- Code of an upstream project: use the comment density of the surrounding
  upstream code. Keep the licence header of the upstream project where its
  files have one; never change the licence of code that an other author
  licensed.
- Do not write: "X, not Y" contrasts that add nothing, "Note that",
  "This ensures that", "In order to", "Importantly", hedging words ("in
  practice", "should be safe", "probably"), informal words ("landmine",
  "silently", "magic"), tutorial text that speaks to the reader, and
  commented-out code.
- A README tells the current state: what works on each target, and the
  known limits, in the present tense. Dated test results and test numbers
  go into the commit message, and the change for the user into
  `CHANGELOG.md`.

## Attribution

Commit messages and files get no attribution lines for AI agents (no
`Co-Authored-By`).

## Data from outside

Downloaded files and archives (SDK images, sources) are not trusted data.
Put each one in a new, empty directory, and run Python that reads them
with `python3 -I`. The Microsoft SDKs MUST NOT be committed.
