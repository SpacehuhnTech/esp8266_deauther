# Project Instructions

A personal fork of [SpacehuhnTech's ESP8266 Deauther](https://github.com/SpacehuhnTech/esp8266_deauther) (v2), a firmware for testing 802.11 networks with an ESP8266. This fork extends it with custom clock modes (cryptic, predator and random) and a Ruby font helper that generates the display fonts they use.

## Stack

- **Firmware:** Arduino C++ for the ESP8266 (`deauther:esp8266` board package)
- **Web interface:** plain HTML, CSS and JavaScript, served by the firmware
- **Utilities:** Python 3 (compile script, web converter, vendor list updater) and Ruby 3.3 (font helper, run through Docker)

## Conventions

- Use the firmware only against networks and devices you own or are authorized to test.
- Pull requests target `main` of `darthjee/esp8266_deauther`, never the upstream repository.
- Do not edit the third-party libraries in `esp8266_deauther/src/`, except for the display fonts added by this fork.
- Do not edit generated files by hand. `esp8266_deauther/webfiles.h` and `esp8266_deauther/data/web/` come from `web_interface/`: change the source, then run `utils/web_converter/webConverter.py`.
- Board-specific values (pins, display, LEDs) belong in `esp8266_deauther/A_config.h`, behind the board's `#define`.

## Codebase Graph

For codebase, architecture, file-relationship, or data-flow questions, consult [`graphify-out/GRAPH_REPORT.md`](graphify-out/GRAPH_REPORT.md) and [`graphify-out/graph.json`](graphify-out/graph.json) before falling back to raw file searches. Use `/graphify` to rebuild or update the graph when it is absent or stale.

## Documentation

All project documentation lives under [`docs/agents/`](docs/agents/):

| File | Contents |
|------|----------|
| [Folder Structure](docs/agents/folder-structure.md) | Top-level directory layout and the role of each folder. |
| [Architecture](docs/agents/architecture.md) | Source layout, modules, code style, and implementation guidelines. |
| [Functionalities](docs/agents/functionalities.md) | What the repository does, one entry per functionality. |
| [Contributing](docs/agents/contributing.md) | Commit guidelines, PR standards, code organization, and refactoring rules. |
| [Testing](docs/agents/testing.md) | What each component's tests cover, where they live, and how to run them. |
| [Flow](docs/agents/flow.md) | Main runtime flow of the application. |
| [Plans](docs/agents/plans/) | Implementation plans for ongoing or upcoming features. |
| [Issues](docs/agents/issues/) | Detailed specs for open issues. |
| [Specs](docs/agents/specs.md) | Index of every spec in `docs/agents/specs/`: forward-looking designs that guide future work, not yet implemented. |

### Issues (`docs/agents/issues/`)

Each file documents an issue in detail. Naming convention:

```
docs/agents/issues/<issue_id>_<issue_name>.md
```

Example: `docs/agents/issues/5_release_docker_image.md` for issue #5.

### Plans (`docs/agents/plans/`)

Each plan is a directory named after the issue ID and topic, containing one or more related files:

```
docs/agents/plans/<issue_id>_<topic>/<related_files>.md
```

Example: `docs/agents/plans/12_add-auth/plan.md` for issue #12.

### Specs (`docs/agents/specs/`)

Forward-looking designs that guide future work but are not implemented yet. Unlike issues and plans, a spec is not tied to one issue: it records the agreed direction, prerequisites, and open points for a later change. Naming convention (kebab-case topic):

```text
docs/agents/specs/<topic>.md
```

Example: `docs/agents/specs/user-authentication.md`.

A large spec may be split into an index file plus parts, in a folder named after the topic:

```text
docs/agents/specs/<topic>.md          # index: status, goal, decisions, links to each part
docs/agents/specs/<topic>/<part>.md   # one file per part
```

Every spec is listed in [`docs/agents/specs.md`](docs/agents/specs.md), the permanent specs index. Add an entry there when you create a spec, and remove it when the spec is removed.

## Commit Attribution

Commit co-author trailers follow arcanum's resolved `git.omit_model_coauthor` and `git.remove_coauthors` config (check them with `/arcanum-check-config`); this overrides Claude Code's own attribution reminder for every commit, including ones written by hand.
