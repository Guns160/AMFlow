#ifndef APPS_HPP
#define APPS_HPP

#include <fstream>
#include <filesystem>
#include <yaml-cpp/yaml.h>

#include "diffeq.hpp"
#include "mpsolver.hpp"
#include "quadsolver.hpp"
#include "utils.hpp"
#include "io.hpp"

namespace desolver {

class Application {
protected:
    int wkpre;
    // int cppre; // not useful
    int ratpre;
    int xorder;
    int exorder;
    // int lorder; // not useful
    // int torder; // not useful
    int runleng;
    int kernel;

    int prescription;

    std::string var;
    std::unordered_map<std::string, Rational> numeric;
    std::unordered_map<std::string, ComRat> numeric_complex;

    const YAML::Node* config;

    std::string solutionPath; // path to the solution file

public:
    // directory of the config file for relative path resolution
    inline static std::string configDir; 

    // constructor, parse configuration from YAML node
    Application(const YAML::Node& _config);

    // virtual destructor
    virtual ~Application() = default;

    // compute the solution for a given job
    virtual void RunJob() = 0 ;

    // print usage
    static void Usage() ;

protected:
    // Helper function to resolve relative paths against config directory
    std::string resolvePath(const std::string& path) ;

    // print the configuration
    void Settings(std::ostream& os = std::cout) ;

    // check two size_t are equal
    void CheckInput(size_t a, size_t b, int type) ;

    // parse configuration value with default value
    template <typename T>
    void ParseConfig(const std::string& key, T& out, const T& default_value = T{}, bool required = false) {
        if ((*config)[key]) {
            try {
                out = (*config)[key].as<T>();
            } catch (const YAML::BadConversion& e) {
                std::cerr << "Warning: Failed to convert configuration for " << key << ": " << e.what() << std::endl;
                if (required) {
                    throw std::invalid_argument("ParseConfig: Failed to convert configuration for " + key);
                } else out = default_value;
            }
        } else {
            if (required) {
                throw std::invalid_argument("ParseConfig: Missing configuration for " + key);
            } else out = default_value;
        }
    }

    // read data from file and parse into nested vectors
    template<typename T>
    T read_from_file(const std::string& key) {
        std::string filepath;
        ParseConfig<std::string>(key, filepath, "", true);
        std::ifstream file(resolvePath(filepath));
        if (!file) throw std::runtime_error("read_from_file: Error opening file: " + filepath);
        T data;
        parseNested(file, data);
        return data;
    }

};

inline std::unordered_map<std::string, std::function<std::unique_ptr<Application>(const YAML::Node&)>> app_registry;

void RunYAMLJob(const char* arg);

} // namespace desolver

#endif // APPS_HPP
