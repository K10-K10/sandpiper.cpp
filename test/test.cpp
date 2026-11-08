#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <unistd.h>
#include <sys/wait.h>

// 文字列を空白で分割してトークン化
std::vector<std::string> tokenize(const std::string& input) {
    std::vector<std::string> tokens;
    std::istringstream stream(input);
    std::string token;
    while (stream >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

// コマンドを実行する
void execute_command(const std::vector<std::string>& args) {
    if (args.empty()) return;

    // 組み込みコマンド: cd
    if (args[0] == "cd") {
        const char* path = args.size() > 1 ? args[1].c_str() : getenv("HOME");
        if (chdir(path) != 0) {
            perror("cd failed");
        }
        return;
    }

    // 組み込みコマンド: exit
    if (args[0] == "exit") {
        exit(0);
    }

    // 外部コマンドの実行
    pid_t pid = fork();
    if (pid == 0) {
        // 子プロセス: execvp 用の char* 配列を構築
        std::vector<char*> c_args;
        for (const auto& arg : args) {
            c_args.push_back(const_cast<char*>(arg.c_str()));
        }
        c_args.push_back(nullptr);

        execvp(c_args[0], c_args.data());
        // execvp が失敗した場合のみここを通る
        perror("execvp failed");
        exit(1);
    } else if (pid > 0) {
        // 親プロセス: 子プロセスの終了を待機
        int status;
        waitpid(pid, &status, 0);
    } else {
        perror("fork failed");
    }
}

int main() {
    std::string line;
    while (true) {
        std::cout << "myshell> " << std::flush;
        if (!std::getline(std::cin, line)) {
            break; // EOF (Ctrl+D)
        }
        auto args = tokenize(line);
        execute_command(args);
    }
    return 0;
}
