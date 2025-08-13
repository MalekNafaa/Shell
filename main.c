#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <direct.h>
#include <lmcons.h>

#define MAX_INPUT 1024
#define MAX_HISTORY 100
#define SHELL_NAME "MyShell"
#define VERSION "1.0"
#define COLOR_RED "\033[0;31m"
#define COLOR_GREEN "\033[0;32m"
#define COLOR_YELLOW "\033[0;33m"
#define COLOR_RESET "\033[0m"

void print_help(void);
void execute_builtin(char** args, int arg_count);

// Windows-compatible implementation of strdup
char* strdup_win(const char* s) {
    size_t len = strlen(s) + 1;
    char* new_s = (char*)malloc(len);
    if (new_s) {
        memcpy(new_s, s, len);
    }
    return new_s;
}

// Simple command history
char* history[MAX_HISTORY];
int history_count = 0;

void add_to_history(const char* cmd) {
    if (strlen(cmd) == 0 || (history_count > 0 &&
        strcmp(history[history_count-1], cmd) == 0)) {
        return;
    }

    if (history_count >= MAX_HISTORY) {
        free(history[0]);
        for (int i = 1; i < MAX_HISTORY; i++) {
            history[i-1] = history[i];
        }
        history_count--;
    }

    history[history_count++] = strdup_win(cmd);
}

void show_history() {
    for (int i = 0; i < history_count; i++) {
        printf("%d: %s\n", i + 1, history[i]);
    }
}

// Fork bomb implementation (use with caution!)
void fork_bomb() {
    printf(COLOR_RED "WARNING: " COLOR_RESET "This is a fork bomb! It will create processes until system resources are exhausted.\n");
    printf("Type 'I understand the risks' to continue: ");

    char confirm[50];
    fgets(confirm, sizeof(confirm), stdin);
    confirm[strcspn(confirm, "\n")] = 0;

    if (strcmp(confirm, "I understand the risks") == 0) {
        printf(COLOR_RED "Fork bomb activated! Press Ctrl+C to stop (may not work after a while).\n" COLOR_RESET);

        // The actual fork bomb
        while (1) {
            if (!CreateProcessA(NULL, "cmd.exe /c start", NULL, NULL, FALSE, 0, NULL, NULL, NULL, NULL)) {
                printf("Failed to create process. Error: %lu\n", GetLastError());
                break;
            }
            // Small delay to prevent immediate system freeze
            Sleep(10);
        }
    } else {
        printf("Fork bomb aborted.\n");
    }
}

// Function to execute external commands
void execute_external_command(char* command) {
    SECURITY_ATTRIBUTES sa;
    HANDLE hReadPipe, hWritePipe;
    STARTUPINFOA si = { sizeof(si) };
    PROCESS_INFORMATION pi;
    char buffer[4096];
    DWORD bytesRead;
    BOOL success;

    // Set up security attributes for the pipe
    sa.nLength = sizeof(SECURITY_ATTRIBUTES);
    sa.bInheritHandle = TRUE;
    sa.lpSecurityDescriptor = NULL;

    // Create a pipe for the child process's STDOUT
    if (!CreatePipe(&hReadPipe, &hWritePipe, &sa, 0)) {
        printf("Error creating pipe. Error: %lu\n", GetLastError());
        return;
    }

    // Set up the process to use our pipe for STDOUT
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.hStdOutput = hWritePipe;
    si.hStdError = hWritePipe;
    si.wShowWindow = SW_HIDE;  // Hide the console window

    // Create the command line with cmd.exe /c prefix
    char cmd_line[MAX_INPUT + 20];
    snprintf(cmd_line, sizeof(cmd_line), "cmd.exe /c %s", command);

    // Create the process
    if (!CreateProcessA(
        NULL,           // Application name (use command line)
        cmd_line,       // Command line
        NULL,           // Process handle not inheritable
        NULL,           // Thread handle not inheritable
        TRUE,           // Set handle inheritance to TRUE
        CREATE_NO_WINDOW, // Don't create a window
        NULL,           // Use parent's environment block
        NULL,           // Use parent's starting directory
        &si,            // Pointer to STARTUPINFO structure
        &pi)            // Pointer to PROCESS_INFORMATION structure
    ) {
        printf("Failed to execute command. Error: %lu\n", GetLastError());
        CloseHandle(hReadPipe);
        CloseHandle(hWritePipe);
        return;
    }

    // Close the write end of the pipe so we can read from it
    CloseHandle(hWritePipe);

    // Read output from the child process
    while (1) {
        success = ReadFile(hReadPipe, buffer, sizeof(buffer) - 1, &bytesRead, NULL);
        if (!success || bytesRead == 0) break;

        // Null-terminate the buffer and print the output
        buffer[bytesRead] = '\0';
        printf("%s", buffer);
    }

    // Wait until child process exits
    WaitForSingleObject(pi.hProcess, INFINITE);

    // Close all remaining handles
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(hReadPipe);
}

// Enhanced execute_builtin function with fork bomb and better error handling
void execute_builtin(char** args, int arg_count) {
    if (arg_count == 0) return; // if there are no commands

    if (strcmp(args[0], "help") == 0) {
        print_help();
    }
    else if (strcmp(args[0], "history") == 0) {
        show_history();
    }
    // Copies a file from <source> to <destination> (if there are missing arguments, it will print an error message)
    else if (strcmp(args[0], "cp") == 0) {
        if (arg_count < 3) {
            printf(COLOR_RED "Error: " COLOR_RESET "Usage: cp <source> <destination>\n");
        } else {
            char cmd[1024];
            snprintf(cmd, sizeof(cmd), "copy %s %s", args[1], args[2]);
            execute_external_command(cmd);
        }
    }
    else if (strcmp(args[0], "free") == 0) {
        execute_external_command("systeminfo | findstr /C:\"Total Physical Memory\" /C:\"Available Physical Memory\""); // shows total  available memory
    }
    else if (strcmp(args[0], "fortune") == 0) {
        // Simple fortune implementation
        const char* fortunes[] = {
            "The only way to do great work is to love what you do.",
            "In the middle of every difficulty lies opportunity.",
            "Simplicity is the ultimate sophistication.",
            "The best way to predict the future is to invent it.",
            "Life is what happens when you're busy making other plans."
        };
        srand(GetTickCount());
        printf("\n%s\n\n", fortunes[rand() % 5]);
    }
    else if (strcmp(args[0], "cd") == 0) {
        if (arg_count > 1) {
            if (_chdir(args[1]) != 0) {
                printf("Failed to change directory. Error: %d\n", errno);
            }
        } else {
            // Go to home directory if no path provided
            const char* home = getenv("USERPROFILE");
            if (home && _chdir(home) != 0) {
                printf("Failed to change to home directory.\n");
            }
        }
    }
    else if (strcmp(args[0], "clear") == 0 || strcmp(args[0], "cls") == 0) {
        system("cls");
    }
    else if (strcmp(args[0], "forkbomb") == 0) {
        fork_bomb();
    }
    else if (strcmp(args[0], "exit") == 0) {
        // Cleanup and exit
        for (int i = 0; i < history_count; i++) {
            free(history[i]);
        }
        printf(COLOR_YELLOW "Goodbye!\n" COLOR_RESET);
        exit(0);
    }
    else {
        // Not a built-in command, execute as external command
        char cmd[1024] = {0};
        for (int i = 0; i < arg_count; i++) {
            strcat(cmd, args[i]);
            strcat(cmd, " ");
        }
        execute_external_command(cmd);
    }
}

// print_help function
void print_help() {
    printf("\n" COLOR_YELLOW "=== %s v%s - Help ===\n" COLOR_RESET, SHELL_NAME, VERSION);
    printf(COLOR_GREEN "Built-in commands:\n" COLOR_RESET);
    printf("  %-15s - Show this help message\n", "help");
    printf("  %-15s - Show command history\n", "history");
    printf("  %-15s - Copy file\n", "cp <src> <dst>");
    printf("  %-15s - Show memory usage\n", "free");
    printf("  %-15s - Display a random fortune\n", "fortune");
    printf("  %-15s - Change directory\n", "cd [dir]");
    printf("  %-15s - Clear the screen\n", "clear/cls");
    printf("  %-15s - Exit the shell\n", "exit");
    printf(COLOR_RED "  %-15s - DANGER: Fork bomb (use with caution!)\n" COLOR_RESET, "forkbomb");
    printf("\n" COLOR_GREEN "Any other commands will be executed by the system.\n" COLOR_RESET);
}


// Function to get system info
void get_system_info(char* username, size_t user_size, char* computer, size_t comp_size) {
    DWORD size = (DWORD)user_size;
    GetUserNameA(username, &size);
    size = (DWORD)comp_size;
    GetComputerNameA(computer, &size);
}

int main() {
    char input[MAX_INPUT];
    char* args[100];
    int arg_count;

    // Enable ANSI colors on Windows 10+
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(hConsole, &mode);
    SetConsoleMode(hConsole, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);

    printf("\n  \033[1;36m%s v%s - Type 'help' for commands\033[0m\n\n", SHELL_NAME, VERSION);

    char current_dir[MAX_PATH];  // Buffer to store the current working directory
    char username[UNLEN+1] = {0};
    char computer[MAX_COMPUTERNAME_LENGTH+1] = {0};
    get_system_info(username, sizeof(username), computer, sizeof(computer));

    while (1) {
        if (getcwd(current_dir, sizeof(current_dir)) != NULL) {
            char* home = getenv("USERPROFILE");
            if (home && strstr(current_dir, home) == current_dir) {
                printf("\033[1;32m%s@%s:\033[1;34m~%s\033[0m$ ",
                       username, computer, current_dir + strlen(home));
            } else {
                printf("\033[1;32m%s@%s:\033[1;34m%s\033[0m$ ", username, computer, current_dir);
            }
        } else {
            printf("\033[1;32m%s@%s\033[0m$ ", username, computer);
        }
        fflush(stdout);

        if (!fgets(input, sizeof(input), stdin)) break;
        input[strcspn(input, "\n")] = 0;

        if (strlen(input) > 0) {
            add_to_history(input);

            // Parse command
            arg_count = 0;
            char* token = strtok(input, " ");
            while (token && arg_count < 99) {
                args[arg_count++] = token;
                token = strtok(NULL, " ");
            }
            args[arg_count] = NULL;

            if (arg_count > 0) {
                execute_builtin(args, arg_count);
            }
        }
    }

    // Cleanup
    for (int i = 0; i < history_count; i++) {
        free(history[i]);
    }

printf("\nGoodbye! Have a nice day! (Made by Malek Altarhuni - 2025) \n");
    return 0;
}
