#ifndef STRUKTURY_FILELOGGER_H
#define STRUKTURY_FILELOGGER_H
#include <fstream>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>
#include <memory>
#include <filesystem>

class FileLogger {
    std::shared_ptr<std::ofstream> out;

    static std::string Now(const char* fmt) {
        auto now = std::chrono::system_clock::now();
        std::time_t t = std::chrono::system_clock::to_time_t(now);
        std::tm tm{};
#if defined(_WIN32)
        localtime_s(&tm, &t);
#else
        localtime_r(&t, &tm);
#endif
        std::ostringstream os;
        os << std::put_time(&tm, fmt);
        return os.str();
    }

public:
    explicit FileLogger(const std::string& path = "",
                        const std::string& name = "BiDirectionalList") {
        if (!path.empty())
            std::filesystem::create_directories(path);

        std::filesystem::path fname = path;
        fname /= name + "-log_" + Now("%Y-%m-%d_%H-%M-%S") + ".dat";

        out = std::make_shared<std::ofstream>(fname, std::ios::app);
    }

    void operator()(const std::string& func, const std::string& level, const std::string& msg) const {
        if (out && *out)
            (*out) << "[" << Now("%Y-%m-%d %H:%M:%S") << "][" << func
                   << "][" << level << "] - " << msg << '\n';
    }
};
#endif
