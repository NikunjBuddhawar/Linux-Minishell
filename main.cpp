#include <algorithm>
#include <cerrno>
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <sstream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

using namespace std;

struct Job
{
    pid_t pid;
    string command;
};

vector<Job> backgroundJobs;

// Splits the entered command into words separated by spaces.
vector<string> splitCommand(const string &command)
{
    vector<string> args;
    stringstream ss(command);
    string word;

    while (ss >> word)
    {
        args.push_back(word);
    }

    return args;
}

// Checks for completed background processes and removes them from the job list.
void reapFinishedJobs()
{
    int status;
    pid_t finishedPid;

    while ((finishedPid = waitpid(-1, &status, WNOHANG)) > 0)
    {
        auto jobIt = find_if(
            backgroundJobs.begin(),
            backgroundJobs.end(),
            [finishedPid](const Job &job)
            {
                return job.pid == finishedPid;
            });

        if (jobIt != backgroundJobs.end())
        {
            cout << "[" << jobIt->pid << "] Done  "
                 << jobIt->command << endl;

            backgroundJobs.erase(jobIt);
        }
    }
}

// Prints all currently running background jobs.
void showJobs()
{
    for (const auto &job : backgroundJobs)
    {
        cout << "[" << job.pid << "] Running  "
             << job.command << endl;
    }
}

// Finds > or >>, stores the output-file settings, and removes them from args.
bool extractOutputRedirection(
    vector<string> &args,
    string &outputFile,
    bool &append)
{
    for (size_t i = 0; i < args.size(); i++)
    {
        if (args[i] == ">" || args[i] == ">>")
        {
            if (i + 1 >= args.size())
            {
                cerr << "minishell: syntax error near unexpected token "
                     << "`newline'" << endl;
                return false;
            }

            outputFile = args[i + 1];
            append = (args[i] == ">>");

            args.erase(args.begin() + i, args.begin() + i + 2);
            break;
        }
    }

    return true;
}

// Checks whether the final argument is &, then removes it from args.
bool extractBackgroundMarker(vector<string> &args)
{
    if (!args.empty() && args.back() == "&")
    {
        args.pop_back();
        return true;
    }

    return false;
}

// Converts C++ strings into the char* array required by execvp().
vector<char *> makeArgv(vector<string> &args)
{
    vector<char *> argv;

    for (auto &arg : args)
    {
        argv.push_back(arg.data());
    }

    argv.push_back(nullptr);
    return argv;
}

// Redirects standard output to a file for the child process.
bool redirectStandardOutput(const string &outputFile, bool append)
{
    int fd = open(
        outputFile.c_str(),
        O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC),
        0644);

    if (fd == -1)
    {
        cerr << "minishell: " << outputFile << ": "
             << strerror(errno) << endl;
        return false;
    }

    if (dup2(fd, STDOUT_FILENO) == -1)
    {
        cerr << "minishell: dup2: " << strerror(errno) << endl;
        close(fd);
        return false;
    }

    close(fd);
    return true;
}

// Runs one foreground pipe: command1 | command2, optionally with > or >>.
void executePipe(
    vector<string> &args,
    vector<string>::iterator pipePos,
    const string &outputFile,
    bool append)
{
    vector<string> leftArgs(args.begin(), pipePos);
    vector<string> rightArgs(pipePos + 1, args.end());

    vector<char *> leftArgv = makeArgv(leftArgs);
    vector<char *> rightArgv = makeArgv(rightArgs);

    int pipefd[2];

    if (pipe(pipefd) == -1)
    {
        cerr << "minishell: pipe: " << strerror(errno) << endl;
        return;
    }

    pid_t leftPid = fork();

    if (leftPid == 0)
    {
        signal(SIGINT, SIG_DFL);

        // Send left-command output into the pipe.
        dup2(pipefd[1], STDOUT_FILENO);

        close(pipefd[0]);
        close(pipefd[1]);

        execvp(leftArgv[0], leftArgv.data());

        cerr << "minishell: " << leftArgs[0] << ": "
             << strerror(errno) << endl;
        _exit(1);
    }

    if (leftPid < 0)
    {
        cerr << "minishell: fork: " << strerror(errno) << endl;
        close(pipefd[0]);
        close(pipefd[1]);
        return;
    }

    pid_t rightPid = fork();

    if (rightPid == 0)
    {
        signal(SIGINT, SIG_DFL);

        // Make the pipe input become this command's standard input.
        dup2(pipefd[0], STDIN_FILENO);

        if (!outputFile.empty() &&
            !redirectStandardOutput(outputFile, append))
        {
            _exit(1);
        }

        close(pipefd[0]);
        close(pipefd[1]);

        execvp(rightArgv[0], rightArgv.data());

        cerr << "minishell: " << rightArgs[0] << ": "
             << strerror(errno) << endl;
        _exit(1);
    }

    if (rightPid < 0)
    {
        cerr << "minishell: fork: " << strerror(errno) << endl;
        close(pipefd[0]);
        close(pipefd[1]);
        waitpid(leftPid, nullptr, 0);
        return;
    }

    // The parent shell does not use either end of the pipe.
    close(pipefd[0]);
    close(pipefd[1]);

    // This pipe currently runs in the foreground.
    waitpid(leftPid, nullptr, 0);
    waitpid(rightPid, nullptr, 0);
}

// Runs a normal external command, with optional output redirection/background mode.
void executeExternalCommand(
    vector<string> &args,
    const string &outputFile,
    bool append,
    bool background,
    const string &originalCommand)
{
    vector<char *> argv = makeArgv(args);

    pid_t pid = fork();

    if (pid == 0)
    {
        signal(SIGINT, SIG_DFL);

        if (!outputFile.empty() &&
            !redirectStandardOutput(outputFile, append))
        {
            _exit(1);
        }

        execvp(argv[0], argv.data());

        cerr << "minishell: " << args[0] << ": "
             << strerror(errno) << endl;
        _exit(1);
    }

    if (pid < 0)
    {
        cerr << "minishell: fork: " << strerror(errno) << endl;
        return;
    }

    if (background)
    {
        backgroundJobs.push_back({pid, originalCommand});

        cout << "[" << pid << "] Running  "
             << originalCommand << endl;
    }
    else
    {
        waitpid(pid, nullptr, 0);
    }
}

// Handles the cd built-in command in the parent shell.
void changeDirectory(const vector<string> &args)
{
    if (args.size() < 2)
    {
        cerr << "minishell: cd: missing argument" << endl;
        return;
    }

    if (chdir(args[1].c_str()) != 0)
    {
        cerr << "minishell: cd: " << strerror(errno) << endl;
    }
}

int main()
{
    string command;

    // Shell ignores Ctrl+C; child commands restore the default behavior.
    signal(SIGINT, SIG_IGN);

    while (true)
    {
        reapFinishedJobs();

        cout << "\033[31mminishell> \033[0m";

        if (!getline(cin, command))
        {
            break;
        }

        // Re-check so `jobs` does not show commands that ended while waiting for input.
        reapFinishedJobs();

        if (command == "exit")
        {
            break;
        }

        vector<string> args = splitCommand(command);

        if (args.empty())
        {
            continue;
        }

        if (args[0] == "jobs")
        {
            showJobs();
            continue;
        }

        string outputFile;
        bool append = false;

        if (!extractOutputRedirection(args, outputFile, append))
        {
            continue;
        }

        bool background = extractBackgroundMarker(args);

        if (args.empty())
        {
            cerr << "minishell: empty command" << endl;
            continue;
        }

        if (args[0] == "cd")
        {
            changeDirectory(args);
            continue;
        }

        auto pipePos = find(args.begin(), args.end(), "|");

        if (pipePos != args.end())
        {
            if (pipePos == args.begin() || pipePos + 1 == args.end())
            {
                cerr << "minishell: invalid pipe command" << endl;
                continue;
            }

            if (find(pipePos + 1, args.end(), "|") != args.end())
            {
                cerr << "minishell: multiple pipes are not supported yet"
                     << endl;
                continue;
            }

            if (background)
            {
                cerr << "minishell: background pipes are not supported yet"
                     << endl;
                continue;
            }

            executePipe(args, pipePos, outputFile, append);
            continue;
        }

        executeExternalCommand(
            args,
            outputFile,
            append,
            background,
            command);
    }

    return 0;
}