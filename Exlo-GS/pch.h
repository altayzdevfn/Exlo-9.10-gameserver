// pch.h: This is a precompiled header file.
// Files listed below are compiled only once, improving build performance for future builds.
// This also affects IntelliSense performance, including code completion and many code browsing features.
// However, files listed here are ALL re-compiled if any one of them is updated between builds.
// Do not add files here that you will be updating frequently as this negates the performance advantage.

#ifndef PCH_H
#define PCH_H

// add headers that you want to pre-compile here
#include <windows.h>
#include <thread>
#include <iostream>
#include <algorithm>
#include <numeric>
#include <map>
#include <intrin.h>
#include <sstream>
#include <array>
#include <tlhelp32.h>
#include <future>
#include <iomanip>  
#include <set>
#include "MinHook.h"

#include "SDK/UnrealContainers.hpp"
#include "SDK/SDK/Basic.hpp"
#include "SDK/SDK/CoreUObject_classes.hpp"
#include "SDK/SDK/CoreUObject_structs.hpp"
#include "SDK/SDK/Engine_classes.hpp"
#include "SDK/SDK/Engine_structs.hpp"
#include "SDK/SDK/FortniteGame_classes.hpp"
#include "SDK/SDK/FortniteGame_structs.hpp"

using namespace std;
using namespace SDK;
using namespace UC;
template <class X>
using xset = set<X, TMemoryAllocator<X>>;
template <class X>
using xvector = vector<X, TMemoryAllocator<X>>;
template <class X, class Y>
using xmap = map<X, Y, less<X>, TMemoryAllocator<pair<const X, Y>>>;

#endif //PCH_H
