#include <iostream>
#include <filesystem>
#include "CalculateChecksum.h"

int main()
{
    std::string folder =
        "C:\\Users\\skarabag\\source\\repos\\Checksum\\Checksum\\TestData";

    std::string manifest = "checksum_manifest.txt";

    if (!std::filesystem::exists(folder))
    {
        std::cout << "[ERROR] The TestData folder does not exist\n";
        return 1;
    }

    std::string report = RunIntegrityCheck(folder, manifest);

    std::cout << report;

    if (report.find("FAILED") != std::string::npos ||
        report.find("ERROR") != std::string::npos)
    {
        std::cout << "\nRESULT: BROKEN\n";
        return 1;
    }

    std::cout << "\nRESULT: OK\n";
    return 0;
}