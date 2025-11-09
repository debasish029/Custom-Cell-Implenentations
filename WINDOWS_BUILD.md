# Custom Shell - Windows Build Instructions

## Note for Windows Users

This shell is designed for Unix/Linux systems. To run it on Windows, you have several options:

### Option 1: Windows Subsystem for Linux (WSL) - Recommended

1. **Install WSL** (if not already installed):
   ```powershell
   wsl --install
   ```

2. **Open WSL terminal** and navigate to the project:
   ```bash
   cd /mnt/c/Users/bhaba/Desktop/project/capstone
   ```

3. **Compile and run**:
   ```bash
   make
   ./myshell
   ```

### Option 2: MinGW/MSYS2

1. **Install MSYS2** from https://www.msys2.org/

2. **Open MSYS2 terminal** and install g++:
   ```bash
   pacman -S mingw-w64-x86_64-gcc make
   ```

3. **Navigate to project and compile**:
   ```bash
   cd /c/Users/bhaba/Desktop/project/capstone
   make
   ./myshell
   ```

### Option 3: Cygwin

1. **Install Cygwin** from https://www.cygwin.com/
   - During installation, select packages: gcc-g++, make

2. **Open Cygwin terminal**:
   ```bash
   cd /cygdrive/c/Users/bhaba/Desktop/project/capstone
   make
   ./myshell
   ```

### Option 4: Docker (Cross-platform)

1. **Create a Dockerfile** in the project directory:
   ```dockerfile
   FROM gcc:latest
   WORKDIR /app
   COPY . .
   RUN make
   CMD ["./myshell"]
   ```

2. **Build and run**:
   ```powershell
   docker build -t custom-shell .
   docker run -it custom-shell
   ```

### Option 5: Virtual Machine

Run a Linux VM using:
- VirtualBox
- VMware
- Hyper-V

## Why Unix/Linux is Required

The shell uses POSIX system calls that are not available on Windows:
- `fork()` - Process creation
- `execvp()` - Command execution
- `pipe()` - Inter-process communication
- `dup2()` - File descriptor manipulation
- `waitpid()` - Process synchronization
- POSIX signals (SIGCHLD, SIGINT, etc.)

Windows uses a different process model and would require significant code modifications to use Windows APIs (CreateProcess, etc.).

## Recommended Approach

**Use WSL (Option 1)** - It provides:
- Full Linux compatibility
- Native performance
- Easy integration with Windows
- No dual-boot required
- Direct access to Windows files

## Quick Start with WSL

```powershell
# In PowerShell
wsl --install
wsl

# In WSL terminal
cd /mnt/c/Users/bhaba/Desktop/project/capstone
make
./myshell
```

## Testing in WSL

Once in WSL, you can test all features:
```bash
myshell> ls -la
myshell> pwd
myshell> echo "test" > file.txt
myshell> cat file.txt
myshell> ls | grep txt
myshell> sleep 5 &
myshell> jobs
myshell> exit
```
