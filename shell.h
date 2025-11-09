#ifndef SHELL_H
#define SHELL_H

#include <string>
#include <vector>
#include <map>

// Structure to represent a job
struct Job
{
    int jobId;
    int pid;
    std::string command;
    bool isBackground;
    bool isStopped;
    bool isCompleted;
};

// Structure to represent a command
struct Command
{
    std::vector<std::string> args;
    std::string inputFile;
    std::string outputFile;
    bool appendOutput;
    bool isBackground;
};

// Shell class
class Shell
{
private:
    std::map<int, Job> jobs;
    int nextJobId;
    std::string currentDirectory;
    bool running;

    // Helper methods
    std::vector<std::string> tokenize(const std::string &input);
    std::vector<Command> parseCommands(const std::string &input);
    bool isBuiltInCommand(const std::string &cmd);
    void executeBuiltIn(const Command &cmd);
    void executeCommand(const Command &cmd);
    void executePipeline(const std::vector<Command> &commands);
    void setupRedirection(const Command &cmd);
    void addJob(int pid, const std::string &command, bool isBackground);
    void removeJob(int jobId);
    void updateJobStatus();
    void printJobs();
    void bringToForeground(int jobId);
    void sendToBackground(int jobId);

public:
    Shell();
    void run();
    void displayPrompt();
    void handleSignals();
};

#endif // SHELL_H
