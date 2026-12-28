#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <cerrno>
#include <fcntl.h>
#include <filesystem>

#include "apps.hpp"

#include <mutex>
std::mutex mp_mutex;

#ifdef OPENMP
#include <omp.h>
#endif

namespace desolver {

void RunYAMLJob(const char* arg) {
    std::filesystem::path configPath(arg);
    if (!configPath.is_absolute()) {
        configPath = std::filesystem::absolute(configPath);
    }
    Application::configDir = configPath.parent_path().string();
    const YAML::Node config = YAML::LoadFile(configPath.string());

    std::string job_type;
    if (config["Job"]) job_type = config["Job"].as<std::string>();
    else throw std::invalid_argument("RunYAMLJob: Missing configuration for Job");

    auto it = app_registry.find(job_type);
    if (it == app_registry.end()) {
        std::string message = "Error: Unknown job type '" + job_type + "'. Supported jobs are: ";
        for (const auto& [key, _] : app_registry) {
            message += key + ", ";
        }
        message = message.substr(0, message.size() - 2) + ".";
        throw std::invalid_argument("RunYAMLJob: " + message);
    }

    it->second(config)->RunJob();
}

Application::Application(const YAML::Node& _config) : config(&_config) {
    ParseConfig<int>("WorkingPre", wkpre, 100);
    // ParseConfig<int>("ChopPre", cppre, 20);
    ParseConfig<int>("RationalizePre", ratpre, 100);
    ParseConfig<int>("XOrder", xorder, 100);
    ParseConfig<int>("ExtraXOrder", exorder, 20);
    // ParseConfig<int>("LearnXOrder", lorder, -1);
    // ParseConfig<int>("TestXOrder", torder, 5);
    ParseConfig<int>("RunLength", runleng, 1000);
    ParseConfig<int>("NThread", kernel, 1);

    ParseConfig<int>("Prescription", prescription, 1);

    ParseConfig<std::string>("Variable", var, "eta");
    if ((*config)["Numeric"]) {
        try {
            if ((*config)["Numeric"].IsMap()) {
                for (const auto& it : (*config)["Numeric"]) {
                    std::string key = it.first.as<std::string>();
                    Rational value = Rational(it.second.as<std::string>());
                    numeric[key] = value;
                }
            } else 
                std::cerr << "Error: 'Numeric' should be a map of string to rational." << std::endl;
        } catch (...) {
            std::cerr << "Error: Failed to parse 'Numeric' configuration." << std::endl;
        }
    }

    if (numeric.find("eps") == numeric.end()) {
        std::string epslistpath;
        ParseConfig<std::string>("EpsList", epslistpath, "");
        if (epslistpath.empty()) {
            numeric["eps"] = Rational(1, 1000);
            std::cout << "Warning: 'eps' not found in 'Numeric'. 'eps' in DE and BC if any is set to 1/1000." << std::endl;
        }
    }

    ParseConfig<std::string>("Solution", solutionPath, "solution", true);
    solutionPath = resolvePath(solutionPath);

    DiffEq::exorder = exorder;
    DiffEq::ratpre = ratpre;
    DiffEq::runleng = runleng;
    DiffEq::prescription = prescription;
    DiffEq::filter = true; // filter behaviors by default
    DiffEq::shiftorder = 10; // default shift order for removing leading zeros in behaviors
    if (exorder == -1) {
        DiffEq::filter = false; // disable filtering if exorder is -1
        DiffEq::exorder = 20; // set to default value for internal use
    }

    return ;
}

void Application::Usage() {
    std::cerr << "Usage: desolver <config-file>\n";
    std::cerr << "Check examples to see config file format.\n";
    exit(0);
}

std::string Application::resolvePath(const std::string& path) {
    if (path.empty()) return path;
    
    std::filesystem::path filePath(path);
    // If path is already absolute, return as is
    if (filePath.is_absolute()) return path;

    // If config directory is available, resolve relative path against it
    if (!configDir.empty()) {
        std::filesystem::path basePath(configDir);
        std::filesystem::path resolvedPath = basePath / filePath;
        return resolvedPath.string();
    }
    
    // Fallback: convert to absolute path relative to current working directory
    return std::filesystem::absolute(filePath).string();
}

void Application::Settings(std::ostream& os) {
    os << "Config Directory: " << configDir << "\n\n";

    os << "WorkingPre: " << wkpre << ", "
        // << "ChopPre: " << cppre << ", "
        << "RationalizePre: " << ratpre << ", "
        << "XOrder: " << xorder << ", "
        << "ExtraXOrder: " << exorder << ", "
        // << "LearnXOrder: " << lorder << ", "
        // << "TestXOrder: " << torder << ", "
        << "RunLength: " << runleng << ", "
        << "NThread: " << kernel << "\n";

    return ;
}

void Application::CheckInput(size_t a, size_t b, int type) {
    if (a != b) {
        if (type == 0) {
            std::cerr << "Error: Number of MIs in differential equation (" << a 
                << ") does not match that in boundary conditions (" << b << ")." << std::endl;
        } else if (type == 1) {
            std::cerr << "Error: Number of regions (" << a 
                << ") does not match that in boundary conditions (" << b << ")." << std::endl;
        } else if (type == 2) {
            std::cerr << "Error: Number of epsilons (" << a 
                << ") does not match size of boundary expansions (" << b << ")." << std::endl;
        } else {
            std::cerr << "Error: Mismatched input sizes: " << a << " and " << b << "." << std::endl;
        }
        throw std::invalid_argument("CheckInput: Input size mismatch.");
    }
    return ;
}

// compute AMFlow for one or multiple epsilons
class AMFlow : public Application {
public:
    using Application::Application;
    void RunJob() override ;
};

const bool register_amflow = []() {
    app_registry["AMFlow"] = [](const YAML::Node& config) {
        return std::make_unique<AMFlow>(config);
    };
    return true;
}();

void AMFlow::RunJob() {
    std::cout << "Starting AMFlow job...\n";
    set_global_precision(wkpre);

    // default to use fork version, no need for OpenMP. 
    // However, use OpenMP parallel version for share_amflow_cpp because when called from Mathematica, 
    // fork processes can not output to front end and can not be killed by front end.
    int method = 0, parallel = 0; 
    std::string direction;
    ParseConfig<int>("Method", method, 0);
    ParseConfig<int>("Parallel", parallel, 0);
    ParseConfig<std::string>("Direction", direction, "NegIm");
    std::ofstream solfile(solutionPath);
    if (!solfile) throw std::runtime_error("AMFlow: Error opening file: " + solutionPath);

    // for multiple epsilon values, pattern_s contain eps as symbol and bexp_s is 4 fold nested vector of string
    auto pattern_s = read_from_file<std::vector<std::string>>("Pattern");
    auto bexp_s = read_from_file<std::vector<std::vector<std::vector<std::vector<std::string>>>>>("BoundaryExpansion");
    auto diffeq_s = read_from_file<std::vector<std::vector<std::string>>>("DiffEq");
    auto eps_s = read_from_file<std::vector<std::string>>("EpsList"); // ignores single eps in numeric

    Settings();
    std::cout << "Direction: " << direction << "\n\n";

    // Check and parse inputs
    CheckInput(eps_s.size(), bexp_s.size(), 2);
    for (size_t i = 0; i < bexp_s.size(); i++) {
        CheckInput(pattern_s.size(), bexp_s[i].size(), 1);
        for (size_t j = 0; j < bexp_s[i].size(); j++) CheckInput(diffeq_s.size(), bexp_s[i][j].size(), 0);
    }

    // Parallel AMFlow using OpenMP or forked processes
#ifdef OPENMP
    if (parallel == 0) {
        int max_threads = kernel > 0 ? kernel : 1;
        int num_eps = static_cast<int>(eps_s.size());
        std::cout << "Running AMFlow for " << num_eps << " epsilon values using OpenMP threads." << std::endl;
        std::cout << "Epsilons: ";
        for (auto& e : eps_s) std::cout << e << " ";
        std::cout << "\n\n";

        std::vector<std::vector<Complex>> results(num_eps);
        if (num_eps == 1 || max_threads == 1) {
            omp_set_num_threads(max_threads);
            for (int p = 0; p < num_eps; ++p) {
                set_precision(wkpre);
                std::unordered_map<std::string, Rational> numeric_copy = numeric;
                numeric_copy["eps"] = Rational(eps_s[p]);
                std::cout << "[Thread 0] Epsilon: " << eps_s[p] << " starting...\n";

                auto patterns = parse_pattern(pattern_s, numeric_copy);
                auto boundaryexpansions = parse_bexp(bexp_s[p], wkpre);
                auto solver_ptr = setupDE(diffeq_s, numeric_copy, var, wkpre, xorder);
                results[p] = solver_ptr->amflow(patterns, boundaryexpansions, direction, method);
                std::cout << "[Thread 0] Finished for epsilon " << eps_s[p] << "\n";
            }
        } else {
            #pragma omp parallel for schedule(dynamic) num_threads(std::min(max_threads, num_eps))
            for (int p = 0; p < num_eps; ++p) {
                set_precision(wkpre);
                std::unordered_map<std::string, Rational> numeric_copy = numeric;
                numeric_copy["eps"] = Rational(eps_s[p]);
                {
                    std::lock_guard<std::mutex> lock(mp_mutex);
                    std::cout << "[Thread " << omp_get_thread_num() << "] Epsilon: " << eps_s[p] << " starting...\n";
                }

                auto patterns = parse_pattern(pattern_s, numeric_copy);
                auto boundaryexpansions = parse_bexp(bexp_s[p], wkpre);

                auto solver_ptr = setupDE(diffeq_s, numeric_copy, var, wkpre, xorder);

                results[p] = solver_ptr->amflow(patterns, boundaryexpansions, direction, method);
                {
                    std::lock_guard<std::mutex> lock(mp_mutex);
                    std::cout << "[Thread " << omp_get_thread_num() << "] Finished for epsilon " << eps_s[p] << "\n";
                }
            }
        }

        // Write results to file
        solfile << std::setprecision(wkpre) << std::scientific;
        printNested(solfile, results);
    } else 
#endif
    {
        // Spawn child processes
        int num_processes;
        if (kernel > 0) num_processes = std::min(kernel, static_cast<int>(eps_s.size()));
        else if (kernel == 0) num_processes = eps_s.size();
        else num_processes = 1;
        // distribute epsilons evenly among processes
        std::vector<std::vector<int>> chunk(num_processes);
        for (size_t i = 0; i < eps_s.size(); i++) {
            chunk[i % num_processes].push_back(i);
        }

        std::cout << "Spawning " << num_processes << " child processes for AMFlow computation." << std::endl;
        std::cout << "Epsilons: ";
        for (auto & eps: eps_s) std::cout << eps << " ";
        std::cout << "\n\n";

        std::vector<pid_t> pids;
        for (int p = 0; p < num_processes; ++p) {
            pid_t pid = fork();
            if (pid < 0) {
                std::string message = "AMFlow: failed to fork: " + std::string(strerror(errno));
                throw std::runtime_error(message);
            }
            if (pid == 0) {
                for (size_t c = 0; c < chunk[p].size(); ++c) {
                    int idx = chunk[p][c];
                    std::unordered_map<std::string, Rational> numeric_copy = numeric;
                    numeric_copy["eps"] = Rational(eps_s[idx]);
                    std::cout << "[Child " << p << "] Epsilon: " << eps_s[idx] << " starting...\n";

                    auto patterns = parse_pattern(pattern_s, numeric_copy);
                    auto boundaryexpansions = parse_bexp(bexp_s[idx], wkpre);

                    auto solver_ptr = setupDE(diffeq_s, numeric_copy, var, wkpre, xorder);

                    auto res_single = solver_ptr->amflow(patterns, boundaryexpansions, direction, method);
                    std::cout << "[Child " << p << "] Epsilon: " << eps_s[idx] << " finished computation.\n";

                    std::ofstream solfile_single(solutionPath + "." + std::to_string(idx));
                    if (!solfile_single) {
                        std::cerr << "[Child " << p << "] Error opening file: " << solutionPath + "." + std::to_string(idx) << "\n";
                        _exit(1);
                    }

                    // std::cout << "[Child " << p << "] Epsilon: " << eps_s[idx] << " finding poles...\n";
                    // solver_ptr->get_poles();
                    // std::cout << "[Child " << p << "] Epsilon: " << eps_s[idx] << " printing poles to file...\n";
                    // solver_ptr->print_poles(solfile_single);

                    // write results to file, later thread masters->values in Mathematica
                    solfile_single << std::setprecision(wkpre) << std::scientific;
                    printNested(solfile_single, res_single);
                    solfile_single.close();
                }

                _exit(0);
            } else {
                // parent process
                pids.push_back(pid);
            }
        }

        for (pid_t pid : pids) {
            int status;
            if (waitpid(pid, &status, 0) < 0) {
                std::string message = "AMFlow: waitpid failed: " + std::string(strerror(errno));
                throw std::runtime_error(message);
            }
        }

        // collect results from child processes
        std::vector<std::string> res;
        std::ifstream infile;
        for (size_t p = 0; p < eps_s.size(); ++p) {
            infile.open(solutionPath + "." + std::to_string(p));
            if (!infile) {
                std::string message = "AMFlow: failed to open result file: " + solutionPath + "." + std::to_string(p);
                throw std::runtime_error(message);
            }
            std::string content((std::istreambuf_iterator<char>(infile)), std::istreambuf_iterator<char>());
            res.push_back(content);
            infile.close();
            // optionally delete the temporary file
            std::filesystem::remove(solutionPath + "." + std::to_string(p));
        }

        printNested(solfile, res);
    }

    return;
};

// compute regular expansion for one epsilon
class RegularExpansion : public Application {
public:
    using Application::Application;
    void RunJob() override;
};

const bool register_regular_expansion = []() {
    app_registry["RegularExpansion"] = [](const YAML::Node& config) {
        return std::make_unique<RegularExpansion>(config);
    };
    return true;
}();

void RegularExpansion::RunJob() {
    std::cout << "Starting RegularExpansion job...\n";
    set_global_precision(wkpre);
    
    std::string expansionpoint, estimationpoint;
    ParseConfig<std::string>("ExpansionPoint", expansionpoint, "", true);
    ParseConfig<std::string>("EstimationPoint", estimationpoint, "");
    std::ofstream solfile(solutionPath);
    if (!solfile) throw std::runtime_error("RegularExpansion: Error opening file: " + solutionPath);

    auto bv_s = read_from_file<std::vector<std::string>>("BoundaryValue");
    auto diffeq_s = read_from_file<std::vector<std::vector<std::string>>>("DiffEq");
    
    // Check and parse inputs
    CheckInput(diffeq_s.size(), bv_s.size(), 0);
    auto boundaryvalue = parse_bc(bv_s, wkpre);

    Settings();
    std::cout << "Expansion Point: " << expansionpoint << ", ";
    if (!estimationpoint.empty()) std::cout << "Estimation Point: " << estimationpoint;
    std::cout << "\n\n";

    auto solver_ptr = setupDE(diffeq_s, numeric, var, wkpre, xorder);

    RegSer series;
    solver_ptr->regular_expansion(parse_point(expansionpoint, wkpre), boundaryvalue, series);

    solfile << std::setprecision(wkpre) << std::scientific;
    if (!estimationpoint.empty()) {
        std::vector<Complex> est_values;
        series.sum(parse_point(estimationpoint, wkpre), est_values);
        printNested(solfile, est_values);
    } else {
        print_regser(series, solfile, true);
    }
    return ;
};

// run through regular points with init and end points
class RegularRun : public Application {
public:
    using Application::Application;
    void RunJob() override;
};

const bool register_regular_run = []() {
    app_registry["RegularRun"] = [](const YAML::Node& config) {
        return std::make_unique<RegularRun>(config);
    };
    return true;
}();

void RegularRun::RunJob() {
    std::cout << "Starting RegularRun job...\n";
    set_global_precision(wkpre);

    std::string startpoint, endpoint;
    ParseConfig<std::string>("StartPoint", startpoint, "", true);
    ParseConfig<std::string>("EndPoint", endpoint, "", true);
    std::ofstream solfile(solutionPath);
    if (!solfile) throw std::runtime_error("RegularRun: Error opening file: " + solutionPath);

    auto bv_s = read_from_file<std::vector<std::string>>("BoundaryValue");
    auto diffeq_s = read_from_file<std::vector<std::vector<std::string>>>("DiffEq");

    // Check and parse inputs
    CheckInput(diffeq_s.size(), bv_s.size(), 0);
    auto boundaryvalue = parse_bc(bv_s, wkpre);

    Settings();
    std::cout << "Start Point: " << startpoint << ", ";
    std::cout << "End Point: " << endpoint << "\n\n";

    auto solver_ptr = setupDE(diffeq_s, numeric, var, wkpre, xorder);

    solver_ptr->get_poles();
    auto run_points = solver_ptr->run_segment(parse_point(startpoint, wkpre), parse_point(endpoint, wkpre));
    if (run_points.empty()) {
        throw std::runtime_error("RegularRun: Singularities encountered in between, cannot perform regular run.");
    }
    solver_ptr->regular_run(run_points, boundaryvalue);

    solfile << std::setprecision(wkpre) << std::scientific;
    printNested(solfile, boundaryvalue);
    return ;
};

// compute regular expansion by matching
class RegularMatching : public Application {
public:
    using Application::Application;
    void RunJob() override;
};

const bool register_regular_matching = []() {
    app_registry["RegularMatching"] = [](const YAML::Node& config) {
        return std::make_unique<RegularMatching>(config);
    };
    return true;
}();

void RegularMatching::RunJob() {
    std::cout << "Starting RegularMatching job...\n";
    set_global_precision(wkpre);
    
    std::string expansionpoint, boundarypoint, estimationpoint;
    ParseConfig<std::string>("ExpansionPoint", expansionpoint, "", true);
    ParseConfig<std::string>("BoundaryPoint", boundarypoint, "", true);
    ParseConfig<std::string>("EstimationPoint", estimationpoint, "");
    std::ofstream solfile(solutionPath);
    if (!solfile) throw std::runtime_error("RegularMatching: Error opening file: " + solutionPath);

    auto bv_s = read_from_file<std::vector<std::string>>("BoundaryValue");
    auto diffeq_s = read_from_file<std::vector<std::vector<std::string>>>("DiffEq");
    
    // Check and parse inputs
    CheckInput(diffeq_s.size(), bv_s.size(), 0);
    auto boundaryvalue = parse_bc(bv_s, wkpre);

    Settings();
    std::cout << "Expansion Point: " << expansionpoint << ", ";
    std::cout << "Boundary Point: " << boundarypoint << ", ";
    if (!estimationpoint.empty()) std::cout << "Estimation Point: " << estimationpoint;
    std::cout << "\n\n";

    auto solver_ptr = setupDE(diffeq_s, numeric, var, wkpre, xorder);

    RegSer series;
    solver_ptr->regular_expansion(parse_point(expansionpoint, wkpre), parse_point(boundarypoint, wkpre), boundaryvalue, series);

    solfile << std::setprecision(wkpre) << std::scientific;
    if (!estimationpoint.empty()) {
        std::vector<Complex> est_values;
        series.sum(parse_point(estimationpoint, wkpre), est_values);
        printNested(solfile, est_values);
    } else {
        print_regser(series, solfile, true);
    }
    return ;
};

// run through regular points by matching
class MatchingRun : public Application {
public:
    using Application::Application;
    void RunJob() override;
};

const bool register_matching_run = []() {
    app_registry["MatchingRun"] = [](const YAML::Node& config) {
        return std::make_unique<MatchingRun>(config);
    };
    return true;
}();

void MatchingRun::RunJob() {
    std::cout << "Starting MatchingRun job...\n";
    set_global_precision(wkpre);

    std::string startpoint, endpoint, polesPath;
    ParseConfig<std::string>("StartPoint", startpoint, "", true);
    ParseConfig<std::string>("EndPoint", endpoint, "", true);
    ParseConfig<std::string>("Poles", polesPath, "");
    std::ofstream solfile(solutionPath);
    if (!solfile) throw std::runtime_error("MatchingRun: Error opening file: " + solutionPath);

    auto bv_s = read_from_file<std::vector<std::string>>("BoundaryValue");
    auto diffeq_s = read_from_file<std::vector<std::vector<std::string>>>("DiffEq");

    // Check and parse inputs
    CheckInput(diffeq_s.size(), bv_s.size(), 0);
    auto boundaryvalue = parse_bc(bv_s, wkpre);

    Method method = Method::All;
    std::vector<Complex> poles_phy;
    if (!polesPath.empty()) {
        method = Method::Input;
        auto poles_s = read_from_file<std::vector<std::string>>("Poles");
        poles_phy = parse_bc(poles_s, wkpre);
    }

    Settings();
    std::cout << "Start Point: " << startpoint << ", ";
    std::cout << "End Point: " << endpoint << "\n\n";

    auto solver_ptr = setupDE(diffeq_s, numeric, var, wkpre, xorder);

    solver_ptr->get_poles();
    auto segments = solver_ptr->run_interval(parse_point(startpoint, wkpre), parse_point(endpoint, wkpre), method, poles_phy);
    if (segments.empty()) {
        throw std::runtime_error("MatchingRun: Singularities encountered in between, cannot perform regular run by matching.");
    }
    solver_ptr->regular_run(segments, boundaryvalue);

    solfile << std::setprecision(wkpre) << std::scientific;
    printNested(solfile, boundaryvalue);
    return ;
};

// find the behavior at a point
class FindBehavior : public Application {
public:
    using Application::Application;
    void RunJob() override;
};

const bool register_find_behavior = []() {
    app_registry["FindBehavior"] = [](const YAML::Node& config) {
        return std::make_unique<FindBehavior>(config);
    };
    return true;
}();

void FindBehavior::RunJob() {
    std::cout << "Starting FindBehavior job...\n";
    set_global_precision(wkpre);

    std::string expansionpoint;
    ParseConfig<std::string>("ExpansionPoint", expansionpoint, "", true);
    std::ofstream solfile(solutionPath);
    if (!solfile) throw std::runtime_error("FindBehavior: Error opening file: " + solutionPath);

    auto diffeq_s = read_from_file<std::vector<std::vector<std::string>>>("DiffEq");

    Settings();
    std::cout << "Expansion Point: " << expansionpoint << "\n\n";

    auto solver_ptr = setupDE(diffeq_s, numeric, var, wkpre, xorder);

    auto behaviors = solver_ptr->find_behavior(expansionpoint);

    print_behavior(behaviors, solfile);
    return ;
};

// compute singular expansion by matching
class SingularMatching : public Application {
public:
    using Application::Application;
    void RunJob() override;
};

const bool register_singular_matching = []() {
    app_registry["SingularMatching"] = [](const YAML::Node& config) {
        return std::make_unique<SingularMatching>(config);
    };
    return true;
}();

void SingularMatching::RunJob() {
    std::cout << "Starting SingularMatching job...\n";
    set_global_precision(wkpre);

    std::string expansionpoint, boundarypoint, estimationpoint;
    ParseConfig<std::string>("ExpansionPoint", expansionpoint, "", true);
    ParseConfig<std::string>("BoundaryPoint", boundarypoint, "", true);
    ParseConfig<std::string>("EstimationPoint", estimationpoint, "");
    int prescription;
    ParseConfig<int>("Prescription", prescription, 1);
    std::ofstream solfile(solutionPath);
    if (!solfile) throw std::runtime_error("SingularMatching: Error opening file: " + solutionPath);

    auto bv_s = read_from_file<std::vector<std::string>>("BoundaryValue");
    auto diffeq_s = read_from_file<std::vector<std::vector<std::string>>>("DiffEq");

    // Check and parse inputs
    CheckInput(diffeq_s.size(), bv_s.size(), 0);
    auto boundaryvalue = parse_bc(bv_s, wkpre);

    Settings();
    std::cout << "Expansion Point: " << expansionpoint << ", ";
    std::cout << "Boundary Point: " << boundarypoint << ", ";
    if (!estimationpoint.empty()) std::cout << "Estimation Point: " << estimationpoint << ", ";
    if (prescription != 1) std::cout << "Prescription: " << prescription;
    std::cout << "\n\n";

    auto solver_ptr = setupDE(diffeq_s, numeric, var, wkpre, xorder);

    AsySer series;
    solver_ptr->singular_expansion(expansionpoint, parse_point(boundarypoint, wkpre), boundaryvalue, series);

    solfile << std::setprecision(wkpre) << std::scientific;
    if (!estimationpoint.empty()) {
        std::vector<Complex> est_values;
        series.sum(parse_point(estimationpoint, wkpre), est_values, prescription);
        printNested(solfile, est_values);
    } else {
        print_asyser(series, solfile, true);
    }    
    return ;
};

// determine the boundary order for given patterns
class BoundaryOrder : public Application {
public:
    using Application::Application;
    void RunJob() override;
};

const bool register_boundary_order = []() {
    app_registry["BoundaryOrder"] = [](const YAML::Node& config) {
        return std::make_unique<BoundaryOrder>(config);
    };
    return true;
}();

void BoundaryOrder::RunJob() {
    std::cout << "Starting BoundaryOrder job...\n";
    set_global_precision(wkpre);

    std::string expansionpoint;
    ParseConfig<std::string>("ExpansionPoint", expansionpoint, "0");
    std::ofstream solfile(solutionPath);
    if (!solfile) throw std::runtime_error("BoundaryOrder: Error opening file: " + solutionPath);
    
    auto pattern_s = read_from_file<std::vector<std::vector<std::string>>>("Pattern");
    auto diffeq_s = read_from_file<std::vector<std::vector<std::string>>>("DiffEq");

    // Check and parse inputs
    for (size_t i = 0; i < pattern_s.size(); i++) CheckInput(diffeq_s.size(), pattern_s[i].size(), 0);
    std::vector<std::vector<Rational>> patterns(pattern_s.size());
    for (size_t i = 0; i < pattern_s.size(); i++) patterns[i] = parse_pattern(pattern_s[i], numeric);

    Settings();
    std::cout << "Expansion Point: " << expansionpoint << "\n\n";

    auto solver_ptr = setupDE(diffeq_s, numeric, var, wkpre, xorder);

    auto res = solver_ptr->determine_boundary_order(expansionpoint, patterns);

    printNested(solfile, res);
    return ;
};

// compute singular expansion for one epsilon
class SingularExpansion : public Application {
public:
    using Application::Application;
    void RunJob() override;
};

const bool register_singular_expansion = []() {
    app_registry["SingularExpansion"] = [](const YAML::Node& config) {
        return std::make_unique<SingularExpansion>(config);
    };
    return true;
}();

void SingularExpansion::RunJob() {
    std::cout << "Starting SingularExpansion job...\n";
    set_global_precision(wkpre);

    std::string expansionpoint, estimationpoint;
    ParseConfig<std::string>("ExpansionPoint", expansionpoint, "", true);
    ParseConfig<std::string>("EstimationPoint", estimationpoint, "");
    int prescription;
    ParseConfig<int>("Prescription", prescription, 1);
    std::ofstream solfile(solutionPath);
    if (!solfile) throw std::runtime_error("SingularExpansion: Error opening file: " + solutionPath);

    auto diffeq_s = read_from_file<std::vector<std::vector<std::string>>>("DiffEq");
    auto pattern_s = read_from_file<std::vector<std::string>>("Pattern");
    auto bexp_s = read_from_file<std::vector<std::vector<std::vector<std::string>>>>("BoundaryExpansion");

    // Check and parse inputs
    CheckInput(pattern_s.size(), bexp_s.size(), 1);
    for (size_t i = 0; i < bexp_s.size(); i++) CheckInput(diffeq_s.size(), bexp_s[i].size(), 0);
    auto patterns = parse_pattern(pattern_s, numeric);
    auto bcs = parse_bexp(bexp_s, wkpre);

    Settings();
    std::cout << "Expansion Point: " << expansionpoint << ", ";
    if (!estimationpoint.empty()) std::cout << "Estimation Point: " << estimationpoint << ", ";
    if (prescription != 1) std::cout << "Prescription: " << prescription;
    std::cout << "\n\n";

    auto solver_ptr = setupDE(diffeq_s, numeric, var, wkpre, xorder);

    AsySer series;
    solver_ptr->singular_expansion(expansionpoint, patterns, bcs, series);

    solfile << std::setprecision(wkpre) << std::scientific;
    if (!estimationpoint.empty()) {
        std::vector<Complex> est_values;
        series.sum(parse_point(estimationpoint, wkpre), est_values, prescription);
        printNested(solfile, est_values);
    } else {
        print_asyser(series, solfile, true);
    }    
    return ;
};

// determine input order for singular general
class InputOrder : public Application {
public:
    using Application::Application;
    void RunJob() override;
};

const bool register_input_order = []() {
    app_registry["InputOrder"] = [](const YAML::Node& config) {
        return std::make_unique<InputOrder>(config);
    };
    return true;
}();

void InputOrder::RunJob() {
    std::cout << "Starting InputOrder job...\n";
    set_global_precision(wkpre);

    std::string expansionpoint;
    ParseConfig<std::string>("ExpansionPoint", expansionpoint, "0");
    std::ofstream solfile(solutionPath);
    if (!solfile) throw std::runtime_error("InputOrder: Error opening file: " + solutionPath);
    
    auto diffeq_s = read_from_file<std::vector<std::vector<std::string>>>("DiffEq");

    Settings();
    std::cout << "Expansion Point: " << expansionpoint << "\n\n";

    auto solver_ptr = setupDE(diffeq_s, numeric, var, wkpre, xorder);

    auto res = solver_ptr->determine_input_order(expansionpoint);

    printNested(solfile, res);
    return ;
};

// compute singular expansion by general asymptotic boundary conditions
class SingularGeneral : public Application {
public:
    using Application::Application;
    void RunJob() override;
};

const bool register_singular_general = []() {
    app_registry["SingularGeneral"] = [](const YAML::Node& config) {
        return std::make_unique<SingularGeneral>(config);
    };
    return true;
}();

void SingularGeneral::RunJob() {
    std::cout << "Starting SingularGeneral job...\n";
    set_global_precision(wkpre);

    std::string expansionpoint, estimationpoint;
    ParseConfig<std::string>("ExpansionPoint", expansionpoint, "", true);
    ParseConfig<std::string>("EstimationPoint", estimationpoint, "");
    int prescription;
    ParseConfig<int>("Prescription", prescription, 1);
    std::ofstream solfile(solutionPath);
    if (!solfile) throw std::runtime_error("SingularGeneral: Error opening file: " + solutionPath);

    auto diffeq_s = read_from_file<std::vector<std::vector<std::string>>>("DiffEq");
    auto pattern_s = read_from_file<std::vector<std::string>>("Pattern");
    auto bexp_s = read_from_file<std::vector<std::vector<std::vector<std::string>>>>("BoundaryExpansion");

    // Check and parse inputs
    CheckInput(pattern_s.size(), bexp_s.size(), 1);
    for (size_t i = 0; i < bexp_s.size(); i++) CheckInput(diffeq_s.size(), bexp_s[i].size(), 0);
    auto patterns = parse_pattern(pattern_s, numeric);
    auto bcs = parse_general_bexp(bexp_s, wkpre);
    
    Settings();
    std::cout << "Expansion Point: " << expansionpoint << ", ";
    if (!estimationpoint.empty()) std::cout << "Estimation Point: " << estimationpoint << ", ";
    if (prescription != 1) std::cout << "Prescription: " << prescription;
    std::cout << "\n\n";

    auto solver_ptr = setupDE(diffeq_s, numeric, var, wkpre, xorder);

    AsySer series;
    solver_ptr->singular_expansion(expansionpoint, patterns, bcs, series);

    solfile << std::setprecision(wkpre) << std::scientific;
    if (!estimationpoint.empty()) {
        std::vector<Complex> est_values;
        series.sum(parse_point(estimationpoint, wkpre), est_values, prescription);
        printNested(solfile, est_values);
    } else {
        print_asyser(series, solfile, true);
    }    
    return ;
};

#ifdef QUAD
// run through regular points with init and end points using QuadSolver
class RegularRunQuad : public Application {
public:
    using Application::Application;
    void RunJob() override;
};

const bool register_regular_run_quad = []() {
    app_registry["RegularRunQuad"] = [](const YAML::Node& config) {
        return std::make_unique<RegularRunQuad>(config);
    };
    return true;
}();

void RegularRunQuad::RunJob() {
    std::cout << "Starting RegularRunQuad job...\n";
    set_global_precision(wkpre);

    std::string startpoint, endpoint;
    ParseConfig<std::string>("StartPoint", startpoint, "", true);
    ParseConfig<std::string>("EndPoint", endpoint, "", true);
    std::ofstream solfile(solutionPath);
    if (!solfile) throw std::runtime_error("RegularRunQuad: Error opening file: " + solutionPath);

    auto bv_s = read_from_file<std::vector<std::string>>("BoundaryValue");
    auto diffeq_s = read_from_file<std::vector<std::vector<std::string>>>("DiffEq");

    // Check and parse inputs
    CheckInput(diffeq_s.size(), bv_s.size(), 0);
    auto boundaryvalue = parse_bc(bv_s, wkpre);

    Settings();
    std::cout << "Start Point: " << startpoint << ", ";
    std::cout << "End Point: " << endpoint << "\n\n";

    auto solver_ptr = std::make_unique<QuadSolver>(diffeq_s, numeric, var, wkpre, xorder);

    solver_ptr->get_poles();
    auto run_points = solver_ptr->run_segment(parse_point(startpoint, wkpre), parse_point(endpoint, wkpre));
    if (run_points.empty()) {
        throw std::runtime_error("RegularRunQuad: Singularities encountered in between, cannot perform regular run.");
    }

    std::vector<QuadC> run_points_quad(run_points.size());
    for (size_t i = 0; i < run_points.size(); i++) run_points_quad[i] = static_cast<QuadC>(run_points[i].str(36));
    std::vector<QuadC> boundaryvalue_quad(boundaryvalue.size());
    for (size_t i = 0; i < boundaryvalue.size(); i++) boundaryvalue_quad[i] = static_cast<QuadC>(boundaryvalue[i].str(36));
    solver_ptr->regular_run(run_points_quad, boundaryvalue_quad);
    for (size_t i = 0; i < boundaryvalue.size(); i++) boundaryvalue[i] = static_cast<Complex>(boundaryvalue_quad[i].str(36));

    solfile << std::setprecision(36) << std::scientific;
    printNested(solfile, boundaryvalue);
    return ;
};
#endif

} // namespace desolver
