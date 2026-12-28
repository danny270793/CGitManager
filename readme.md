<div align="center">

# Git Manager

**A small command line tool written in C that finds the git repositories inside a folder and shows which ones have work you have not committed or pushed.**

![CI](https://github.com/danny270793/CGitManager/actions/workflows/ci.yaml/badge.svg)
![GitHub repo size](https://img.shields.io/github/repo-size/danny270793/CGitManager)
![GitHub code size in bytes](https://img.shields.io/github/languages/code-size/danny270793/CGitManager)
![GitHub commit activity](https://img.shields.io/github/commit-activity/m/danny270793/CGitManager)
![GitHub Downloads (all assets, all releases)](https://img.shields.io/github/downloads/danny270793/CGitManager/total)
![GitHub License](https://img.shields.io/github/license/danny270793/CGitManager)
![GitHub Tag](https://img.shields.io/github/v/tag/danny270793/CGitManager)
![GitHub Release](https://img.shields.io/github/v/release/danny270793/CGitManager)

</div>

---

Check every project in a folder with one command:

```sh
git-manager lookup .
```

```text
+---------+-------------------+----------+-------+
| Path    | Status            | Size     | Files |
+---------+-------------------+----------+-------+
| ./api   | PENDING_PUSH      | 52.67 Kb | 32    |
+---------+-------------------+----------+-------+
| ./web   | PENDING_COMMIT    | 29.97 Kb | 27    |
+---------+-------------------+----------+-------+
| ./empty | NOTHING_TO_COMMIT | 26.62 Kb | 18    |
+---------+-------------------+----------+-------+
| ./notes | PENDING_ADD       | 26.62 Kb | 19    |
+---------+-------------------+----------+-------+
```

It has no library dependencies. It runs on macOS and Linux and needs `git` to be installed.

This project is also a way to learn C, so the source code is commented for someone new to the language. It is a C version of [RustGitManager](https://github.com/danny270793/RustGitManager).

## Table of contents

- [Installation](#installation)
- [Commands](#commands)
- [Looking up repositories](#looking-up-repositories)
- [Statuses](#statuses)
- [Errors](#errors)
- [Good to know](#good-to-know)
- [Development](#development)
- [Releasing](#releasing)
- [License](#license)
- [Follow me](#follow-me)

## Installation

### From source

You need `git`, `make` and `clang`. On macOS they come with the Xcode command line tools (`xcode-select --install`). On Ubuntu, run `sudo apt install git make clang`.

```sh
git clone https://github.com/danny270793/CGitManager.git
cd CGitManager
make
sudo make install
```

This installs the program as `/usr/local/bin/git-manager`. To install it somewhere else, without `sudo`, set `PREFIX`:

```sh
make install PREFIX="$HOME/.local"
```

### From a release

Each [release](https://github.com/danny270793/CGitManager/releases) has two programs, `git-manager-linux` and `git-manager-macos`. Download the one for your system, make it executable and move it to a folder in your `PATH`:

```sh
chmod +x git-manager-macos
sudo mv git-manager-macos /usr/local/bin/git-manager
```

## Commands

| Command | What it does |
|---|---|
| `git-manager help` | Shows the list of commands. |
| `git-manager version` | Shows the version of the program. |
| `git-manager lookup <path>` | Finds the repositories in `<path>` and prints a table. |

## Looking up repositories

`lookup` starts at the path you give it. If that folder is a repository, it is the only row. If not, its subfolders are searched, at any depth, until a repository is found. Folders inside a repository are not searched.

| Column | Meaning |
|---|---|
| `Path` | Where the repository is. |
| `Status` | What is left to do. See [Statuses](#statuses). |
| `Size` | The size of all the files in the folder, including `.git`. |
| `Files` | How many files there are, including those in `.git`. |

The largest repositories come first. If no repository is found, nothing is printed.

## Statuses

| Status | Meaning |
|---|---|
| `PENDING_ADD` | There are new files that git does not track yet. |
| `PENDING_COMMIT` | There are changes that are not committed. |
| `PENDING_PUSH` | There are commits that are not pushed. |
| `NOTHING_TO_COMMIT` | There is nothing left to do. |

A repository has one status. When more than one applies, the one higher in the table is shown.

## Errors

The program exits with `0` when everything worked and with `1` when something failed.

| Message | When it is shown |
|---|---|
| `missing arguments` | No command was given. |
| `invalid action` | The command does not exist. |
| `too many arguments for command` | `help` or `version` got an extra argument. |
| `lookup needs exactly one <path> argument` | `lookup` got no path, or more than one. |
| `unable to check <path>` | The path is not a folder, or git could not read it. |
| `unable to read <path>` | The subfolders could not be listed. |
| `unable to measure <path>` | The size of a repository could not be read. |

A folder that fails does not stop the search. The other repositories are still listed.

## Good to know

- `PENDING_PUSH` needs a branch that follows a remote branch. A repository without one never shows it, even if nothing was ever pushed.
- The status comes from what git already knows. Nothing is fetched from the remote.
- A folder that is inside a repository counts as a repository, so `lookup` on it reports the status of that repository.
- Symbolic links found while searching are not followed.

## Development

```sh
make                        # build build/gitmanager
make run ARGS="lookup .."   # build and run
make test                   # run the tests
make help                   # list the targets
```

The code is in `src/`:

| File | What it does |
|---|---|
| `main.c` | Reads the arguments and searches for repositories. |
| `git.c` | Runs `git status` and turns its output into a status. |
| `terminal.c` | Runs another program and captures what it prints. |
| `directory.c` | Lists folders and measures their size. |
| `table.c` | Prints the table. |

New `.c` and `.h` files in `src/` are picked up by the Makefile without changing it.

The tests are in `tests/`. `test.c` tests the functions, with checks for memory errors turned on, and `cli.sh` tests the commands. They create their own temporary repositories.

## Releasing

Push a tag:

```sh
git tag v0.1.0
git push origin v0.1.0
```

The release workflow builds and tests the program on Linux and macOS, then creates the GitHub release with both programs. The version they report comes from the tag. The `VERSION` line in the `Makefile` is the one used for local builds.

## License

MIT. See [license.md](license.md).

## Follow me

[![YouTube](https://img.shields.io/badge/YouTube-%23FF0000.svg?style=for-the-badge&logo=YouTube&logoColor=white)](https://www.youtube.com/channel/UC5MAQWU2s2VESTXaUo-ysgg)
[![GitHub](https://img.shields.io/badge/github-%23121011.svg?style=for-the-badge&logo=github&logoColor=white)](https://www.github.com/danny270793/)
[![LinkedIn](https://img.shields.io/badge/linkedin-%230077B5.svg?style=for-the-badge&logo=linkedin&logoColor=white)](https://www.linkedin.com/in/danny270793)
[![Website](https://img.shields.io/badge/website-%23000000.svg?style=for-the-badge&logo=githubpages&logoColor=white)](https://danny270793.github.io/)
