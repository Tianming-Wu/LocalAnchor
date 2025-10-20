#include <windows.h>
#include <string>
#include <iostream>

int start_process(const std::string& command, const std::string& working_dir = "") {
#ifdef _WIN32
    // Windows 使用 CreateProcess
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));
    
    // 创建可修改的命令字符串
    char cmd_line[1024];
    strncpy(cmd_line, command.c_str(), sizeof(cmd_line) - 1);
    cmd_line[sizeof(cmd_line) - 1] = '\0';
    
    // 创建进程
    BOOL success = CreateProcessA(
        NULL,           // 应用程序名
        cmd_line,       // 命令行
        NULL,           // 进程句柄不可继承
        NULL,           // 线程句柄不可继承
        FALSE,          // 不继承句柄
        0,              // 无创建标志
        NULL,           // 使用父进程环境块
        working_dir.empty() ? NULL : working_dir.c_str(), // 工作目录
        &si,            // STARTUPINFO
        &pi             // PROCESS_INFORMATION
    );
    
    if (!success) {
        std::cerr << "CreateProcess failed: " << GetLastError() << std::endl;
        return -1;
    }
    
    // 等待进程结束
    WaitForSingleObject(pi.hProcess, INFINITE);
    
    DWORD exit_code;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    
    // 关闭句柄
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    
    return exit_code;
#else
    // Linux 使用 fork + exec 的方式
    pid_t pid = fork();
    if (pid == 0) {
        // 子进程
        if (!working_dir.empty() && chdir(working_dir.c_str()) != 0) {
            std::cerr << "Failed to change to directory: " << working_dir << std::endl;
            exit(-1);
        }
        
        // 执行命令
        execl("/bin/sh", "sh", "-c", command.c_str(), nullptr);
        std::cerr << "Failed to execute command: " << command << std::endl;
        exit(-1);
    } else if (pid > 0) {
        // 父进程等待子进程结束
        int status;
        waitpid(pid, &status, 0);
        return WEXITSTATUS(status);
    } else {
        std::cerr << "Failed to fork process" << std::endl;
        return -1;
    }
#endif
}