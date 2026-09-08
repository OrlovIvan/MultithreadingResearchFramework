#pragma once

#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <chrono>

namespace loggerNS
{
    // Enum to represent log levels
    enum LogLevel { DEBUG, INFO, WARNING, ERROR, CRITICAL };

    static tm getTimeInfo()
    {
        time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        tm timeinfo;
        localtime_s(&timeinfo, &now);
        return timeinfo;
    }

    static std::string getTimeStamp()
    {
        tm timeinfo = getTimeInfo();
        char timestamp[20];
        strftime(timestamp, sizeof(timestamp),
            "%Y-%m-%d %H.%M.%S", &timeinfo);

        return timestamp;
    }

#define LOG(logger, level, message) (logger).log(level, message)
#define DebugLog(message) LOG(*Logger::instance(), LogLevel::DEBUG, message)
#define InfoLog(message) LOG(*Logger::instance(), LogLevel::INFO, message)
#define WarningLog(message) LOG(*Logger::instance(), LogLevel::WARNING, message)
#define ErrorLog(message) LOG(*Logger::instance(), LogLevel::ERROR, message)
#define CriticalLog(message) LOG(*Logger::instance(), LogLevel::CRITICAL, message)

    class Logger
    {
    public:
        // Destructor: Closes the log file
        ~Logger()
        { 
            logFile.close();
            delete ptr;
            ptr = nullptr;
        }

        // Logs a message with a given log level
        void log(LogLevel level, const std::string& message);

        static Logger* instance(const std::string filename = "")
        {
            if (!ptr)
            {
                if (filename.empty())
                {
                    throw(std::exception("Error! First Logger run must have a filename specified!"));
                }
                ptr = new Logger(filename);
            }
            return ptr;
        }

        static bool isLoggerInitialized()
        {
            return ptr != nullptr;
        }

    private:
        Logger() = delete;

        // Constructor: Opens the log file in append mode
        Logger(const std::string& filename)
        {
            logFile.open(filename.c_str(), std::ios::app);
            if (!logFile.is_open()) {
                std::cerr << "Error opening log file." << std::endl;
            }
        }

        std::string getTimeStampSemicolons();

        // Converts log level to a string for output
        std::string levelToString(LogLevel level);

        std::ofstream logFile; // File stream for the log file
        static Logger* ptr;
    };
} // namespace log
