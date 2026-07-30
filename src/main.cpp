/* Lariat Data Platform
 *
 * Copyright (C) 2026 Lariat.app
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include <runtime.hpp>
#include <argparse/argparse.hpp>
#include <csignal>

static ldprt::Runtime runtime;

static bool init(int argc, const char **argv)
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
    if (init(argc, argv))
    {
        signal(SIGINT, onSignal);
        signal(SIGTERM, onSignal);
        rc = runtime.dispatch();
    }
    return rc;
}