#include "tp/Logger.h"

using namespace loggerNS;
using namespace std;

Logger* Logger::ptr = nullptr;

// Logs a message with a given log level
void Logger::log(LogLevel level, const std::string& message)
{
    // Create log entry with current timestamp
    std::ostringstream logEntry;
    logEntry << "[" << getTimeStampSemicolons() << "] "
        << levelToString(level) << ": " << message
        << std::endl;

#ifdef _DEBUG
    // Output to console
    std::cout << logEntry.str();
#endif

    // Output to log file
    if (logFile.is_open()) {
        logFile << logEntry.str();
        logFile.flush(); // Ensure immediate write to file
    }
}

inline string Logger::getTimeStampSemicolons()
{
    tm timeinfo = getTimeInfo();
    char timestamp[20];
    strftime(timestamp, sizeof(timestamp),
        "%Y-%m-%d %H:%M:%S", &timeinfo);

    return timestamp;
}

string Logger::levelToString(LogLevel level)
{
    switch (level) {
    case DEBUG:
        return "DEBUG";
    case INFO:
        return "INFO";
    case WARNING:
        return "WARNING";
    case ERROR:
        return "ERROR";
    case CRITICAL:
        return "CRITICAL";
    default:
        return "UNKNOWN";
    }
}