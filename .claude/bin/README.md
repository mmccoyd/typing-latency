# Locked co-dev tools (`.claude/bin/`)

This directory holds small fixed purpose scripts to reduce script approval
load for things that can be prepackaged with some safety boundary.
The agent invokes these instead of running the equivalent ad-hoc shell.
Some might still need human checks of the arguments, others might be safe
to pre-approve.
The result is that repeated action becomes one legible, easily human parsable
or allowlistable token rather than an open-ended command string,
that must be repeatedly human parsed.

This file covers what the tools are, how they're allowlisted,
and why that's safe;
each script documents its own behavior and invariants.

## The pattern

Each tool is one script here, invoked by its absolute path,
for example `/workspace/.claude/bin/ai_stage <paths>`.
The agent maps a natural request, such as "stage that," to the matching
tool.
The `ai_` prefix keeps the name distinct from any generic command.

A tool's output is sized for the agent that reads it, not as a user report:
human review happens at the approval and `/commit` gates, not in the output.

## Why allowlisting a tool might be safe

Two properties help the scripts:

-   This directory is in a read-only mount in the container,
    so a script can't be rewritten from inside.
    What you allowlist stays what runs.
-   Any allowlisted tools are allowed on their own,
    by absolute path, with a word boundary:
    `Bash(/workspace/.claude/bin/ai_stage:*)`.
    A look-alike name can't match, and changing directory can't swap the target.

A tool constrains what it does with its arguments inside the script, rather
than relying on the permission layer to parse an arbitrary command string.

## Allowlisting a tool

Add the rule to project `.claude/settings.json` on the host,
since this directory is read-only in the container and the settings files are
edit-guarded there.
The interactive "don't ask again" option can't write the read-only project
settings, and would otherwise land the rule in user-global settings,
which applies it to every project and decouples it from the repo.
The host edit is both the reliable and the correctly scoped route.

## What a tool shrinks the review to

A bare ad-hoc command has to be parsed in full and cleared of being a
disguised attack, every time.
A tool collapses that to a smaller check:
the script is known and fixed, the args look safe, and the args are the
files you meant.
That spends the saved review budget where it's worth more, on whether these
are the right files and the right change, rather than on proving a command
string isn't hostile.

## On pre-approval

Whether a tool can be pre-approved depends on the tool.
One whose arguments can't carry harm could take a `:*` rule;
one that accepts arbitrary paths, like `ai_stage`, stays ask-only, because
the per-call args glance is the safety check and a `:*` rule would discard it.
The allow form can't stand in for that glance either:
it doesn't gate shell substitution or expansion, so for an arbitrary-arg
tool the prompt is the gate.
The conditions for safely pre-approving a tool, and the threat analysis
behind this stance, live in the separate developer notes repo (in `ai_bin`).


