#pragma once
// Installs an update the overlay staged in TekkenOverlay\update (overlay/update/Client.h) before the overlay loads.
// Replaced files go to TekkenOverlay\update-previous, which is kept until the next update.

#include <optional>
#include <string>

void Log(const char* format, ...);

bool IsUpdateStaged(const std::wstring& game);
// Returns the installed version, or nothing if no update was staged or it had to be undone.
std::optional<std::string> InstallStagedUpdate(const std::wstring& game);
// Puts back the files the last install replaced and notes the version in TekkenOverlay\update-failed.txt.
void RestorePreviousVersion(const std::wstring& game, const std::string& version);
