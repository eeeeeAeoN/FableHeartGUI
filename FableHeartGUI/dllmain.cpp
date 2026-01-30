#include <windows.h>
#include <vector>
#include <string>
#include "MinHook.h"

template<typename T>
struct std_vector {
    T* _Myfirst;
    T* _Mylast;
    T* _Myend;
};

class CThing;

class CTCBase {
public:
    void* vftable;
    CThing* ParentThing;
};

class CThing {
public:
    void* vftable;
    char                pad_04[0x40];
    std_vector<CTCBase*> Components;
};

class CTCHeroStats {
public:
    CTCBase Base;
    char  pad_08[0x20];
    int   m_iMorality;
};

struct CPlayerGuiDef_Retail_ESI {
    char pad_00[0x9C];
    int HealthBarHealthGraphic;       // +0x9C (Neutral)
    int HealthBarHealthEvilGraphic;   // +0xA0 (Evil)
    int HealthBarHealthGoodGraphic;   // +0xA4 (Good)
};

static int g_SelectedTextureID = 0;
void* oDrawHealth_MidFunction = (void*)0x00647B83;
void* retDrawHealth_MidFunction = (void*)0x00647B89;

CTCBase* FindComponentByID(CThing* pThing, int componentID) {
    if (!pThing) return nullptr;

    CTCBase** pStart = pThing->Components._Myfirst;
    CTCBase** pEnd = pThing->Components._Mylast;

    if (!pStart || !pEnd || pStart > pEnd) return nullptr;

    for (CTCBase** pCurr = pStart; pCurr < pEnd; pCurr += 2) {
        if ((int)pCurr[0] == componentID) {
            return pCurr[1];
        }
    }
    return nullptr;
}

extern "C" void __stdcall DecideTexture(CThing* pHero, CPlayerGuiDef_Retail_ESI* pDef)
{
    g_SelectedTextureID = pDef->HealthBarHealthGraphic;
    int currentMorality = 0;

    if (!pHero) return;

    CTCHeroStats* pStats = (CTCHeroStats*)FindComponentByID(pHero, 4);

    if (pStats) {
        currentMorality = pStats->m_iMorality;

        if (currentMorality <= -1000) {
            g_SelectedTextureID = pDef->HealthBarHealthEvilGraphic;
        }
        else if (currentMorality >= 1000) {
            g_SelectedTextureID = pDef->HealthBarHealthGoodGraphic;
        }
    }
}

void __declspec(naked) HealthTextureSwap_Hook()
{
    __asm {
        pushad
        pushfd
        push esi
        mov eax, [ebp - 0x10]
        push eax
        call DecideTexture
        popfd
        popad
        push[g_SelectedTextureID]
        jmp retDrawHealth_MidFunction
    }
}

DWORD WINAPI InitializeHook(LPVOID hModule)
{
    if (MH_Initialize() != MH_OK) return 1;
    if (MH_CreateHook(oDrawHealth_MidFunction, &HealthTextureSwap_Hook, NULL) != MH_OK) return 1;
    if (MH_EnableHook(oDrawHealth_MidFunction) != MH_OK) return 1;

    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        CreateThread(nullptr, 0, InitializeHook, hModule, 0, nullptr);
    }
    else if (ul_reason_for_call == DLL_PROCESS_DETACH) {
        MH_Uninitialize();
    }
    return TRUE;
}