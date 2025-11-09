# Custom Shell - Assignment 2

## Project Overview
A custom Unix-like shell implementation in C++ that supports command execution, process management, piping, redirection, and job control.

## Features

### 1. Command Execution
- Execute any system command (e.g., `ls`, `cat`, `grep`, etc.)
- Built-in commands: `cd`, `pwd`, `exit`, `jobs`, `fg`, `bg`

### 2. Process Management
- **Foreground processes**: Commands run and block the shell until completion
- **Background processes**: Use `&` at the end of a command to run it in the background
  ```bash
  myshell> sleep 10 &
  ```

### 3. Input/Output Redirection
- **Input redirection** (`<`): Read input from a file
  ```bash
  myshell> cat < input.txt
  ```
- **Output redirection** (`>`): Write output to a file (overwrites)
  ```bash
  myshell> ls > output.txt
  ```
- **Append output** (`>>`): Append output to a file
  ```bash
  myshell> echo "Hello" >> output.txt
  ```

### 4. Piping
- Chain multiple commands using pipes (`|`)
  ```bash
  myshell> ls -l | grep txt | wc -l
  ```

### 5. Job Control
- **List jobs**: View all background and stopped jobs
  ```bash
  myshell> jobs
  ```
- **Bring to foreground**: Bring a background job to the foreground
  ```bash
  myshell> fg 1
  ```
- **Send to background**: Resume a stopped job in the background
  ```bash
  myshell> bg 1
  ```

## Building the Shell

### Prerequisites
- Linux/Unix operating system
- g++ compiler with C++11 support
- make utility

### Compilation

#### Using Makefile (Recommended)
```bash
make
```

#### Manual Compilation
```bash
g++ -std=c++11 -Wall -Wextra -o myshell main.cpp shell.cpp
```

### Running the Shell
```bash
./myshell
```

Or using make:
```bash
make run
```

### Cleaning Build Files
```bash
make clean
```

## Usage Examples

### Basic Commands
```bash
myshell> pwd
myshell> ls -la
myshell> cd /tmp
myshell> echo "Hello World"
```

### Background Processes
```bash
myshell> sleep 30 &
[1] 12345
myshell> jobs
[1] Running  sleep 30 &
```

### Piping Multiple Commands
```bash
myshell> cat file.txt | grep "error" | sort | uniq
myshell> ps aux | grep myshell | wc -l
```

### Input/Output Redirection
```bash
myshell> ls -l > files.txt
myshell> cat < input.txt > output.txt
myshell> echo "log entry" >> logfile.txt
```

### Combining Features
```bash
myshell> cat input.txt | grep "pattern" > output.txt &
myshell> find . -name "*.cpp" | xargs grep "main" > results.txt
```

### Job Control
```bash
myshell> sleep 100 &
[1] 12346
myshell> jobs
[1] Running  sleep 100 &
myshell> fg 1
# (brings job 1 to foreground)
# Press Ctrl+Z to stop
myshell> bg 1
# (resumes job 1 in background)
```

## Implementation Details

### Architecture
The shell consists of three main components:

1. **Parser** (`tokenize`, `parseCommands`)
   - Tokenizes user input
   - Identifies commands, arguments, operators, and special characters
   - Handles quotes for arguments with spaces

2. **Executor** (`executeCommand`, `executePipeline`)
   - Forks processes to execute commands
   - Sets up file descriptors for redirection and piping
   - Manages parent-child process relationships

3. **Job Manager** (`addJob`, `updateJobStatus`, `printJobs`)
   - Tracks background and stopped processes
   - Updates job status using `waitpid` with `WNOHANG`
   - Provides job control operations (fg, bg)

### Signal Handling
- **SIGCHLD**: Handles child process termination/status changes
- **SIGINT** (Ctrl+C): Interrupts current foreground process
- **SIGTSTP** (Ctrl+Z): Stops current foreground process (ignored in shell)

### Key System Calls Used
- `fork()`: Create child processes
- `execvp()`: Execute commands
- `pipe()`: Create pipes for IPC
- `dup2()`: Duplicate file descriptors for redirection
- `waitpid()`: Wait for process state changes
- `kill()`: Send signals to processes
- `chdir()`: Change directory
- `open()`, `close()`: File operations

## Built-in Commands

| Command | Description | Example |
|---------|-------------|---------|
| `cd [dir]` | Change directory | `cd /home/user` |
| `pwd` | Print working directory | `pwd` |
| `jobs` | List all jobs | `jobs` |
| `fg <id>` | Bring job to foreground | `fg 1` |
| `bg <id>` | Resume job in background | `bg 1` |
| `exit` | Exit the shell | `exit` |

## Assignment Requirements Coverage

### ✅ Assignment 1: Plan shell features and parse user input
- Tokenization with quote handling
- Command parsing with operator detection
- Support for pipes, redirections, and background processes

### ✅ Assignment 2: Implement execution of basic commands
- Fork-exec model for command execution
- Built-in command handling
- Error handling for invalid commands

### ✅ Assignment 3: Add process management
- Foreground process execution with waiting
- Background process support with `&`
- Signal handling (SIGCHLD, SIGINT)

### ✅ Assignment 4: Implement piping and redirection
- Multiple command piping with `|`
- Input redirection with `<`
- Output redirection with `>` and `>>`
- Combined redirection and piping

### ✅ Assignment 5: Incorporate job control
- Job tracking with unique IDs
- `jobs` command to list all jobs
- `fg` command to bring jobs to foreground
- `bg` command to resume stopped jobs
- Automatic status updates

## Limitations and Future Enhancements

### Current Limitations
- No command history (up/down arrow keys)
- No tab completion
- No wildcard expansion (`*`, `?`)
- No environment variable expansion
- No command aliasing

### Potential Enhancements
- Add readline library for command history and editing
- Implement wildcard and glob pattern expansion
- Add environment variable support
- Implement shell scripting capability
- Add command aliases and functions
- Improve error messages and debugging

## Testing

### Test Basic Commands
```bash
./myshell
myshell> ls
myshell> pwd
myshell> echo "test"
```

### Test Background Processes
```bash
myshell> sleep 5 &
myshell> jobs
myshell> fg 1
```

### Test Piping
```bash
myshell> ls | wc -l
myshell> cat file.txt | grep "word" | sort
```

### Test Redirection
```bash
myshell> echo "hello" > test.txt
myshell> cat < test.txt
myshell> ls >> output.txt
```

## Troubleshooting

### Shell doesn't compile
- Ensure g++ is installed: `g++ --version`
- Check for C++11 support: `g++ -std=c++11`

### Commands not found
- Check PATH environment variable
- Use absolute paths: `/bin/ls` instead of `ls`

### Background jobs not working
- Verify process with `ps aux | grep <process>`
- Check job status with `jobs` command

## Author
Capstone Project - Custom Shell Implementation

## License
Educational use only - Assignment 2
