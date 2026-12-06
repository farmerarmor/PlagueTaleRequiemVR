#pragma once
#include <filesystem>
#include <cstdint>
namespace BootstrapLaunch88 {
void Check(const std::filesystem::path&);
void CheckRunning(uint32_t,const std::filesystem::path&);
bool Ready(uint32_t,const std::filesystem::path&);
void Start(const std::filesystem::path&,const std::filesystem::path&,const std::filesystem::path&);
}
