#pragma once

#include <string>
#include <cstddef>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <filesystem>
#include <algorithm>
#include <iostream>
#include <unordered_map>

#define UI UI_ST
THIRD_PARTY_INCLUDES_START
#include <openssl/evp.h>
THIRD_PARTY_INCLUDES_END
#undef UI

namespace fs = std::filesystem;

// HEX STRING CONVERTER
inline std::string BytesToHex(const unsigned char* hash, unsigned int length)
    {
        std::stringstream ss;
        ss << std::hex << std::setfill('0');

        for (unsigned int i = 0; i < length; ++i)
        {
            ss << std::setw(2) << static_cast<int>(hash[i]);
        }

        return ss.str();
    }

// RAW BYTE HASH (0 Warning EVP API)
inline std::string HashBytes(const void* data, size_t size)
{
    if (!data || size == 0)
    {
        return "";
    }

    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx)
    {
        return "";
    }

    if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1 ||
        EVP_DigestUpdate(ctx, data, size) != 1)
    {
        EVP_MD_CTX_free(ctx);
        return "";
    }

    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int length = 0;

    if (EVP_DigestFinal_ex(ctx, hash, &length) != 1)
    {
        EVP_MD_CTX_free(ctx);
        return "";
    }

    EVP_MD_CTX_free(ctx);
    return BytesToHex(hash, length);
}

// STREAM FILE HASH (Memory-Safe Big File Hashing)
inline std::string HashFileStream(const std::string& path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open())
        {
            return "";
        }

        EVP_MD_CTX* ctx = EVP_MD_CTX_new();
        if (!ctx)
        {
            return "";
        }

        if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1)
        {
            EVP_MD_CTX_free(ctx);
            return "";
        }

        constexpr std::size_t BufferSize = 64ULL * 1024ULL; // 64KB Bloklar
        std::vector<char> buffer(BufferSize);

        while (file.good())
        {
            file.read(buffer.data(), BufferSize);
            std::streamsize bytesRead = file.gcount();

            if (bytesRead > 0)
            {
                if (EVP_DigestUpdate(ctx, buffer.data(), static_cast<size_t>(bytesRead)) != 1)
                {
                    EVP_MD_CTX_free(ctx);
                    return "";
                }
            }
        }

        unsigned char hash[EVP_MAX_MD_SIZE];
        unsigned int length = 0;

        if (EVP_DigestFinal_ex(ctx, hash, &length) != 1)
        {
            EVP_MD_CTX_free(ctx);
            return "";
        }

        EVP_MD_CTX_free(ctx);
        return BytesToHex(hash, length);
    }

// SIMPLE FILE HASH WRAPPER
inline std::string HashFile(const std::string& path)
    {
        return HashFileStream(path);
    }

// MANIFEST GENERATION (Deterministik & Saf Format)
inline bool CreateManifest(const std::string& directoryPath, const std::string& manifestName)
    {
        fs::path dir(directoryPath);
        if (!fs::exists(dir))
        {
            return false;
        }

        fs::path manifestPath = dir / manifestName;
        std::vector<std::string> files;

        try
        {
            for (const auto& entry : fs::directory_iterator(dir))
            {
                if (!entry.is_regular_file())
                {
                    continue;
                }

                std::string fileName = entry.path().filename().string();
                if (fileName == manifestName)
                {
                    continue;
                }

                files.push_back(fileName);
            }

            // Determinizm için alfabetik sıralama
            std::sort(files.begin(), files.end());
        }
        catch (...)
        {
            return false;
        }

        std::ofstream out(manifestPath.string());
        if (!out.is_open())
        {
            return false;
        }

        for (const auto& fileName : files)
        {
            fs::path fullPath = dir / fileName;
            std::string hash = HashFileStream(fullPath.string());

            if (hash.empty())
            {
                return false;
            }

            // Format: filename|hash
            out << fileName << "|" << hash << "\n";
        }

        return true;
    }

// MANIFEST VERIFICATION (Sıradan Bağımsız Bütünlük Kontrolü)
inline std::string VerifyDirectory(const std::string& directoryPath, const std::string& manifestName)
{
    std::string report;
    bool verificationSuccess = true;

    fs::path dir(directoryPath);
    if (!fs::exists(dir))
    {
        return "ERROR: Directory not found\n";
    }

    fs::path manifestPath = dir / manifestName;
    if (!fs::exists(manifestPath))
    {
        return "ERROR: Manifest not found\n";
    }

    std::unordered_map<std::string, std::string> currentFiles;

    try
    {
        std::vector<std::string> files;

        for (const auto& entry : fs::directory_iterator(dir))
        {
            if (!entry.is_regular_file())
                continue;

            std::string fileName = entry.path().filename().string();
            if (fileName == manifestName)
                continue;

            files.push_back(fileName);
        }

        std::sort(files.begin(), files.end());

        for (const auto& fileName : files)
        {
            fs::path fullPath = dir / fileName;
            std::string hash = HashFileStream(fullPath.string());

            if (hash.empty())
                return "ERROR: Hashing failed\n";

            currentFiles[fileName] = hash;
        }
    }
    catch (...)
    {
        return "ERROR: Exception during scan\n";
    }

    std::unordered_map<std::string, std::string> manifestFiles;
    std::ifstream in(manifestPath.string());

    if (!in.is_open())
        return "ERROR: Cannot open manifest\n";

    std::vector<std::string> addedFiles;
    std::vector<std::string> removedFiles;

    struct ModifiedFile
    {
        std::string fileName;
        std::string expectedHash;
        std::string currentHash;
    };

    std::vector<ModifiedFile> modifiedFiles;

    std::string line;
    while (std::getline(in, line))
    {
        size_t pos = line.find('|');
        if (pos == std::string::npos)
            continue;

        manifestFiles[line.substr(0, pos)] = line.substr(pos + 1);
    }

    for (const auto& [fileName, hash] : manifestFiles)
    {
        if (currentFiles.find(fileName) == currentFiles.end())
        {
            removedFiles.push_back(fileName);
            verificationSuccess = false;
        }
    }

    for (const auto& [fileName, hash] : currentFiles)
    {
        if (manifestFiles.find(fileName) == manifestFiles.end())
        {
            addedFiles.push_back(fileName);
            verificationSuccess = false;
        }
    }

    for (const auto& [fileName, expectedHash] : manifestFiles)
    {
        auto it = currentFiles.find(fileName);

        if (it == currentFiles.end())
            continue;

        if (it->second != expectedHash)
        {
            modifiedFiles.push_back({ fileName, expectedHash, it->second });
            verificationSuccess = false;
        }
    }

    report += "\n=========================================\n";
    report += "Verification Report\n";
    report += "=========================================\n";

    if (!addedFiles.empty())
    {
        report += "\nAdded Files:\n";
        for (const auto& f : addedFiles)
            report += "  + " + f + "\n";
    }

    if (!removedFiles.empty())
    {
        report += "\nRemoved Files:\n";
        for (const auto& f : removedFiles)
            report += "  - " + f + "\n";
    }

    if (!modifiedFiles.empty())
    {
        report += "\nModified Files:\n\n";
        for (const auto& f : modifiedFiles)
        {
            report += f.fileName + "\n";
            report += "Expected : " + f.expectedHash + "\n";
            report += "Current  : " + f.currentHash + "\n\n";
        }
    }

    if (verificationSuccess)
        report += "\nManifest verified successfully.\n";
    else
        report += "\nVerification FAILED.\n";

    return report;
}

inline std::string RunIntegrityCheck(const std::string& directoryPath, const std::string& manifestName)
{
    std::string report;

    // 1) Manifest yoksa oluştur
    if (!std::filesystem::exists(directoryPath + "\\" + manifestName))
    {
        report += "[INFO] Manifest not found, creating...\n";

        if (!CreateManifest(directoryPath, manifestName))
        {
            report += "[FATAL] Manifest could not be created\n";
            return report;
        }

        report += "[OK] Manifest created successfully\n";
    }

    // 2) Verify işlemi
    report += VerifyDirectory(directoryPath, manifestName);

    return report;
}
