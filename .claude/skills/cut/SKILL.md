---
name: cut
description: "Proposes cuts and a polish list to finish the game from its brief and what is built; the person picks each cut. A game to sell also gets a release date and a feature freeze. Use when asked what to cut, how to finish or ship it, or for a polish list."
argument-hint: "[no arguments]"
user-invocable: true
allowed-tools: Read, Glob, Grep, AskUserQuestion
model: sonnet
---

# Cut

> **Adapté à Point Chaud.** Le « brief » est `GAME_DESIGN.md` et le plan `PRODUCTION.md` +
> `TASKS/PRODUCTION-AAA/`. Ce qui est fait se lit dans `TASKS/_INDEX.md`, `TASKS/_JOURNAL.md` et les
> fiches. Les réglages sont dans les CSV de `Data/`.
> **Étapes supprimées**, faute d'équivalent : lecture de `yaml-helper.sh`, `config-resolution.md` et
> `automation-modes.md` ; les scripts `cut-read.sh`, `cut-apply.sh`, `config-set.sh`,
> `one-shot-check.sh`, `one-shot-run.sh` ; le contrôle des prototypes et sa capture ; la commande d'essai rapide
> (`npm`, `godot`) ; le but du projet (`project.yaml`) et les renvois à `/start`, `/scope-check`,
> `/create-stories`, `/dev-story` ; les dates de sortie et de gel proposées d'office (script absent,
> aucun but de vente écrit dans nos réglages) ; le commit automatique.

Finishing a game is choosing what not to build. /cut reads what exists, proposes cuts with a
reason taken from it, and keeps a polish list; the person picks every cut.

It runs only when asked: `/cut`, or "what should I cut?", "how do I finish this?".

Ask with the question tool. Without one, list the options numbered and end your turn to wait. The
question is the last thing in the reply. A skipped or dismissed question is not an answer: ask
again in plain text.

## Phase 1: Read what exists

- `TASKS/_JOURNAL.md` and `TASKS/_INDEX.md`: where the project stands.
- `GAME_DESIGN.md`, by section only (Grep `^## `, then the useful ranges): what the game promises.
- `PRODUCTION.md` and `TASKS/PRODUCTION-AAA/90_ORDRE-DE-CONSTRUCTION.md`: what remains, in which
  order and for how many hours; then the sheets of the systems concerned.

Say which of these were not read or not found.

## Phase 2: Propose

**Cuts,** each with a reason from what exists:

1. A thing not built yet that the documents already rule out or have replaced.
2. A built thing whose test fails or whose note from the creator is low, offered as cut it or
   polish it.
3. A thing not built yet that serves neither the main loop nor the identity of the game.

For every cut, answer the project's three questions: how a clever player abuses what is left,
what the loser lives, whether the game keeps its identity. **Never propose cutting a rule marked
as never to break in `CLAUDE.md`** (multiplayer first, « moteur cassé », match format).

**Polish rows** come from what exists, never invented: each failing test or open remark written
in a sheet or the journal, and what the person adds. Each row ends `· from: <source>`.

## Phase 3: The screen and the pick

```text
/cut · Point Chaud
Cut? You pick; nothing is cut without your pick.
  1. [ ] <item>
     · <reason> · <hours saved, if the plan gives them>
Polish: <n> rows, from <the sources>
Writes: <each existing file under TASKS/ that would change>
```

Leave out Cut? when there is nothing to propose. Nothing is written before the pick. Then ask with
the question tool, multi-select, up to four proposals ("Cut which? Pick none to cut nothing");
more are numbered in text and picked by number.

## Phase 4: Write

Write only what was picked, in the existing sheet of each system under `TASKS/`, with the reason
and the date, and one line in `TASKS/_JOURNAL.md`. A rule in `GAME_DESIGN.md` that the cut
contradicts is listed to the person as to be corrected; do not rewrite it silently. Commit as
`CLAUDE.md` says, only those files. A cut built thing stays in the game until it is taken out, an
ordinary separate change.

## Afterwards

- **"Bring back <item>":** undo its line in the same sheet and say so.
