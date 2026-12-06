#pragma once
#include <windows.h>
#include <cstdint>
namespace Bootstrap88 {
constexpr uint32_t Magic=0x38515242,Version=88;
struct Parameters {uint32_t magic=Magic,version=Version,pid{},width{},height{},dlss=1,useHeadset=1;};
struct Info {uint32_t magic=Magic,version=Version;volatile LONG state{};uint32_t pid{},width{},height{},dlss{},useHeadset{};uint64_t calls{};};
}
