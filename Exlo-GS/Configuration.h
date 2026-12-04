#pragma once
#include "pch.h"

class Configuration
{
public:
	static inline bool bIsLateGame = false;
	static inline bool bIsGameStarted = false; // DO NOT TOUCH
	static inline bool bIs1V1Map = false;

	static inline bool bIsProd = false; // Sends API requests
	static inline bool bIsRestarting = false; // DO NOT TOUCH

	static inline std::string Region = "EU";
	static inline std::string Playlist = "playlist_showdownalt_solo";
	static inline std::string SeleniumURL = "http://45.92.217.51:81";
	static inline std::string SeleniumKey = "7f2a91c0e34b4d8aa6c1e0a9f3";
};