# 🐚 MyShell - A Monolithic "No-Exec" Shell

Welcome to **MyShell**, a custom-built Linux shell written entirely in C. 

The goal of this project was deceptively simple: **Build a shell.**  
The catch? **I was banned from using `exec()`, `execvp()`, or `system()`.**

That means unlike a normal shell that just asks the OS to run `/bin/ls` or `/bin/grep`, I had to **write my own versions of these utilities from scratch** directly inside the shell's code. It's a monolithic "Anti-Gravity" approach to shell design.

## 🚀 Features

Despite the constraints, this shell is a fully functional command-line environment supporting:

*   **Custom Built-ins:** I manually implemented the logic for standard tools using C system calls (`opendir`, `fread`, `chdir`, etc.).
*   **Piping (`|`):** Full support for connecting commands. Uses `fork()`, `pipe()`, and `dup2()` to stream data between processes in memory.
*   **Redirection:** 
    *   Output (`>`), Append (`>>`), and Input (`<`).
*   **Background Jobs (`&`):** Run commands in the background while keeping the shell interactive.
*   **Environment Variables:** Set and unset variables (`setenv`, `$VAR`).
*   **Command History:** Keeps track of your session.

## 🛠️ Supported Commands

| Command | Description |
| `cd <path>` | Change directory (Supports `..` and home). |
| `ls` | List files (Color-coded: Blue=Dir, Green=Exe). |
| `pwd` | Print current working directory. |
| `echo <text>` | Print text to the screen. |
| `cat <file>` | Read file contents. |
| `grep <str>` | Search for a string inside a file or pipe. |
| `cp <src> <dst>`| Copy a file (Binary-safe read/write loop). |
| `rm <file>` | Delete a file. |
| `wc <file>` | Count lines, words, and characters. |
| `mkdir` / `rmdir` | Create or remove directories. |
| `help` | List all available commands. |
| `exit` | Close the shell. |

## 📦 How to Run

1. **Compile the project:**
   make

Start the shell:
./mysh

Clean up:
make clean

🧪 Testing the Cool Stuff

Here are some command chains that prove the piping and logic work correctly:

1. The "Pipeline" Test:
List files, filter for source code, and count the output.
ls | grep .c | wc

2. The "Redirection" Test:
Write to a file and read it back.
echo "Hello World" > test.txt
cat test.txt

3. The "Copy" Test:
Duplicate a file byte-for-byte.
cp builtins.c backup_code.c

4. The "Background" Test:
Run a command without blocking the prompt.
ls &

🧠 How it Works Under the Hood

Because exec() was forbidden, this shell works like a miniature Operating System kernel:

Parsing: The input is tokenized, handling quotes (" ") and special symbols (|, >, &).

Execution:

The shell checks a lookup table of function pointers.

If a pipe | is detected, it fork()s the process.

Instead of loading a new binary, the child process simply calls the corresponding C function (e.g., cmd_ls()) from the internal codebase.

dup2() is used to wire standard output to the input of the next process.

📝 Limitations

No Text Editor: Since I can't launch vim or nano (external binaries), you have to create files using cat > filename or echo.

Strictly Internal: If a command isn't in my source code, it doesn't exist. You can't run git or python from here.

👨‍💻 Author

Built as an Operating Systems project to demonstrate deep understanding of Process Control Blocks, System Calls, and File Descriptors.
