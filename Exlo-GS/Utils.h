#pragma once
#include "pch.h"

#define ANY_PACKAGE (UObject*)-1

template<class T>
static T* Cast(UObject* Object)
{
    return Object && (Object->IsA(T::StaticClass())) ? (T*)Object : NULL;
}

class Utils
{
public:
    template <class T>
    static inline T* SpawnActor(FVector Location = FVector(), FRotator Rotation = FRotator(0, 0, 0), UClass* InClass = T::StaticClass(), AActor* Owner = NULL)
    {
        FTransform Transform = FTransform{};

        Transform.Rotation = UKismetMathLibrary::Conv_RotatorToTransform(Rotation).Rotation;
        Transform.Translation = Location;
        Transform.Scale3D = { 1, 1, 1 };

        AActor* Actor = UGameplayStatics::BeginDeferredActorSpawnFromClass(UWorld::GetWorld(), InClass, Transform, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn, Owner);

        if (Actor)
            UGameplayStatics::FinishSpawningActor(Actor, Transform);

        return (T*)Actor;
    }

    template<typename T = UObject>
    static T* StaticFindObject(const TCHAR* OrigInName, UObject* InObjectPackage = nullptr, UClass* ObjectClass = nullptr)
    {
        static UObject* (*_StaticFindObject)(UClass*, UObject*, const TCHAR*, bool) = decltype(_StaticFindObject)(InSDKUtils::GetImageBase() + 0x2001E30);
        return (T*)_StaticFindObject(ObjectClass, InObjectPackage, OrigInName, false);
    }

    template<typename T = UObject>
    static T* StaticLoadObject(const TCHAR* Path, UClass* InClass = T::StaticClass(), UObject* InOuter = nullptr)
    {
        static UObject* (*_StaticLoadObject)(UClass*, UObject*, const TCHAR*, const TCHAR*, uint32, UPackageMap*, bool) = decltype(_StaticLoadObject)(InSDKUtils::GetImageBase() + 0x2003110);
        return (T*)_StaticLoadObject(InClass, InOuter, Path, NULL, 0, NULL, false);
    }

    template<typename T>
    static T* GetInterfaceAddress(UObject* Object)
    {
        return (T*)(((void* (*)(SDK::UObject*, SDK::UClass*))(InSDKUtils::GetImageBase() + 0x1FF3650)) (Object, T::StaticClass()));
    }

    template<typename T>
    static T* NewObject(UObject* Object, UClass* Class = NULL)
    {
        return (T*)UGameplayStatics::SpawnObject(Class ? Class : T::StaticClass(), Object);
    }

    static void ShowFoundation(ABuildingFoundation* BuildingFoundation)
    {
        if (!BuildingFoundation)
            return;

        BuildingFoundation->DynamicFoundationType = EDynamicFoundationType::Static;
        BuildingFoundation->bServerStreamedInLevel = true;
        BuildingFoundation->OnRep_ServerStreamedInLevel();
    }

    template <typename T = void*>
    static void Exec(const TCHAR* Name, void* Detour, T* Original = NULL) {
        UFunction* Func = StaticFindObject<UFunction>(Name);

        if (Func == NULL)
            return;

        if (Original)
            *Original = reinterpret_cast<T>(Func->ExecFunction);

        Func->ExecFunction = reinterpret_cast<UFunction::FNativeFuncPtr>(Detour);
    }
        
    static void Hook(uintptr_t Target, void* Detour, void** Original = nullptr)
    {
        MH_CreateHook((LPVOID)Target, Detour, Original);
        MH_EnableHook((LPVOID)Target);
    }

    template<typename Class>
    static void Virtual(uintptr_t Target, void* Detour, void** Original = nullptr)
    {
        UObject* Object = Class::GetDefaultObj();

        if (Object == NULL)
            return;

        if (Original)
            *Original = Object->VTable[(int)Target];

        DWORD dwProt;
        VirtualProtect(&Object->VTable[(int)Target], sizeof(void*), PAGE_EXECUTE_READWRITE, &dwProt);

        Object->VTable[(int)Target] = Detour;

        DWORD dwTemp;
        VirtualProtect(&Object->VTable[(int)Target], sizeof(void*), dwProt, &dwTemp);
    }

    template<typename Class>
    static void VirtualEvery(uintptr_t Target, void* Detour, void** Original = nullptr)
    {
        UObject* Object = Class::GetDefaultObj();

        if (Object == NULL)
            return;

        for (int i = 0; i < UObject::GObjects->Num(); i++)
        {
            UObject* Obj = UObject::GObjects->GetByIndex(i);

            if (Obj)
            {
                if (Obj->IsA(Object->Class))
                {
                    if (Original)
                        *Original = Obj->VTable[(int)Target];

                    DWORD dwProt;
                    VirtualProtect(&Obj->VTable[(int)Target], sizeof(void*), PAGE_EXECUTE_READWRITE, &dwProt);

                    Obj->VTable[(int)Target] = Detour;

                    DWORD dwTemp;
                    VirtualProtect(&Obj->VTable[(int)Target], sizeof(void*), dwProt, &dwTemp);
                }
            }
        }
    }

    static void Patch(uintptr_t Target, uintptr_t Byte)
    {
        DWORD OldProtect;

        unsigned char v = Byte;
        VirtualProtect(reinterpret_cast<LPVOID>(Target), 1, PAGE_EXECUTE_READWRITE, &OldProtect);

        *reinterpret_cast<unsigned char*>(Target) = v;
        VirtualProtect(reinterpret_cast<LPVOID>(Target), 1, OldProtect, &OldProtect);
    }

    static uint8_t* AllocateNearbyPage(void* targetAddr)
    {
        SYSTEM_INFO SysInfo;

        GetSystemInfo(&SysInfo);

        const uint64_t PageSize = SysInfo.dwPageSize;
        const uint64_t StartAddr = (uint64_t(targetAddr) & ~(PageSize - 1));
        const uint64_t MinAddr = min(StartAddr - 0x7FFFFF00, (uint64_t)SysInfo.lpMinimumApplicationAddress);
        const uint64_t MaxAddr = max(StartAddr + 0x7FFFFF00, (uint64_t)SysInfo.lpMaximumApplicationAddress);
        const uint64_t StartPage = (StartAddr - (StartAddr % PageSize));

        for (uint64_t PageOffset = 1; PageOffset; PageOffset++)
        {
            uint64_t ByteOffset = PageOffset * PageSize;
            uint64_t HighAddr = StartPage + ByteOffset;
            uint64_t LowAddr = (StartPage > ByteOffset) ? StartPage - ByteOffset : 0;

            bool NeedsExit = HighAddr > MaxAddr && LowAddr < MinAddr;

            if (HighAddr < MaxAddr)
            {
                if (void* OutAddr = VirtualAlloc((void*)HighAddr, PageSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))
                {
                    return (uint8_t*)OutAddr;
                }
            }

            if (LowAddr > MinAddr)
            {
                if (void* OutAddr = VirtualAlloc((void*)LowAddr, PageSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))
                {
                    return (uint8_t*)OutAddr;
                }
            }

            if (NeedsExit)
            {
                break;
            }
        }

        return nullptr;
    }

    static void Rel32(uintptr_t Target, void* Detour, void** Original = nullptr)
    {
        auto Impl = (uint8*)(Target);

        auto NearPage = AllocateNearbyPage(Impl);

        if (!NearPage)
        {
            return;
        }

        uint8_t Shellcode[] =
        {
            0xFF, 0x25, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
        };

        if (Detour != NULL)
        {
            memcpy(Shellcode + 6, &Detour, 8);
            memcpy(NearPage, Shellcode, sizeof(Shellcode));

            auto Offset = NearPage - (Impl + (int)5);

            memcpy(Impl + 1, &Offset, sizeof(int));
        }
        else
        {
            memset(Impl, 0x90, sizeof(int) + 1);
        }
    }
};

static std::string ToMultiByte(const UC::xstring& str)
{
    return std::string(str.begin(), str.end());
}

static std::wstring ToWString(const UC::xstring& str)
{
    std::string narrow(str.begin(), str.end());
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, narrow.c_str(), -1, nullptr, 0);
    std::wstring wide(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, narrow.c_str(), -1, wide.data(), size_needed);
    return wide;
}

struct FParseConditionResult
{
    bool bMatch;
    size_t NextStart;
};

static FParseConditionResult ParseCondition(UC::xstring Condition, const FGameplayTagContainer& TargetTags, const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& ContextTags)
{
    size_t CondTypeStart = -1, CondTypeEnd = -1, NextCond = -1;
    for (auto& c : Condition)
    {
        if (c == '>' || c == '<' || c == '=' || c == '&')
        {
            CondTypeStart = static_cast<size_t>(&c - Condition.data());
        }
        else if (CondTypeStart != -1 && (c != '>' && c != '<' && c != '=' && c != '&'))
        {
            CondTypeEnd = static_cast<size_t>(&c - Condition.data());
        }
        else if (CondTypeEnd != -1 && (c == '=' || c == '&'))
        {
            NextCond = static_cast<size_t>(&c - Condition.data());
        }
        if (CondTypeStart != -1 && CondTypeEnd != -1 && NextCond != -1) break;
    }
    if (CondTypeStart == UC::xstring::npos)
    {
        CondTypeStart = Condition.find(" ");
        if (CondTypeStart == UC::xstring::npos)
        {
            return { false, NextCond };
        }
        CondTypeStart++;
        if (CondTypeEnd == UC::xstring::npos)
            CondTypeEnd = Condition.find(" ", CondTypeStart);
        NextCond = Condition.find("&&", CondTypeEnd + 1);
        if (NextCond == UC::xstring::npos)
            NextCond = Condition.find("||", CondTypeEnd + 1);
    }
    else if (CondTypeEnd == UC::xstring::npos)
    {
        CondTypeEnd = CondTypeStart + 1;
    }
    auto Left = Condition.substr(0, CondTypeStart - 1);
    auto CondType = Condition.substr(CondTypeStart, CondTypeEnd - CondTypeStart);
    auto Right = Condition.substr(CondTypeEnd + 1, NextCond == UC::xstring::npos ? NextCond : (Condition.substr(NextCond - 1, 1) == " " ? NextCond - 1 : NextCond) - CondTypeEnd - 1);

    if (ToMultiByte(CondType) == "HasTag" || ToMultiByte(CondType) == "MissingTag")
    {
        FGameplayTagContainer Container;
        std::string LeftStr = ToMultiByte(Left);
        if (LeftStr == "Target.Tags")
        {
            Container = TargetTags;
        }
        else if (LeftStr == "Source.Tags")
        {
            Container = SourceTags;
        }
        else if (LeftStr == "Context.Tags")
        {
            Container = ContextTags;
        }
        else
        {
            return { false, NextCond };
        }

        FGameplayTag Tag(UKismetStringLibrary::Conv_StringToName(ToWString(Right).c_str()));

        if (ToMultiByte(CondType) == "HasTag")
        {
            bool hasTag = Container.HasTag(Tag);
            return { hasTag, NextCond };
        }
        else
        {
            bool missingTag = !Container.HasTag(Tag);
            return { missingTag, NextCond };
        }
    }

    return { false, NextCond };
}

template <class T>
T* CastFromUClass(UObject* t) {
    return t->IsA<T>() ? (T*)t : nullptr;
}

template <class T>
T* CastFromUClass(UClass* Class, UObject* t) {
    return t->IsA(Class) ? (T*)t : nullptr;
}

inline int ClipSizeForDef(UFortWeaponItemDefinition* Def)
{
    if (!Def) return 0;

    for (auto& Pair : (TMap<SDK::FName, FFortRangedWeaponStats*>) Def->WeaponStatHandle.DataTable->RowMap)
    {
        if (Def->WeaponStatHandle.RowName.ComparisonIndex && Pair.Value() && Def->WeaponStatHandle.RowName.ComparisonIndex == Pair.Key().ComparisonIndex) return Pair.Value()->ClipSize;
    }

    return 0;
}


static bool IsConditionMet(const UC::FString& InCondition, const FGameplayTagContainer& TargetTags, const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& ContextTags)
{
    std::string TempCondition = InCondition.ToString();
    UC::xstring Condition(TempCondition.begin(), TempCondition.end());
    if (Condition.empty())
    {
        return true;
    }

    FParseConditionResult Result = ParseCondition(Condition, TargetTags, SourceTags, ContextTags);

    if (Result.NextStart != UC::xstring::npos)
    {
    loop:
        if (Result.NextStart == UC::xstring::npos)
        {
            return Result.bMatch;
        }
        auto Start = Condition.substr(Result.NextStart, 2);
        if (ToMultiByte(Start) == "&&")
        {
            Condition = Condition.substr(Result.NextStart + 2);
            if (Condition.substr(0, 1) == " ")
                Condition = Condition.substr(1);
            auto LastResult = Result;
            Result = ParseCondition(Condition, TargetTags, SourceTags, ContextTags);
            if (!LastResult.bMatch || !Result.bMatch)
                Result.bMatch = false;
            goto loop;
        }

        else if (ToMultiByte(Start) == "||")
        {
            Condition = Condition.substr(Result.NextStart + 2);
            if (Condition.substr(0, 1) == " ")
                Condition = Condition.substr(1);
            auto LastResult = Result;
            Result = ParseCondition(Condition, TargetTags, SourceTags, ContextTags);
            if (LastResult.bMatch || Result.bMatch)
                Result.bMatch = true;
            goto loop;
        }
        else
        {
            return Result.bMatch;
        }
    }

    return Result.bMatch;
}

class FOutputDevice
{
public:
    bool bSuppressEventTag;
    bool bAutoEmitLineTerminator;
    uint8_t _Padding1[0x6];
};


struct FOutParmRec
{
    UProperty* Property;
    uint8* PropAddr;
    FOutParmRec* NextOutParm;
};

class FFrame : public FOutputDevice
{
public:
    void** VTable;
    UFunction* Node;
    UObject* Object;
    uint8* Code;
    uint8* Locals;
    UProperty* MostRecentProperty;
    uint8_t* MostRecentPropertyAddress;
    uint8* MostRecentPropertyContainer;
    TArray<void*> FlowStack;
    FFrame* PreviousFrame;
    FOutParmRec* OutParms;
    uint8_t _Padding1[0x18]; // wtf else do they store here
    UField* PropertyChainForCompiledIn;
    UFunction* CurrentNativeFunction;
    FFrame* PreviousTrackingFrame;
    bool bArrayContextFailed;

public:
    void StepCompiledIn(void* const Result, bool ForceExplicitProp = false);

    template <typename T>
    T& StepCompiledInRef() {
        T TempVal{};
        MostRecentPropertyAddress = nullptr;

        if (Code)
        {
            ((void (*)(FFrame*, UObject*, void* const))(InSDKUtils::GetImageBase() + 0x20037A0))(this, Object, &TempVal);
        }
        else
        {
            UField* _Prop = PropertyChainForCompiledIn;
            PropertyChainForCompiledIn = _Prop->Next;
            ((void (*)(FFrame*, void* const, UField*))(InSDKUtils::GetImageBase() + 0x20037D0))(this, &TempVal, _Prop);
        }

        return MostRecentPropertyAddress ? *(T*)MostRecentPropertyAddress : TempVal;
    }

    void IncrementCode();
};

inline void FFrame::StepCompiledIn(void* const Result, bool ForceExplicitProp)
{
    if (Code && !ForceExplicitProp)
    {
        ((void (*)(FFrame*, UObject*, void* const))(InSDKUtils::GetImageBase() + 0x20037A0))(this, Object, Result);
    }
    else
    {
        UField* _Prop = PropertyChainForCompiledIn;
        PropertyChainForCompiledIn = _Prop->Next;
        ((void (*)(FFrame*, void* const, UField*))(InSDKUtils::GetImageBase() + 0x20037D0))(this, Result, _Prop);
    }
}


inline void FFrame::IncrementCode() {
    Code = (uint8_t*)(__int64(Code) + (bool)Code);
}

static_assert(offsetof(FFrame, Object) == 0x18, "FFrame::Object offset is wrong!");
static_assert(offsetof(FFrame, Code) == 0x20, "FFrame::Code offset is wrong!");
static_assert(offsetof(FFrame, PropertyChainForCompiledIn) == 0x80, "FFrame::PropertyChainForCompiledIn offset is wrong!");
static_assert(offsetof(FFrame, PropertyChainForCompiledIn) == 0x80, "FFrame::PropertyChainForCompiledIn offset is wrong!");

inline std::vector<void(*)()> _HookFuncs;
#define DefHookOg(_Rt, _Name, ...) static inline _Rt (*_Name##OG)(##__VA_ARGS__); static _Rt _Name(##__VA_ARGS__); 
#define DefUHookOg(_Name) static inline void (*_Name##OG)(UObject*, FFrame&); static void _Name(UObject*, FFrame&); 
#define DefUHookOgRet(_Rt, _Name) static inline void (*_Name##OG)(UObject*, FFrame&, _Rt*); static void _Name(UObject *, FFrame&, _Rt*);
#define callOG(_Tr, _Fn, _Th, ...) ([&](){ _Fn->ExecFunction = (UFunction::FNativeFuncPtr) _Th##OG; _Tr->_Th(##__VA_ARGS__); _Fn->ExecFunction = (UFunction::FNativeFuncPtr) _Th; })()
#define callOGWithRet(_Tr, _Fn, _Th, ...) ([&](){ _Fn->ExecFunction = (UFunction::FNativeFuncPtr) _Th##OG; auto _Rt = _Tr->_Th(##__VA_ARGS__); _Fn->ExecFunction = (UFunction::FNativeFuncPtr) _Th; return _Rt; })()