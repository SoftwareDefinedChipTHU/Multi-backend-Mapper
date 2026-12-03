#include "cnf.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

int ariadneMctsMain(int argc, char* argv[]);

int main(int argc, char** argv) {
    try {
        bool ilp = false, seen = false;
        std::vector<char*> args{argv[0]};
        for (int i = 1; i < argc; ++i) {
            const std::string option = argv[i];
            if (option == "--ilp" || option.compare(0, 6, "--ilp=") == 0) {
                if (seen) throw std::runtime_error("Duplicate option: --ilp");
                seen = true;
                std::string value;
                if (option == "--ilp") {
                    if (++i == argc) throw std::runtime_error("Missing value: --ilp");
                    value = argv[i];
                } else value = option.substr(6);
                if (value != "0" && value != "1")
                    throw std::runtime_error("--ilp must be 0 (MCTS) or 1 (Gurobi ILP)");
                ilp = value == "1";
            } else args.push_back(argv[i]);
        }
        const int count = static_cast<int>(args.size());
        args.push_back(nullptr);
        return ilp ? ariadne::ilp::runILPBackend(count, args.data())
                   : ariadneMctsMain(count, args.data());
    } catch (const std::exception& e) {
        std::cerr << "[backend] ERROR: " << e.what() << '\n';
        return 1;
    }
}
