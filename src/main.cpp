#include "js/interpreter.hpp"
#include "js/lexer.hpp"
#include "js/parser.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

static std::string readFile(const char* path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error(std::string("Could not open file: ") + path);
    }
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

static std::string readStdin() {
    return std::string(std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>());
}

int main(int argc, char* argv[]) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    try {
        const std::string source = (argc >= 2) ? readFile(argv[1]) : readStdin();

        js::Lexer lexer(source);
        auto tokens = lexer.tokenize();
        js::Parser parser(std::move(tokens));
        auto program = parser.parse();
        js::Interpreter interpreter;
        interpreter.execute(*program);
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return 1;
    }
}
