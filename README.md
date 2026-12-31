[![progress-banner](https://backend.codecrafters.io/progress/shell/70642e6c-275b-48fc-80d9-b50d760223b6)](https://app.codecrafters.io/users/codecrafters-bot?r=2qF)

# shell-cpp

A small Unix shell in C++23, with pipelines, redirection, background jobs, history and tab
completion. It was built for the CodeCrafters
["Build Your Own Shell"](https://app.codecrafters.io/courses/shell/overview) challenge.

![A session showing a pipeline, a variable, stderr redirection, a background job and history](docs/demo.png)

## Run it

You need CMake 3.13 or newer, the GNU Readline headers, and a compiler with C++23's `<print>`
header, such as GCC 14.

On Ubuntu:

```sh
sudo apt install cmake g++-14 libreadline-dev
cmake -B build -S . -DCMAKE_CXX_COMPILER=g++-14
cmake --build build
./build/shell
```

`./your_program.sh` builds and runs it in one step. That script uses CodeCrafters' vcpkg setup, so
it needs `VCPKG_ROOT` to be set.

## What it supports

| Feature | Details |
| --- | --- |
| Builtins | `cd`, `pwd`, `echo`, `type`, `history`, `jobs`, `complete`, `declare`, `exit` |
| Pipelines | Any number of commands joined with `\|`, including builtins |
| Redirection | `>`, `>>`, `2>`, `2>>` |
| Quoting | Single quotes, double quotes and backslashes |
| Variables | `declare NAME=value`, then `$NAME` or `${NAME}`. Environment variables work too |
| Background jobs | End a command with `&`, and list jobs with `jobs` |
| History | Arrow keys, plus `history -r`, `-w` and `-a` to read, write and append a file. Set `HISTFILE` to keep history between sessions |
| Tab completion | Builtins, programs on `PATH`, file names, and scripts set with `complete -C` |

Input redirection (`<`), wildcards, command substitution, `fg` and `bg` aren't supported.

## How it's organized

| File | What it does |
| --- | --- |
| `src/main.cpp` | The prompt loop and the builtins |
| `src/parser.cpp` | Splits a line into commands, and handles quotes, variables and redirects |
| `src/executor.cpp` | Finds programs, starts them and connects pipelines |
| `src/jobs.cpp` | Tracks background jobs |
| `src/completion.cpp` | Tab completion |
| `src/globals.cpp` | Shared state: jobs, variables and completion scripts |
