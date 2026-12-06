#pragma once
#include <d3d12.h>
#include <cstdint>
#include "ProjectionMap75.h"
namespace PairRing {
using LogFn=void(*)(const char*,...);
struct Pair {ID3D12Resource* texture{};uint64_t frame{},readyValue{};unsigned slot{},width{},height{};Tracking75::Metadata metadata;};
bool Initialize(ID3D12Device*,LogFn);
void Metadata(const Tracking75::Metadata&);
bool Record(ID3D12GraphicsCommandList*,ID3D12Resource*,uint64_t frame,int eye);
void Submitted(ID3D12CommandQueue*,UINT,ID3D12CommandList* const*);
bool Acquire(Pair&);
// Accept a submitted pair without a CPU completion poll, then fence its use on the consumer queue.
bool AcquireQueued(Pair&,ID3D12CommandQueue* consumer);
void Consumed(unsigned slot,ID3D12Fence* completion,uint64_t value);
void Poll();
uint64_t Published();
}
