#include "logging/SingleFileSink.h"
#include <fstream>

SingleFileSink::SingleFileSink(const std::string& path) : filePath(path) {}

void SingleFileSink::write(LogLevel, const std::string& line) {
	std::ofstream out(filePath, std::ios::app);
	if (out.is_open()) out << line << "\n";
}
