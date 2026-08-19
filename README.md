Sure. Here is the raw `README.md` content without the author section:

````md
# MiniShell

A lightweight Unix-like command-line shell implemented in C++ using POSIX system calls.

The project demonstrates core operating system concepts such as process creation, process execution, inter-process communication, file descriptor manipulation, signal handling, I/O redirection, and background process management.

## Features

- Command parsing and execution
- Process creation using `fork()`
- Program execution using `execvp()`
- Parent-child process synchronisation using `waitpid()`
- Built-in commands:
  - `cd`
  - `pwd`
  - `exit`
- Output redirection:
  - `>` for overwrite
  - `>>` for append
- Pipes using `|`
  - Supports commands in the form `command1 | command2`
- Background process execution using `&`
- Background process completion detection using `waitpid()` with `WNOHANG`
- SIGINT (`Ctrl+C`) handling
  - The shell ignores SIGINT
  - Child processes restore the default SIGINT behaviour
- File descriptor redirection using `dup2()`
- File handling using `open()`
- Error handling for invalid commands, files, pipes, and system calls
- Colour-coded shell prompt using ANSI escape sequences

## Requirements

The project requires a Unix-like environment with POSIX system call support.

### Linux

Install the required compiler:

```bash
sudo apt update
sudo apt install g++
````

### Windows

The project can be run using WSL (Windows Subsystem for Linux).

After installing WSL and Ubuntu, install the compiler:

```bash
sudo apt update
sudo apt install g++
```

## Compilation

Navigate to the project directory:

```bash
cd ~/minishell
```

Compile the source code:

```bash
g++ main.cpp -o minishell
```

## Running

Start the shell using:

```bash
./minishell
```

The shell will display:

```text
minishell>
```

You can now execute supported commands.

## Examples

### Basic Commands

```bash
ls
pwd
whoami
echo Hello
```

### Change Directory

```bash
cd ..
cd /home/nikunj
```

### Output Redirection

Overwrite a file:

```bash
echo Hello > output.txt
```

Append to a file:

```bash
echo World >> output.txt
```

### Pipes

```bash
ls | grep cpp
```

The output of the first command is connected to the input of the second command.

### Background Processes

```bash
sleep 10 &
```

The shell immediately returns to the prompt while the process runs in the background.

When the process finishes, the shell reports its completion.

### Interrupting a Foreground Process

Run:

```bash
sleep 20
```

Press:

```text
Ctrl+C
```

The running child process is terminated while the MiniShell continues running.

### Exit

```bash
exit
```

## How It Works

The shell follows a basic command execution pipeline:

```text
User Input
    |
    v
Command Parsing
    |
    v
Check Built-in Commands
    |
    v
Create Child Process using fork()
    |
    v
Configure Redirection / Pipes
    |
    v
Execute Program using execvp()
    |
    v
Parent waits or continues
```

For foreground commands, the parent waits for the child using `waitpid()`.

For background commands, the parent continues accepting commands and periodically checks for completed children using:

```cpp
waitpid(-1, &status, WNOHANG);
```

## I/O Redirection

The shell uses file descriptors to implement output redirection.

For:

```bash
echo Hello > output.txt
```

the child process opens the file and redirects standard output:

```text
stdout
  |
  v
output.txt
```

This is implemented using `open()` and `dup2()`.

`>` opens the file with truncation, while `>>` opens the file in append mode.

## Pipes

For:

```bash
command1 | command2
```

the shell creates a pipe using:

```cpp
pipe(pipefd);
```

Two child processes are created.

The first child redirects its standard output to the pipe:

```cpp
dup2(pipefd[1], STDOUT_FILENO);
```

The second child redirects its standard input from the pipe:

```cpp
dup2(pipefd[0], STDIN_FILENO);
```

This allows data to flow directly from the first command to the second command.

## Signal Handling

The shell ignores `SIGINT` so that pressing `Ctrl+C` does not terminate the shell itself.

Child processes restore the default `SIGINT` behaviour before executing commands.

This allows:

```text
Ctrl+C
   |
   +-- MiniShell: ignores SIGINT
   |
   +-- Foreground command: terminates normally
```

## Project Structure

```text
minishell/
|
├── main.cpp
├── minishell
└── README.md
```

`main.cpp` contains the shell implementation.

`minishell` is the compiled executable generated during compilation.

`README.md` contains the project documentation.

## Limitations

This is a lightweight MiniShell intended to demonstrate core Unix process and system-call concepts.

Current limitations include:

* Only basic command parsing is supported.
* Quoted arguments are not fully handled.
* Only a single pipe is supported.
* Background pipelines are not currently supported.
* Advanced shell features such as job control, environment-variable expansion, command substitution, wildcard expansion, and shell scripting are not implemented.
* Input redirection using `<` is not currently supported.

## Technologies

* C++
* Linux / WSL
* POSIX system calls
* Process management
* Inter-process communication
* File descriptors
* Unix signals

## Key System Calls Used

| System Call | Purpose                                        |
| ----------- | ---------------------------------------------- |
| `fork()`    | Creates a child process                        |
| `execvp()`  | Executes a program                             |
| `waitpid()` | Waits for child processes                      |
| `pipe()`    | Creates an inter-process communication channel |
| `dup2()`    | Redirects file descriptors                     |
| `open()`    | Opens or creates files                         |
| `close()`   | Closes file descriptors                        |
| `chdir()`   | Changes the current working directory          |
| `signal()`  | Configures signal handling                     |

## Learning Objectives

This project provides practical experience with:

* Unix process creation and execution
* Parent-child process relationships
* Process synchronisation
* File descriptor management
* Inter-process communication
* Pipes
* I/O redirection
* Signal handling
* Background processes
* POSIX system calls

```
```
