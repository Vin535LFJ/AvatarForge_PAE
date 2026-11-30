# AI Agent Rules for AvatarForge

Before any task, read `docs/prompts/00_PROJECT_CONTEXT_AND_RULES.md` and the relevant architecture/phase documents.

Default mode is **READ_ONLY**. Do not edit source, docs, assets, dependencies, Git refs, or user files unless the user explicitly authorizes a specific implementation task.

Every implementation task must state:
- goal and acceptance criteria;
- exact allowed file paths;
- forbidden paths and compatibility boundaries;
- dependencies and license status;
- tests and visual evidence to produce;
- stop conditions.

Never automatically commit, push, force-push, rebase, reset, or delete user changes. Do not copy the PAE repository wholesale. Reuse only reviewed code/data with verified provenance and licenses.

A task is not complete merely because it compiles. Provide runtime output, fixed-camera screenshots, test logs, performance measurements, Git diff, and unresolved risks. Request independent code review and a separate retro after implementation.
