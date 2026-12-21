#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

// Clean x86 cdecl -> Delphi `register` ABI thunks.
// Under MSVC __cdecl, EAX/ECX/EDX are caller-saved and EBX/ESI/EDI/EBP are callee-saved,
// matching Delphi `register` callee-saved guarantees without FPO hazards.
static __declspec(naked) void __cdecl CallDelphiRegister2(void* fn, void* arg1, uint32_t arg2)
{
    __asm
    {
        mov ecx, [esp + 4]
        mov eax, [esp + 8]
        mov edx, [esp + 12]
        call ecx
        ret
    }
}

static __declspec(naked) void* __cdecl CallDelphiNewInstance(void* fn, void* vmt)
{
    __asm
    {
        mov ecx, [esp + 4]
        mov eax, [esp + 8]
        call ecx
        ret
    }
}

#define ASM_CALL(fun, arg1, arg2) CallDelphiRegister2((void*)(fun), (void*)(arg1), (uint32_t)(arg2))

VMT_TList* vmt_TList = nullptr;

int  (__fastcall* TList_Destroy)(TList* list, int8_t flag) = nullptr;
void (__fastcall* TList_Add)(TList* list, uint32_t value) = nullptr;
void (__fastcall* TList_Delete)(TList* list, int32_t index) = nullptr;

static const uint8_t* FindCodePatternNear(
    const uint8_t* base,
    size_t expected_offset,
    size_t scan_window,
    const uint8_t* pattern,
    size_t pattern_len)
{
    if (!base || !pattern || pattern_len == 0) return nullptr;
    if (expected_offset + pattern_len <= scan_window &&
        std::memcmp(base + expected_offset, pattern, pattern_len) == 0)
    {
        return base + expected_offset;
    }
    for (size_t off = 0; off + pattern_len <= scan_window; ++off)
    {
        if (std::memcmp(base + off, pattern, pattern_len) == 0)
        {
            return base + off;
        }
    }
    return nullptr;
}

static bool TList_methods_init(TList* list)
{
    vmt_TList = list->cls;

    // Delphi VMT layout: vmtDestroy is at VMT - 4 (slot -1).
    const uint8_t* destroy_ptr = *(const uint8_t**)((void**)vmt_TList - 1);
    *(const uint8_t**)&TList_Destroy = destroy_ptr;

    // Verified across Rangers.exe builds 2.1.2442 (2022-04-11) through 2.1.2500 (2026-11-28):
    // TList.Add    at TList.Destroy + 0x20: push ebx; push esi; push edi; mov edi, edx; mov ebx, eax; mov esi, [ebx+8]; cmp esi, [ebx+...]
    // TList.Delete at TList.Destroy + 0x6C: push ebx; push esi; push edi; mov esi, edx; mov ebx, eax; test esi, esi; jl +5; cmp ...
    static const uint8_t kSigTListAdd[12] = {
        0x53, 0x56, 0x57, 0x8B, 0xFA, 0x8B, 0xD8, 0x8B, 0x73, 0x08, 0x3B, 0x73
    };
    static const uint8_t kSigTListDelete[12] = {
        0x53, 0x56, 0x57, 0x8B, 0xF2, 0x8B, 0xD8, 0x85, 0xF6, 0x7C, 0x05, 0x3B
    };

    const uint8_t* add_ptr = FindCodePatternNear(destroy_ptr, 0x20, 0x300, kSigTListAdd, sizeof(kSigTListAdd));
    const uint8_t* del_ptr = FindCodePatternNear(destroy_ptr, 0x6C, 0x300, kSigTListDelete, sizeof(kSigTListDelete));

    *(const uint8_t**)&TList_Add = add_ptr;
    *(const uint8_t**)&TList_Delete = del_ptr;

    return (add_ptr != nullptr) && (del_ptr != nullptr);
}
