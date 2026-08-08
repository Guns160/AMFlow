#include "wstp.h"

#include <chrono>
#include <iomanip>
#include <filesystem>

#include "diffeq.hpp"
#include "mpsolver.hpp"
#include "quadsolver.hpp"
#include "redcoeff.hpp"
#include "io.hpp"

using namespace desolver;

// 0: no message, 1: only important messages, 2: all messages
int verbose_level = 1;

void sendMessage(const char* message, int verbose = 1) {
    if (verbose > verbose_level) return;
	WSNewPacket(stdlink);
    WSPutFunction(stdlink, "EvaluatePacket", 1);
    WSPutFunction(stdlink, "Print", 1);
    // WSPutFunction(stdlink, "WriteString", 2);
    // WSPutSymbol(stdlink, "$Output");
    WSPutString(stdlink, message);
    WSFlush(stdlink);
	WSNextPacket(stdlink);
	WSNewPacket(stdlink);
}

void WSPutStringChunked(const std::string& content, size_t chunkSize = 1 << 26) {
    size_t nChunks = (content.size() + chunkSize - 1) / chunkSize;
    WSPutFunction(stdlink, "StringJoin", 1);
    WSPutFunction(stdlink, "List", nChunks);
    for (size_t i = 0; i < content.size(); i += chunkSize) {
        WSPutString(stdlink, content.substr(i, chunkSize).c_str());
    }
}

struct Options {
    std::string name;

    int wkpre;
    // int cppre; // not useful
    int ratpre;
    int xorder;
    int exorder;
    // int lorder; // not useful
    // int torder; // not useful
    int runleng;
    std::string direction;

    int prescription;

    std::string var;
    std::unordered_map<std::string, Rational> numeric;

    bool silent = false;

	static Options fromString(const char* options_str) {
	    std::vector<std::string> options_s;
	    std::stringstream ss(options_str);
	    parseNested(ss, options_s);

	    Options options;
        options.name = options_s[0];

	    options.wkpre = std::stoi(options_s[1]);
	    options.xorder = std::stoi(options_s[2]);
        options.ratpre = std::stoi(options_s[3]);
	    options.exorder = std::stoi(options_s[4]);
	    options.runleng = std::stoi(options_s[5]);
	    options.direction = options_s[6];

	    options.prescription = std::stoi(options_s[7]);
        options.var = options_s[8];
        size_t n = options_s.size();
        for (size_t i = 9; i < n - 1; i += 2) {
            options.numeric[options_s[i]] = Rational(options_s[i+1]);
        }
	    options.silent = options_s[n-1] == "True";

	    return options;
	}

    void init() {
        // set default values
        // verbose level 2 is for debugging, 1 is for normal use, 0 is for suppressing all messages
        verbose_level = silent ? 0 : 1;
        set_global_precision(wkpre);

        if (numeric.find("eps") == numeric.end()) {
            numeric["eps"] = Rational(1, 1000);
        }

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
        
        // print options
        std::stringstream ss;
        ss << "WorkingPre: " << wkpre << ", ";
        ss << "RationalPre: " << ratpre << ", ";
        ss << "XOrder: " << xorder << ", ";
        ss << "ExtraXOrder: " << exorder << ", ";
        ss << "RunLength: " << runleng << ", ";
        ss << "Direction: " << direction << ", ";
        ss << "Prescription: " << prescription << "";
        // ss << "Variable: " << var << ", ";
        // ss << "Numeric: {";
        // for (auto& [key, value] : numeric) {
        //     ss << key << ": " << value << ", ";
        // }
        sendMessage(ss.str().c_str(), 2);
    }

};

template <typename T>
T fromString(const char* str) {
    T t;
    std::stringstream ss(str);
    parseNested(ss, t);
    return t;
}

template <class F>
void wstp_guard(F&& f) {
    try {
        f();
    } catch (const std::exception& e) {
        sendMessage(e.what());
        WSPutSymbol(stdlink, "$Failed");
    } catch (...) {
        sendMessage("Unknown C++ error");
        WSPutSymbol(stdlink, "$Failed");
    }
    return;
}

std::unordered_map<std::string, std::shared_ptr<MPSolver>> systems;

void diffeqcache(const char* diffeq_str, const char* options_str);
void clearcache(const char* name);
void inquirecache();

void amflow(const char* diffeq_str, const char* pattern_str, const char* bexp_str, const char* method_str, const char* options_str);

void regularexpansion(const char* diffeq_str, const char* bv_str, const char* expansion, const char* options_str);
void calcrun(const char* diffeq_str, const char* bv_str, const char* run_str, const char* options_str);
void regularmatching(const char* diffeq_str, const char* bv_str, const char* expansion, const char* boundary, const char* options_str);
void matchingrun(const char* diffeq_str, const char* bv_str, const char* start, const char* end, const char* poles_str, const char* options_str);

void findbehavior(const char* diffeq_str, const char* x1, const char* options_str);
void singularmatching(const char* diffeq_str, const char* bv_str, const char* expansion, const char* boundary, const char* options_str);

void boundaryorder(const char* diffeq_str, const char* pattern_str, const char* expansion, const char* options_str);
void singularexpansion(const char* diffeq_str, const char* pattern_str, const char* bexp_str, const char* expansion, const char* options_str);
void inputorder(const char* diffeq_str, const char* expansion, const char* options_str);
void singulargeneral(const char* diffeq_str, const char* pattern_str, const char* bexp_str, const char* expansion, const char* options_str);

void regularintegrate(const char* regser_str, const char* x0, const char* x1, const char* x2, const char* options_str);
void singularintegrate(const char* asyser_str, const char* beh_str, const char* x0, const char* x1, const char* x2, const char* options_str);

void computeregularseries(const char* diffeq_str, const char* regser_str, const char* x0, const char* options_str);
void computesingularseries(const char* diffeq_str, const char* asyser_str, const char* beh_str, const char* x0, const char* options_str);


void diffeqcache(const char* diffeq_str, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    set_global_precision(options.wkpre);
    
    std::string message = "Caching System: " + options.name + ", ";
    sendMessage(message.c_str());

    auto diffeq_s = fromString<std::vector<std::vector<std::string>>>(diffeq_str);
    systems[options.name] = setupDE(diffeq_s, options.numeric, options.var, options.wkpre, options.xorder);
    
    message = "Cached Systems: {";
    for (auto& [key, value] : systems) {
        message += key + ", ";
    }
    message += "}";
    sendMessage(message.c_str());

    WSPutSymbol(stdlink, "Null");
});
}

void clearcache(const char* raw_name) {
wstp_guard([&]() {
    std::string name = "\"" + std::string(raw_name) + "\"";
    if (systems.find(name) != systems.end()) {
        std::string message = "Clearing System: " + name + ", ";
        sendMessage(message.c_str());
        systems.erase(name);
    }
    
    std::string message = "Cached Systems: {";
    for (auto& [key, value] : systems) {
        message += key + ", ";
    }
    message += "}";
    sendMessage(message.c_str());

    WSPutSymbol(stdlink, "Null");
});
}

void inquirecache() {
wstp_guard([&]() {
    std::string message = "{";
    for (auto iter = systems.begin(); iter != systems.end(); ++iter) {
        message += iter->first;
        if (std::next(iter) != systems.end()) message += ", ";
    }
    message += "}";

    WSPutString(stdlink, message.c_str());
});
}

void amflow(const char* diffeq_str, const char* pattern_str, const char* bexp_str, const char* method_str, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    options.init();

    auto pattern_s = fromString<std::vector<std::string>>(pattern_str);
    auto bexp_s = fromString<std::vector<std::vector<std::vector<std::string>>>>(bexp_str);
    auto patterns = parse_pattern(pattern_s, options.numeric);
    auto boundaryexpansions = parse_bexp(bexp_s, options.wkpre);

    std::shared_ptr<MPSolver> solver_ptr;
    if (options.name == "Null" || systems.find(options.name) == systems.end()) {
        auto diffeq_s = fromString<std::vector<std::vector<std::string>>>(diffeq_str);
        solver_ptr = setupDE(diffeq_s, options.numeric, options.var, options.wkpre, options.xorder);
    } else {
        std::string message = "Using Cached System: " + options.name;
        sendMessage(message.c_str(), 2);
        solver_ptr = systems[options.name];
        solver_ptr->reset(options.wkpre, options.xorder);
    }

    int method = std::stoi(method_str);
    auto results = solver_ptr->amflow(patterns, boundaryexpansions, options.direction, method);

    std::stringstream solfile;
    solfile << std::setprecision(options.wkpre) << std::scientific;
    printNested(solfile, results);

    WSPutStringChunked(solfile.str());
});
}

void regularexpansion(const char* diffeq_str, const char* bv_str, const char* expansion, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    options.init();

    auto bv_s = fromString<std::vector<std::string>>(bv_str);
    auto boundaryvalue = parse_bc(bv_s, options.wkpre);

    std::shared_ptr<MPSolver> solver_ptr;
    if (options.name == "Null" || systems.find(options.name) == systems.end()) {
        auto diffeq_s = fromString<std::vector<std::vector<std::string>>>(diffeq_str);
        solver_ptr = setupDE(diffeq_s, options.numeric, options.var, options.wkpre, options.xorder);
    } else {
        std::string message = "Using Cached System: " + options.name;
        sendMessage(message.c_str(), 2);
        solver_ptr = systems[options.name];
        solver_ptr->reset(options.wkpre, options.xorder);
    }

    RegSer series;
    solver_ptr->regular_expansion(parse_point(expansion, options.wkpre), boundaryvalue, series);

    std::stringstream solfile;
    solfile << std::setprecision(options.wkpre) << std::scientific;
    print_regser(series, solfile, true);

    WSPutStringChunked(solfile.str());
});
}

void calcrun(const char* diffeq_str, const char* bv_str, const char* run_str, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    options.init();

    auto bc_s = fromString<std::vector<std::string>>(bv_str);
    auto run_s = fromString<std::vector<std::string>>(run_str);
    auto boundaryvalue = parse_bc(bc_s, options.wkpre);
    auto runpoint = parse_bc(run_s, options.wkpre);

    std::shared_ptr<MPSolver> solver_ptr;
    if (options.name == "Null" || systems.find(options.name) == systems.end()) {
        auto diffeq_s = fromString<std::vector<std::vector<std::string>>>(diffeq_str);
        solver_ptr = setupDE(diffeq_s, options.numeric, options.var, options.wkpre, options.xorder);
    } else {
        std::string message = "Using Cached System: " + options.name;
        sendMessage(message.c_str(), 2);
        solver_ptr = systems[options.name];
        solver_ptr->reset(options.wkpre, options.xorder);
    }

    // Perform regular run through the points
    solver_ptr->regular_run(runpoint, boundaryvalue);

    std::stringstream solfile;
    solfile << std::setprecision(options.wkpre) << std::scientific;
    printNested(solfile, boundaryvalue);

    WSPutStringChunked(solfile.str());
});
}

void regularmatching(const char* diffeq_str, const char* bv_str, const char* expansion, const char* boundary, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    options.init();

    auto bv_s = fromString<std::vector<std::string>>(bv_str);
    auto boundaryvalue = parse_bc(bv_s, options.wkpre);

    std::shared_ptr<MPSolver> solver_ptr;
    if (options.name == "Null" || systems.find(options.name) == systems.end()) {
        auto diffeq_s = fromString<std::vector<std::vector<std::string>>>(diffeq_str);
        solver_ptr = setupDE(diffeq_s, options.numeric, options.var, options.wkpre, options.xorder);
    } else {
        std::string message = "Using Cached System: " + options.name;
        sendMessage(message.c_str(), 2);
        solver_ptr = systems[options.name];
        solver_ptr->reset(options.wkpre, options.xorder);
    }

    RegSer series;
    solver_ptr->regular_expansion(parse_point(expansion, options.wkpre), parse_point(boundary, options.wkpre), boundaryvalue, series);
    
    std::stringstream solfile;
    solfile << std::setprecision(options.wkpre) << std::scientific;
    print_regser(series, solfile, true);

    WSPutStringChunked(solfile.str());
});
}

void matchingrun(const char* diffeq_str, const char* bv_str, const char* start, const char* end, const char* poles_str, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    options.init();

    auto bc_s = fromString<std::vector<std::string>>(bv_str);
    auto boundaryvalue = parse_bc(bc_s, options.wkpre);

    Method method = Method::All;
    std::vector<Complex> poles_phy;
    if (std::string(poles_str) != "Null") {
        method = Method::Input;
        auto poles_s = fromString<std::vector<std::string>>(poles_str);
        poles_phy = parse_bc(poles_s, options.wkpre);
    }

    std::shared_ptr<MPSolver> solver_ptr;
    if (options.name == "Null" || systems.find(options.name) == systems.end()) {
        auto diffeq_s = fromString<std::vector<std::vector<std::string>>>(diffeq_str);
        solver_ptr = setupDE(diffeq_s, options.numeric, options.var, options.wkpre, options.xorder);
    } else {
        std::string message = "Using Cached System: " + options.name;
        sendMessage(message.c_str(), 2);
        solver_ptr = systems[options.name];
        solver_ptr->reset(options.wkpre, options.xorder);
    }

    solver_ptr->get_poles();
    auto segments = solver_ptr->run_interval(parse_point(start, options.wkpre), parse_point(end, options.wkpre), method, poles_phy);
    if (segments.empty()) {
        sendMessage("Error: Singularities encountered in between, cannot perform regular run by matching.");
        WSPutSymbol(stdlink, "$Failed");
        return;
    }
    solver_ptr->regular_run(segments, boundaryvalue);

    std::stringstream solfile;
    solfile << std::setprecision(options.wkpre) << std::scientific;
    printNested(solfile, boundaryvalue);

    WSPutStringChunked(solfile.str());
});
}

void findbehavior(const char* diffeq_str, const char* x1, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    options.init();

    std::shared_ptr<MPSolver> solver_ptr;
    if (options.name == "Null" || systems.find(options.name) == systems.end()) {
        auto diffeq_s = fromString<std::vector<std::vector<std::string>>>(diffeq_str);
        solver_ptr = setupDE(diffeq_s, options.numeric, options.var, options.wkpre, options.xorder);
    } else {
        solver_ptr = systems[options.name];
        solver_ptr->reset(options.wkpre, options.xorder);
    }

    auto res = solver_ptr->find_behavior(x1);

    std::stringstream solfile;
    print_behavior(res, solfile);

    WSPutStringChunked(solfile.str());
});
}

void singularmatching(const char* diffeq_str, const char* bv_str, const char* expansion, const char* boundary, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    options.init();

    auto bv_s = fromString<std::vector<std::string>>(bv_str);
    auto boundaryvalue = parse_bc(bv_s, options.wkpre);

    std::shared_ptr<MPSolver> solver_ptr;
    if (options.name == "Null" || systems.find(options.name) == systems.end()) {
        auto diffeq_s = fromString<std::vector<std::vector<std::string>>>(diffeq_str);
        solver_ptr = setupDE(diffeq_s, options.numeric, options.var, options.wkpre, options.xorder);
    } else {
        std::string message = "Using Cached System: " + options.name;
        sendMessage(message.c_str(), 2);
        solver_ptr = systems[options.name];
        solver_ptr->reset(options.wkpre, options.xorder);
    }

    AsySer series;
    solver_ptr->singular_expansion(expansion, parse_point(boundary, options.wkpre), boundaryvalue, series);

    std::stringstream solfile;
    solfile << std::setprecision(options.wkpre) << std::scientific;
    print_asyser(series, solfile, true);

    WSPutStringChunked(solfile.str());
});
}

void boundaryorder(const char* diffeq_str, const char* pattern_str, const char* expansion, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    options.init();

    auto pattern_s = fromString<std::vector<std::vector<std::string>>>(pattern_str);
    std::vector<std::vector<Rational>> patterns(pattern_s.size());
    for (size_t i = 0; i < pattern_s.size(); i++) {
        patterns[i] = parse_pattern(pattern_s[i], options.numeric);
    }

    std::shared_ptr<MPSolver> solver_ptr;
    if (options.name == "Null" || systems.find(options.name) == systems.end()) {
        auto diffeq_s = fromString<std::vector<std::vector<std::string>>>(diffeq_str);
        solver_ptr = setupDE(diffeq_s, options.numeric, options.var, options.wkpre, options.xorder);
    } else {        
        std::string message = "Using Cached System: " + options.name;
        sendMessage(message.c_str(), 2);
        solver_ptr = systems[options.name];
        solver_ptr->reset(options.wkpre, options.xorder);
    }

    auto res = solver_ptr->determine_boundary_order(expansion, patterns);

    std::stringstream solfile;
    solfile << std::setprecision(options.wkpre) << std::scientific;
    printNested(solfile, res);

    WSPutStringChunked(solfile.str());
});
}

void singularexpansion(const char* diffeq_str, const char* pattern_str, const char* bexp_str, const char* expansion, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    options.init();

    auto pattern_s = fromString<std::vector<std::string>>(pattern_str);
    auto boundaryexpansion_s = fromString<std::vector<std::vector<std::vector<std::string>>>>(bexp_str);
    auto patterns = parse_pattern(pattern_s, options.numeric);
    auto boundaryexpansions = parse_bexp(boundaryexpansion_s, options.wkpre);

    std::shared_ptr<MPSolver> solver_ptr;
    if (options.name == "Null" || systems.find(options.name) == systems.end()) {
        auto diffeq_s = fromString<std::vector<std::vector<std::string>>>(diffeq_str);
        solver_ptr = setupDE(diffeq_s, options.numeric, options.var, options.wkpre, options.xorder);
    } else {
        std::string message = "Using Cached System: " + options.name;
        sendMessage(message.c_str(), 2);
        solver_ptr = systems[options.name];
        solver_ptr->reset(options.wkpre, options.xorder);
    }

    AsySer series;
    solver_ptr->singular_expansion(expansion, patterns, boundaryexpansions, series);

    std::stringstream solfile;
    solfile << std::setprecision(options.wkpre) << std::scientific;
    print_asyser(series, solfile, true);

    WSPutStringChunked(solfile.str());
});
}

void inputorder(const char* diffeq_str, const char* expansion, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    options.init();

    std::shared_ptr<MPSolver> solver_ptr;
    if (options.name == "Null" || systems.find(options.name) == systems.end()) {
        auto diffeq_s = fromString<std::vector<std::vector<std::string>>>(diffeq_str);
        solver_ptr = setupDE(diffeq_s, options.numeric, options.var, options.wkpre, options.xorder);
    } else {        
        std::string message = "Using Cached System: " + options.name;
        sendMessage(message.c_str(), 2);
        solver_ptr = systems[options.name];
        solver_ptr->reset(options.wkpre, options.xorder);
    }

    auto res = solver_ptr->determine_input_order(expansion);

    std::stringstream solfile;
    solfile << std::setprecision(options.wkpre) << std::scientific;
    printNested(solfile, res);

    WSPutStringChunked(solfile.str());
});
}

void singulargeneral(const char* diffeq_str, const char* pattern_str, const char* bexp_str, const char* expansion, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    options.init();

    auto pattern_s = fromString<std::vector<std::string>>(pattern_str);
    auto boundaryexpansion_s = fromString<std::vector<std::vector<std::vector<std::string>>>>(bexp_str);
    auto patterns = parse_pattern(pattern_s, options.numeric);
    auto boundaryexpansions = parse_general_bexp(boundaryexpansion_s, options.wkpre);

    std::shared_ptr<MPSolver> solver_ptr;
    if (options.name == "Null" || systems.find(options.name) == systems.end()) {
        auto diffeq_s = fromString<std::vector<std::vector<std::string>>>(diffeq_str);
        solver_ptr = setupDE(diffeq_s, options.numeric, options.var, options.wkpre, options.xorder);
    } else {
        std::string message = "Using Cached System: " + options.name;
        sendMessage(message.c_str(), 2);
        solver_ptr = systems[options.name];
        solver_ptr->reset(options.wkpre, options.xorder);
    }

    AsySer series;
    solver_ptr->singular_expansion(expansion, patterns, boundaryexpansions, series);

    std::stringstream solfile;
    solfile << std::setprecision(options.wkpre) << std::scientific;
    print_asyser(series, solfile, true);

    WSPutStringChunked(solfile.str());
});
}

void regularintegrate(const char* regser_str, const char* x0, const char* x1, const char* x2, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    options.init();

    std::stringstream solfile;
    solfile << std::setprecision(options.wkpre) << std::scientific;
{
    ScopedTimer timer("regular_integration", 1);

    auto regser_s = fromString<std::vector<std::vector<std::string>>>(regser_str);
    std::vector<std::vector<Complex>> regser(regser_s.size());
    for (int i = 0; i < regser_s.size(); i++) regser[i] = parse_bc(regser_s[i], options.wkpre);
    
    RegSer series(parse_point(x0, options.wkpre), std::move(regser));
    std::vector<Complex> part1, part2;
    series.integrate(parse_point(x1, options.wkpre), part1);
    series.integrate(parse_point(x2, options.wkpre), part2);
    poly_times(part1, Complex(-1, 0, options.wkpre));
    printNested(solfile, poly_add(part1, part2));
}

    WSPutStringChunked(solfile.str());
});
}

void singularintegrate(const char* asyser_str, const char* beh_str, const char* x0, const char* x1, const char* x2, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    options.init();

    std::stringstream solfile;
    solfile << std::setprecision(options.wkpre) << std::scientific;
{
    ScopedTimer timer("singular_integration", 1);

    auto beh_s = fromString<std::vector<std::vector<std::string>>>(beh_str);
    auto asyser_s = fromString<std::vector<std::vector<Mat<std::string>>>>(asyser_str);
    std::vector<std::vector<Region>> behavior(beh_s.size());
    for (int i = 0; i < beh_s.size(); i++) behavior[i] = parse_region(beh_s[i], options.numeric);
    std::vector<std::vector<Mat<Complex>>> asyser(asyser_s.size());
    for (int i = 0; i < asyser_s.size(); i++) {
        asyser[i].resize(asyser_s[i].size());
        for (int j = 0; j < asyser_s[i].size(); j++) {
            asyser[i][j].resize(asyser_s[i][j].size());
            for (int k = 0; k < asyser_s[i][j].size(); k++) asyser[i][j][k] = parse_bc(asyser_s[i][j][k], options.wkpre);
        }
    }

    AsySer series(parse_point(x0, options.wkpre), std::move(behavior), std::move(asyser));
    std::vector<Complex> part1, part2;
    auto converge1 = series.integrate(parse_point(x1, options.wkpre), part1, options.prescription);
    auto converge2 = series.integrate(parse_point(x2, options.wkpre), part2, options.prescription);
    poly_times(part1, Complex(-1, 0, options.wkpre));
    if (converge1 != 0 || converge2 != 0) {
        sendMessage("Warning: Ignoring divergent term eta^(-1) with non-zero coefficient!");
    }
    printNested(solfile, poly_add(part1, part2));
}

    WSPutStringChunked(solfile.str());
});
}

void computeregularseries(const char* diffeq_str, const char* regser_str, const char* x0, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    options.init();

    std::stringstream solfile;
    solfile << std::setprecision(options.wkpre) << std::scientific;
{
    ScopedTimer timer("compute_regular_series", 1);

    auto regser_s = fromString<std::vector<std::vector<std::string>>>(regser_str);
    std::vector<std::vector<Complex>> regser(regser_s.size());
    for (int i = 0; i < regser_s.size(); i++) regser[i] = parse_bc(regser_s[i], options.wkpre);
    RegSer series(parse_point(x0, options.wkpre), std::move(regser));

    auto diffeq_s = fromString<std::vector<std::vector<std::string>>>(diffeq_str);
    RedCoeff regcoeff(diffeq_s, options.numeric, options.var, options.wkpre, options.xorder);

    RegSer res = regcoeff.compute_series(series);
    print_regser(res, solfile, true);
}

    WSPutStringChunked(solfile.str());
});
}

void computesingularseries(const char* diffeq_str, const char* asyser_str, const char* beh_str, const char* x0, const char* options_str) {
wstp_guard([&]() {
    Options options = Options::fromString(options_str);
    options.init();

    std::stringstream solfile;
    solfile << std::setprecision(options.wkpre) << std::scientific;
{
    ScopedTimer timer("compute_singular_series", 1);

    auto beh_s = fromString<std::vector<std::vector<std::string>>>(beh_str);
    auto asyser_s = fromString<std::vector<std::vector<Mat<std::string>>>>(asyser_str);
    std::vector<std::vector<Region>> behavior(beh_s.size());
    for (int i = 0; i < beh_s.size(); i++) behavior[i] = parse_region(beh_s[i], options.numeric);
    std::vector<std::vector<Mat<Complex>>> asyser(asyser_s.size());
    for (int i = 0; i < asyser_s.size(); i++) {
        asyser[i].resize(asyser_s[i].size());
        for (int j = 0; j < asyser_s[i].size(); j++) {
            asyser[i][j].resize(asyser_s[i][j].size());
            for (int k = 0; k < asyser_s[i][j].size(); k++) asyser[i][j][k] = parse_bc(asyser_s[i][j][k], options.wkpre);
        }
    }
    AsySer series(parse_point(x0, options.wkpre), std::move(behavior), std::move(asyser));

    auto diffeq_s = fromString<std::vector<std::vector<std::string>>>(diffeq_str);
    RedCoeff regcoeff(diffeq_s, options.numeric, options.var, options.wkpre, options.xorder);

    AsySer res = regcoeff.compute_series(series);
    print_asyser(res, solfile, true);
}

    WSPutStringChunked(solfile.str());
});
}


int main(int argc, char **argv)
{
    // install message handler
    mhandler.set_callback([](std::string& msg) {
        if (msg.back() == '\n') {
            msg.pop_back();
        }
        sendMessage(msg.c_str());
    });

    return WSMain(argc, argv);
}

