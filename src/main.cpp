#include <runtime.hpp>
#include <argparse/argparse.hpp>
#include <csignal>



static ldprt::Runtime runtime;

static bool argparse(int argc, const char **argv)
{
    bool result(false);
    argparse::ArgumentParser parser("ldpx", "Lariat Data Platform Runtime");
    parser.add_argument("-c", "--config")
        .help("Path to the configuration file")
        .default_value(std::string("config.json"));
    parser.add_argument("-s", "--service")
        .help("Name of the service to run")
        .required();
    try
    {
        parser.parse_args(argc, argv);
        std::string configPath = parser.get<std::string>("--config");
        std::string serviceName = parser.get<std::string>("--service");
        result = runtime.initialize(configPath, serviceName);
    }
    catch (const std::runtime_error &err)
    {
        std::cerr << err.what() << std::endl;
        std::cerr << parser;
    }
    return result;
}

static void onSignal(int signum)
{
    runtime.terminate(signum);
}

int main(int argc, const char **argv)
{
    int rc(EXIT_FAILURE);
    std::string serviceName;
    if (argparse(argc, argv))
    {
        signal(SIGINT, onSignal);
        signal(SIGTERM, onSignal);
        rc = runtime.dispatch();
    }
    return rc;
}