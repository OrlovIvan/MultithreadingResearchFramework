#pragma once

#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <chrono>
#include <filesystem>
#include "common/Common.h"

namespace loggerNS
{
    const std::string AppAndAuthorInfo = R"---(Multithreading Research Framework
Author: Ivan Orlov
Github: https://github.com/OrlovIvan
Distributes under GNU GENERAL PUBLIC LICENSE)---";

    // Enum to represent log levels
    enum LogLevel { DEBUG_LEVEL, INFO_LEVEL, WARNING_LEVEL, ERROR_LEVEL, CRITICAL_LEVEL };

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
#define DUMMY_NOLOG(logger, level, message)

#define InfoLog(message) LOG(*Logger::instance(), LogLevel::INFO_LEVEL, message)
#define WarningLog(message) LOG(*Logger::instance(), LogLevel::WARNING_LEVEL, message)
#define ErrorLog(message) LOG(*Logger::instance(), LogLevel::ERROR_LEVEL, message)
#define CriticalLog(message) LOG(*Logger::instance(), LogLevel::CRITICAL_LEVEL, message)

// Makes DebugLog to work only under _DEBUG configuration build
#ifdef _DEBUG
#define DebugLog(message) LOG(*Logger::instance(), LogLevel::DEBUG_LEVEL, message)
#else
#define DebugLog(message) DUMMY_NOLOG(*Logger::instance(), LogLevel::DEBUG, message)
#endif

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

                std::ostringstream logEntry;
                logEntry << AppAndAuthorInfo << std::endl << std::endl
                    << "System configuration:"
                    << common::getCPUAndMemoryInfo() << std::endl;

                if (ptr->logFile.is_open()) {
                    ptr->logFile << logEntry.str();
                    ptr->logFile.flush(); // Ensure immediate write to file
                }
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
            std::string filenameLogFolder{std::filesystem::current_path().string()};
            filenameLogFolder += "\\Logs";

            // check if we already have the Logs folder and create if not
            if (!std::filesystem::exists(filenameLogFolder))
            {
                std::filesystem::create_directory(filenameLogFolder);
            }

            filenameLogFolder += "\\" + filename;
            logFile.open(filenameLogFolder.c_str(), std::ios::app);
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
