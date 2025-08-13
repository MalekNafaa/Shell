# Advanced Shell Implementation

## Group Members
- Malek Altarhuni

## Project Structure
```
project-root/
├── CMakeLists.txt    # CMake build configuration
├── main.c           # Main shell implementation
├── text.txt         # Sample text file for testing
└── copied.txt       # Test file for copy operations
```

## Assignment Answers
1. **System Calls Implementation**:
   - `fork()`/`wait()`: Implemented for process creation and synchronization
   - `exec()`: Used for executing external programs
   - `rfork()`: Implemented with resource sharing control
   - `execlp()`: Used for program execution with PATH resolution
   - `forkbomb`: Implemented with safety checks (use with caution)

2. **Key Features**:
   - Custom command prompt with user@host:directory format
   - Built-in commands (help, history, clear, exit, cd, cp)
   - External command execution
   - Command history with up/down arrow support
   - File operations (copy)
   - Colored output for better readability

## Implementation Outline
1. **Shell Core**:
   - Command parsing and tokenization
   - Built-in command handling
   - Process management and execution
   - Input/output redirection

2. **System Calls**:
   - Process creation and management using Windows API
   - File operations (copy, directory listing)
   - Environment variable handling

3. **User Interface**:
   - Colored output for different message types
   - Command history with navigation
   - Help system with command documentation

## Compilation Instructions
1. **Prerequisites**:
   - CMake 3.10 or higher
   - C compiler (MSVC, MinGW, or Clang)
   - Windows 10 or later (for ANSI color support)

2. **Build Steps**:
   ```bash
   mkdir build
   cd build
   cmake ..
   cmake --build . --config Release
   ```

3. **Run**:
   ```bash
   .\Release\untitled8.exe
   ```

## Challenges Faced
1. **Command Output Handling**:
   - Challenge: Capturing and displaying command output in real-time
   - Solution: Implemented custom pipe handling using Windows API's CreatePipe and ReadFile

2. **Cross-Platform Compatibility**:
   - Challenge: Differences between Windows and Unix command syntax
   - Solution: Added command translation layer and Windows-specific implementations

3. **Process Management**:
   - Challenge: Proper cleanup of system resources
   - Solution: Added comprehensive error handling and cleanup routines

4. **User Experience**:
   - Challenge: Making the shell intuitive and user-friendly
   - Solution: Added colored output, command history, and helpful error messages

## Resources Used
1. Microsoft Windows API Documentation
2. GNU C Library Documentation
3. POSIX Standards
4. Stack Overflow (specific implementation questions)

## Known Issues and Limitations
1. **Windows-Specific Implementation**:
   - Some Unix commands may not work natively
   - Workaround: Use Windows equivalents or prefix with `cmd /c`

2. **Error Handling**:
   - Some edge cases in command parsing may cause unexpected behavior
   - Future improvement: Add more robust input validation

3. **Performance**:
   - Large command history may impact performance
   - Future improvement: Implement configurable history size limits

## Example Usage
```bash
# List files
ls
# or
dir

# Change directory
cd path/to/directory

# Copy files
cp source.txt destination.txt

# View command history
history

# Clear screen
clear
# or
cls

# Exit the shell
exit
```

## Future Improvements
1. Add support for command aliases
2. Implement job control (bg, fg, jobs)
3. Add tab completion
4. Support for shell scripting
5. Cross-platform compatibility layer
6. Environment variable expansion
7. Command substitution

## License
This project is licensed under the MIT License - see the LICENSE file for details.
