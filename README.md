# pclubgit — A Minimal Git Clone in C

> A tiny, educational version-control system that re-implements the core ideas behind Git — `init`, `add`, `rm`, `commit`, `status`, and `log` — in plain C.

`pclubgit` is a stripped-down clone of Git built as a Programming Club (PClub) assignment. It stores tracked files, snapshots them into immutable commits, and lets you walk the commit history — all backed by a hidden `.pclubgit` directory, mirroring how real Git uses `.git`.

---

## Suggested Project Titles

If you'd like to give the project a more descriptive name, here are a few options:

| Title | Why it fits |
|-------|-------------|
| **pclubgit** *(current)* | Short, ties it to the Programming Club origin. |
| **MiniGit-C** | Clearly signals "a minimal Git, written in C." |
| **TinyVCS** | Emphasizes that it's a small version-control system. |
| **GitFromScratch** | Highlights the educational "build-it-yourself" angle. |

**Recommended:** keep **`pclubgit`** as the binary/command name and use a subtitle like *"A Minimal Git Clone in C"* for documentation.

---

## Features

- **`init`** — Create a new repository (a `.pclubgit` directory with an empty index and an initial commit pointer).
- **`add <file>`** — Start tracking a file (adds it to the index).
- **`rm <file>`** — Stop tracking a file (removes it from the index).
- **`commit -m <message>`** — Snapshot all tracked files into a new commit. The message **must** contain the phrase `GO PCLUB!`.
- **`status`** — List all currently tracked files and their total count.
- **`log`** — Print the commit history from newest to oldest.

---

## How It Works

The repository state lives entirely inside a hidden `.pclubgit/` directory:

```
.pclubgit/
├── .index                 # newline-separated list of tracked filenames
├── .prev                  # commit ID of the most recent commit (HEAD)
└── <commit-id>/           # one directory per commit
    ├── <tracked files>    # snapshot copies of each tracked file
    ├── .index             # snapshot of the index at commit time
    ├── .msg               # the commit message
    └── .prev              # commit ID of the parent commit
```

### Commit IDs

Each commit gets a 40-character ID — but instead of a SHA-1 hash, `pclubgit` uses a playful counter built from only the characters `6`, `1`, and `c` (spelling out the club!):

- The "empty" / no-commit state is `0000...0` (40 zeros).
- The first commit becomes `6666...6`.
- Each subsequent commit increments the ID with a carry rule: `6 → 1`, `1 → c`, `c → 6` (carry to the next digit).

### Commit History

Every commit stores the ID of its parent in its own `.prev` file. `log` follows this chain from the current `HEAD` (`.pclubgit/.prev`) back to the initial `0000...0` marker, printing each commit along the way.

---

## Project Structure

| File | Purpose |
|------|---------|
| `main.c` | Command-line argument parsing and dispatch. Validates input and routes to the right command. *(Marked "Do not modify".)* |
| `pclubgit.c` | Core implementation of all commands (`init`, `add`, `rm`, `commit`, `status`, `log`) and helpers (`next_commit_id`, `is_commit_msg_ok`). |
| `pclubgit.h` | Function prototypes and size constants (`COMMIT_ID_BYTES`, `FILENAME_SIZE`, `MSG_SIZE`). |
| `util.h` | Safe filesystem helpers (`fs_mkdir`, `fs_cp`, `fs_mv`, `fs_rm`, `read/write_string_to_file`) with built-in path-sanity checks. *(Marked "Do not modify".)* |
| `Makefile` | Build and clean targets. |

> **Safety note:** the helpers in `util.h` only allow writes inside the `.pclubgit` directory (`is_sane_path`), so a bug can't accidentally clobber files elsewhere.

---

## Building

This project uses POSIX APIs (`unistd.h`, `sys/stat.h`, `mkdir`, `unlink`, `rename`) and is intended for **Linux / macOS** (or WSL on Windows).

```bash
make
```

This compiles `main.c` and `pclubgit.c` into an executable named `pclubgit`.

To clean up the build artifacts:

```bash
make clean
```

---

## Usage

```bash
# 1. Initialize a repository in the current directory
./pclubgit init

# 2. Track some files
./pclubgit add hello.txt
./pclubgit add notes.md

# 3. Check what's tracked
./pclubgit status
#   Tracked files:
#     hello.txt
#     notes.md
#   2 files total

# 4. Commit a snapshot (message MUST contain "GO PCLUB!")
./pclubgit commit -m "Initial commit — GO PCLUB!"

# 5. Stop tracking a file
./pclubgit rm notes.md

# 6. View history
./pclubgit log
#   commit 6666666666666666666666666666666666666666
#   Initial commit — GO PCLUB!
```

### Command Reference

| Command | Description | Notes |
|---------|-------------|-------|
| `init` | Initialize a new repository | Fails if `.pclubgit` already exists. |
| `add <file>` | Track a file | Filename must exist, be non-empty, ≤ 511 chars, and not start with `.`. |
| `rm <file>` | Untrack a file | Fails if the file isn't tracked. |
| `commit -m <msg>` | Snapshot tracked files | Message must contain `GO PCLUB!` and be ≤ 511 chars. |
| `status` | List tracked files | — |
| `log` | Show commit history | Fails if there are no commits yet. |

### Exit Codes

- `0` — success
- `1` — generic error (uninitialized repo, missing commit message, file not tracked, etc.)
- `2` — no command supplied
- `3` — file already added

---

## Limitations

This is an educational project, not a production VCS. Notably:

- No diffing, branching, merging, or checkout/restore of old commits.
- Filenames must live in the current directory and cannot start with `.`.
- Commit IDs are a fixed sequence, not content hashes — identical content does not deduplicate.
- The mandatory `GO PCLUB!` commit-message rule is a club in-joke, not a real-world convention.

---

## License
This project is licensed under the [MIT License](LICENSE).

```
