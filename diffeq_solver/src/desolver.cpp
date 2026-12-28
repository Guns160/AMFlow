#include "apps.hpp"


int main(int argc, const char** argv) {

    if (argc == 2 && std::string(argv[1]) == "--help") {
        desolver::Application::Usage();
        return 0;
    }

    if (argc != 2) {
        desolver::Application::Usage();
        return 1;
    }

    if (const char* v = std::getenv("AMFLOW_VERBOSE")) {
        int lvl = std::atoi(v);
        if (lvl >= 0 && lvl <= 3) desolver::verbosity = static_cast<desolver::Verbosity>(lvl);
    }

    desolver::ScopedTimer timer("total", 0);

    // install message handler
    desolver::mhandler.set_callback([](std::string& msg) {
        std::cout << msg;
    });

    desolver::RunYAMLJob(argv[1]);

    std::cout << std::endl;
    
    return 0;
}
