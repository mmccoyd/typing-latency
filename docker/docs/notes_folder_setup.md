# Notes folder setup

`/workspace-notes` is for working notes, research, and issue analysis shared
with AI agents during development. By default, it uses a `tlt-notes` named
volume — functional but ephemeral (lost when you `docker volume rm` it).
`/workspace-util` is for any utility code not in the repo, with the same
default.

For a persistent setup backed by a host folder (with its own git history,
editable from the host):

1. Create a folder on your host and initialize it:
   ```bash
   mkdir /path/to/your/notes-folder
   cd /path/to/your/notes-folder
   git init
   ```

2. Add starter files — `README.md` and `CLAUDE.md`:

   **README.md:**
   ```markdown
   # Project notes

   Working notes for the Typing Latency Tester project, shared between
   the developer and AI agents in the dev container.

   See CLAUDE.md for structure and guidelines.
   ```

   **CLAUDE.md:**
   ```markdown
   # CLAUDE.md

   Working notes for the Typing Latency Tester project — research,
   architecture, reviews, and issue analysis that don't belong in the
   published repository.

   ## Sibling repository

   The main project is expected at `/workspace` (host folder `typing-latency`).
   Read `/workspace/CLAUDE.md` and `/workspace/docker/CLAUDE.md` for
   project overview, commit conventions, and development guidelines — they
   apply here too.

   ## This repository

   Mounts at `/workspace-notes` inside the dev container.
   ```

3. Tell `docker compose` about the host path. Two equivalent options:

   - Set `TLT_NOTES_DIR` (and optionally `TLT_UTIL_DIR`) in your host
     shell profile (for example, `~/.zshrc`):
     ```bash
     export TLT_NOTES_DIR=/path/to/your/notes-folder
     ```
   - Or write the same values to `docker/.env` (gitignored;
     auto-loaded by compose):
     ```bash
     cp docker/.env.example docker/.env
     # then edit .env and uncomment the two TLT_*_DIR lines
     ```

4. Activate the bind-mount override (also gitignored):
   ```bash
   cp docker/compose.override.yaml.example \
      docker/compose.override.yaml
   ```

5. Bring the container down and back up so compose re-reads the mounts:
   ```bash
   ./tlt down && ./tlt up -d
   ```
   The host folder now appears at `/workspace-notes` inside the container.

`./tlt` only stacks the override when either trigger above is in place,
so a clean-room checkout (no `.env`, no shell env) keeps the named-volume
default with no extra steps. See `docker/docs/container_config_setup.md`
for the underlying compose plumbing.
