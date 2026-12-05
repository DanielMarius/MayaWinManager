#pragma once

#include "maya_install_policy.h"
#include <filesystem>
#include <shlobj.h>
#include <shobjidl.h>
#include <string>
#include <windows.h>

inline std::filesystem::path NativeDefaultMayaInstallPath()
{
    PWSTR programFiles = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_ProgramFiles, KF_FLAG_DEFAULT, nullptr, &programFiles)) && programFiles)
    {
        std::filesystem::path root = std::filesystem::path(programFiles) / L"Maya-XS";
        CoTaskMemFree(programFiles);
        return root;
    }
    return std::filesystem::path(L"C:\\Program Files\\Maya-XS");
}

inline bool NativePickMayaInstallPath(HWND owner, const std::filesystem::path &current,
                                      std::filesystem::path &selected)
{
    IFileOpenDialog *dialog = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&dialog))) || !dialog)
        return false;

    DWORD options = 0;
    HRESULT result = dialog->GetOptions(&options);
    if (SUCCEEDED(result))
        result = dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    if (SUCCEEDED(result))
        result = dialog->SetTitle(L"Choose the parent folder for Maya-XS. A Maya-XS subfolder will be created.");

    std::filesystem::path initial = current.empty() ? NativeDefaultMayaInstallPath().parent_path()
                                                     : current.parent_path();
    IShellItem *folder = nullptr;
    if (SUCCEEDED(result) && !initial.empty() &&
        SUCCEEDED(SHCreateItemFromParsingName(initial.c_str(), nullptr, IID_PPV_ARGS(&folder))))
    {
        dialog->SetFolder(folder);
        folder->Release();
    }

    if (SUCCEEDED(result)) result = dialog->Show(owner);
    if (SUCCEEDED(result))
    {
        IShellItem *item = nullptr;
        result = dialog->GetResult(&item);
        if (SUCCEEDED(result) && item)
        {
            PWSTR path = nullptr;
            result = item->GetDisplayName(SIGDN_FILESYSPATH, &path);
            if (SUCCEEDED(result) && path)
            {
                selected = NativeMayaInstallTargetFromParent(path);
                CoTaskMemFree(path);
            }
            item->Release();
        }
    }

    dialog->Release();
    return SUCCEEDED(result) && !selected.empty();
}
