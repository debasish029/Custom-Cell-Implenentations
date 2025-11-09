#include "shell.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <cstring>

// Global shell pointer for signal handling
Shell *globalShell = nullptr;

// Signal handler for SIGCHLD
void sigchldHandler(int sig)
{
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED | WCONTINUED)) > 0)
    {
        // Update job status in the shell
    }
}

// Signal handler for SIGINT (Ctrl+C)
void sigintHandler(int sig)
{
    std::cout << "\n";
    if (globalShell)
    {
        globalShell->displayPrompt();
    }
}

Shell::Shell() : nextJobId(1), running(true)
{
    char cwd[1024];
    if (getcwd(cwd, sizeof(cwd)) != nullptr)
    {
        currentDirectory = std::string(cwd);
    }
    globalShell = this;
}

void Shell::handleSignals()
{
    signal(SIGCHLD, sigchldHandler);
    signal(SIGINT, sigintHandler);
    signal(SIGTSTP, SIG_IGN); // Ignore Ctrl+Z in shell itself
}

void Shell::displayPrompt()
{
    std::cout << "myshell> " << std::flush;
}

std::vector<std::string> Shell::tokenize(const std::string &input)
{
    std::vector<std::string> tokens;
    std::string token;
    bool inQuotes = false;

    for (size_t i = 0; i < input.length(); i++)
    {
        char c = input[i];

        if (c == '"' || c == '\'')
        {
            inQuotes = !inQuotes;
        }
        else if (std::isspace(c) && !inQuotes)
        {
            if (!token.empty())
            {
                tokens.push_back(token);
                token.clear();
            }
        }
        else
        {
            token += c;
        }
    }

    if (!token.empty())
    {
        tokens.push_back(token);
    }

    return tokens;
}

std::vector<Command> Shell::parseCommands(const std::string &input)
{
    std::vector<Command> commands;
    std::vector<std::string> tokens = tokenize(input);

    if (tokens.empty())
    {
        return commands;
    }

    Command cmd;
    cmd.appendOutput = false;
    cmd.isBackground = false;

    for (size_t i = 0; i < tokens.size(); i++)
    {
        if (tokens[i] == "|")
        {
            // Pipe - save current command and start new one
            if (!cmd.args.empty())
            {
                commands.push_back(cmd);
                cmd = Command();
                cmd.appendOutput = false;
                cmd.isBackground = false;
            }
        }
        else if (tokens[i] == "<")
        {
            // Input redirection
            if (i + 1 < tokens.size())
            {
                cmd.inputFile = tokens[++i];
            }
        }
        else if (tokens[i] == ">")
        {
            // Output redirection
            if (i + 1 < tokens.size())
            {
                cmd.outputFile = tokens[++i];
                cmd.appendOutput = false;
            }
        }
        else if (tokens[i] == ">>")
        {
            // Append output redirection
            if (i + 1 < tokens.size())
            {
                cmd.outputFile = tokens[++i];
                cmd.appendOutput = true;
            }
        }
        else if (tokens[i] == "&")
        {
            // Background process
            cmd.isBackground = true;
        }
        else
        {
            cmd.args.push_back(tokens[i]);
        }
    }

    if (!cmd.args.empty())
    {
        commands.push_back(cmd);
    }

    return commands;
}

bool Shell::isBuiltInCommand(const std::string &cmd)
{
    return cmd == "cd" || cmd == "exit" || cmd == "jobs" ||
           cmd == "fg" || cmd == "bg" || cmd == "pwd";
}

void Shell::executeBuiltIn(const Command &cmd)
{
    const std::string &command = cmd.args[0];

    if (command == "cd")
    {
        if (cmd.args.size() > 1)
        {
            if (chdir(cmd.args[1].c_str()) != 0)
            {
                std::cerr << "cd: " << cmd.args[1] << ": No such file or directory\n";
            }
            else
            {
                char cwd[1024];
                if (getcwd(cwd, sizeof(cwd)) != nullptr)
                {
                    currentDirectory = std::string(cwd);
                }
            }
        }
        else
        {
            // Go to home directory
            const char *home = getenv("HOME");
            if (home && chdir(home) == 0)
            {
                currentDirectory = std::string(home);
            }
        }
    }
    else if (command == "exit")
    {
        running = false;
    }
    else if (command == "jobs")
    {
        updateJobStatus();
        printJobs();
    }
    else if (command == "fg")
    {
        if (cmd.args.size() > 1)
        {
            int jobId = std::stoi(cmd.args[1]);
            bringToForeground(jobId);
        }
        else
        {
            std::cerr << "fg: job id required\n";
        }
    }
    else if (command == "bg")
    {
        if (cmd.args.size() > 1)
        {
            int jobId = std::stoi(cmd.args[1]);
            sendToBackground(jobId);
        }
        else
        {
            std::cerr << "bg: job id required\n";
        }
    }
    else if (command == "pwd")
    {
        std::cout << currentDirectory << "\n";
    }
}

void Shell::setupRedirection(const Command &cmd)
{
    // Input redirection
    if (!cmd.inputFile.empty())
    {
        int fd = open(cmd.inputFile.c_str(), O_RDONLY);
        if (fd < 0)
        {
            std::cerr << "Error: Cannot open input file " << cmd.inputFile << "\n";
            exit(1);
        }
        dup2(fd, STDIN_FILENO);
        close(fd);
    }

    // Output redirection
    if (!cmd.outputFile.empty())
    {
        int flags = O_WRONLY | O_CREAT;
        flags |= cmd.appendOutput ? O_APPEND : O_TRUNC;
        int fd = open(cmd.outputFile.c_str(), flags, 0644);
        if (fd < 0)
        {
            std::cerr << "Error: Cannot open output file " << cmd.outputFile << "\n";
            exit(1);
        }
        dup2(fd, STDOUT_FILENO);
        close(fd);
    }
}

void Shell::executeCommand(const Command &cmd)
{
    if (cmd.args.empty())
        return;

    if (isBuiltInCommand(cmd.args[0]))
    {
        executeBuiltIn(cmd);
        return;
    }

    pid_t pid = fork();

    if (pid < 0)
    {
        std::cerr << "Error: Fork failed\n";
        return;
    }

    if (pid == 0)
    {
        // Child process
        setupRedirection(cmd);

        // Convert args to char* array
        std::vector<char *> argv;
        for (const auto &arg : cmd.args)
        {
            argv.push_back(const_cast<char *>(arg.c_str()));
        }
        argv.push_back(nullptr);

        execvp(argv[0], argv.data());
        std::cerr << "Error: Command not found: " << cmd.args[0] << "\n";
        exit(1);
    }
    else
    {
        // Parent process
        std::string fullCommand;
        for (const auto &arg : cmd.args)
        {
            fullCommand += arg + " ";
        }

        if (cmd.isBackground)
        {
            addJob(pid, fullCommand, true);
            std::cout << "[" << (nextJobId - 1) << "] " << pid << "\n";
        }
        else
        {
            // Foreground process - wait for it
            addJob(pid, fullCommand, false);
            int status;
            waitpid(pid, &status, WUNTRACED);
            removeJob(nextJobId - 1);
        }
    }
}

void Shell::executePipeline(const std::vector<Command> &commands)
{
    if (commands.empty())
        return;

    if (commands.size() == 1)
    {
        executeCommand(commands[0]);
        return;
    }

    int numPipes = commands.size() - 1;
    int pipefds[numPipes][2];

    // Create all pipes
    for (int i = 0; i < numPipes; i++)
    {
        if (pipe(pipefds[i]) < 0)
        {
            std::cerr << "Error: Pipe creation failed\n";
            return;
        }
    }

    std::vector<pid_t> pids;

    for (size_t i = 0; i < commands.size(); i++)
    {
        pid_t pid = fork();

        if (pid < 0)
        {
            std::cerr << "Error: Fork failed\n";
            return;
        }

        if (pid == 0)
        {
            // Child process

            // If not first command, get input from previous pipe
            if (i > 0)
            {
                dup2(pipefds[i - 1][0], STDIN_FILENO);
            }

            // If not last command, send output to next pipe
            if (i < commands.size() - 1)
            {
                dup2(pipefds[i][1], STDOUT_FILENO);
            }

            // Close all pipe file descriptors
            for (int j = 0; j < numPipes; j++)
            {
                close(pipefds[j][0]);
                close(pipefds[j][1]);
            }

            // Setup redirection for this command
            setupRedirection(commands[i]);

            // Execute command
            std::vector<char *> argv;
            for (const auto &arg : commands[i].args)
            {
                argv.push_back(const_cast<char *>(arg.c_str()));
            }
            argv.push_back(nullptr);

            execvp(argv[0], argv.data());
            std::cerr << "Error: Command not found: " << commands[i].args[0] << "\n";
            exit(1);
        }
        else
        {
            pids.push_back(pid);
        }
    }

    // Parent process - close all pipe file descriptors
    for (int i = 0; i < numPipes; i++)
    {
        close(pipefds[i][0]);
        close(pipefds[i][1]);
    }

    // Wait for all child processes
    bool isBackground = commands.back().isBackground;
    if (!isBackground)
    {
        for (pid_t pid : pids)
        {
            int status;
            waitpid(pid, &status, 0);
        }
    }
    else
    {
        std::string fullCommand;
        for (const auto &cmd : commands)
        {
            for (const auto &arg : cmd.args)
            {
                fullCommand += arg + " ";
            }
            fullCommand += "| ";
        }
        addJob(pids[0], fullCommand, true);
        std::cout << "[" << (nextJobId - 1) << "] " << pids[0] << "\n";
    }
}

void Shell::addJob(int pid, const std::string &command, bool isBackground)
{
    Job job;
    job.jobId = nextJobId++;
    job.pid = pid;
    job.command = command;
    job.isBackground = isBackground;
    job.isStopped = false;
    job.isCompleted = false;
    jobs[job.jobId] = job;
}

void Shell::removeJob(int jobId)
{
    jobs.erase(jobId);
}

void Shell::updateJobStatus()
{
    std::vector<int> completedJobs;

    for (auto &pair : jobs)
    {
        int status;
        pid_t result = waitpid(pair.second.pid, &status, WNOHANG | WUNTRACED | WCONTINUED);

        if (result > 0)
        {
            if (WIFEXITED(status) || WIFSIGNALED(status))
            {
                pair.second.isCompleted = true;
                completedJobs.push_back(pair.first);
            }
            else if (WIFSTOPPED(status))
            {
                pair.second.isStopped = true;
            }
            else if (WIFCONTINUED(status))
            {
                pair.second.isStopped = false;
            }
        }
    }

    // Remove completed jobs
    for (int jobId : completedJobs)
    {
        if (jobs[jobId].isBackground)
        {
            std::cout << "[" << jobId << "] Done    " << jobs[jobId].command << "\n";
        }
        removeJob(jobId);
    }
}

void Shell::printJobs()
{
    for (const auto &pair : jobs)
    {
        const Job &job = pair.second;
        std::string status = job.isStopped ? "Stopped" : "Running";
        std::cout << "[" << job.jobId << "] " << status << "  " << job.command << "\n";
    }
}

void Shell::bringToForeground(int jobId)
{
    auto it = jobs.find(jobId);
    if (it == jobs.end())
    {
        std::cerr << "fg: job " << jobId << " not found\n";
        return;
    }

    Job &job = it->second;

    // Send SIGCONT if stopped
    if (job.isStopped)
    {
        kill(job.pid, SIGCONT);
        job.isStopped = false;
    }

    // Wait for the job
    int status;
    waitpid(job.pid, &status, WUNTRACED);

    if (WIFSTOPPED(status))
    {
        job.isStopped = true;
    }
    else
    {
        removeJob(jobId);
    }
}

void Shell::sendToBackground(int jobId)
{
    auto it = jobs.find(jobId);
    if (it == jobs.end())
    {
        std::cerr << "bg: job " << jobId << " not found\n";
        return;
    }

    Job &job = it->second;

    if (job.isStopped)
    {
        kill(job.pid, SIGCONT);
        job.isStopped = false;
        job.isBackground = true;
        std::cout << "[" << job.jobId << "] " << job.command << " &\n";
    }
    else
    {
        std::cerr << "bg: job " << jobId << " is already running\n";
    }
}

void Shell::run()
{
    handleSignals();

    std::cout << "Welcome to MyShell!\n";
    std::cout << "Type 'exit' to quit.\n\n";

    while (running)
    {
        updateJobStatus();
        displayPrompt();

        std::string input;
        if (!std::getline(std::cin, input))
        {
            break;
        }

        // Remove leading/trailing whitespace
        input.erase(0, input.find_first_not_of(" \t\n\r"));
        input.erase(input.find_last_not_of(" \t\n\r") + 1);

        if (input.empty())
        {
            continue;
        }

        // Parse and execute commands
        std::vector<Command> commands = parseCommands(input);
        executePipeline(commands);
    }

    std::cout << "Goodbye!\n";
}
