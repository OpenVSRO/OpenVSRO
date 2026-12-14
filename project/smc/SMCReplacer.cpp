#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <wchar.h>
#include <string>
#include <vector>
#include "resource.h"

static HWND updateDialog;

static int Fail(const wchar_t* message, const std::wstring& path)
{
    if (updateDialog)
    {
        const std::wstring text = path.empty() ? std::wstring(message) : message + (L"\n" + path);
        MessageBoxW(updateDialog, text.c_str(), L"SMC Update Installer", MB_OK | MB_ICONERROR);
    }
    else
        fwprintf(stderr, L"%ls %ls\n", message, path.c_str());
    return 1;
}

static bool ParseUnsigned(const wchar_t* text, ULONGLONG maximum, ULONGLONG& value)
{
    value = 0;
    if (!*text)
        return false;
    for (; *text; ++text)
    {
        if (*text < L'0' || *text > L'9')
            return false;
        unsigned int digit = *text - L'0';
        if (value > (maximum - digit) / 10)
            return false;
        value = value * 10 + digit;
    }
    return true;
}

static bool MatchesArchitecture(const std::wstring& path)
{
    FILE* file = NULL;
    if (_wfopen_s(&file, path.c_str(), L"rb") || !file)
        return false;
    IMAGE_DOS_HEADER dos;
    DWORD signature;
    IMAGE_FILE_HEADER header;
#ifdef _WIN64
    const WORD machine = IMAGE_FILE_MACHINE_AMD64;
#else
    const WORD machine = IMAGE_FILE_MACHINE_I386;
#endif
    const bool valid = fread(&dos, sizeof(dos), 1, file) == 1 && dos.e_magic == IMAGE_DOS_SIGNATURE
        && dos.e_lfanew >= sizeof(dos) && fseek(file, dos.e_lfanew, SEEK_SET) == 0
        && fread(&signature, sizeof(signature), 1, file) == 1 && signature == IMAGE_NT_SIGNATURE
        && fread(&header, sizeof(header), 1, file) == 1 && header.Machine == machine;
    fclose(file);
    return valid;
}

static bool WriteVersion(const std::wstring& root, DWORD version)
{
    wchar_t temporary[MAX_PATH];
    if (!GetTempFileNameW(root.c_str(), L"smv", 0, temporary))
        return false;
    const std::wstring destination = root + L"SMC_Version.dat";
    HANDLE file = CreateFileW(temporary, GENERIC_WRITE, 0, NULL, TRUNCATE_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, NULL);
    DWORD written = 0;
    bool saved = false;
    if (file != INVALID_HANDLE_VALUE)
    {
        saved = WriteFile(file, &version, sizeof(version), &written, NULL)
            && written == sizeof(version) && FlushFileBuffers(file);
        CloseHandle(file);
    }
    if (saved && MoveFileExW(temporary, destination.c_str(),
                            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return true;
    DeleteFileW(temporary);
    return false;
}

static int RunUpdate(int argc, const wchar_t* const* argv)
{
    if (argc == 2 && wcscmp(argv[1], L"--help") == 0)
    {
        wprintf(L"SMCReplacer.exe --apply <version>\n"
                L"SMCReplacer.exe <inherited updater handle> <version>\n");
        return 0;
    }
    if (argc != 3)
        return Fail(L"Usage: SMCReplacer.exe --apply <version>", L"");

    ULONGLONG version;
    if (!ParseUnsigned(argv[2], MAXDWORD, version))
        return Fail(L"Invalid SMC version.", L"");
    const bool restartUpdater = wcscmp(argv[1], L"--apply") != 0;
    if (restartUpdater)
    {
        ULONGLONG handleValue;
        if (!ParseUnsigned(argv[1], static_cast<ULONG_PTR>(-1), handleValue) || !handleValue)
            return Fail(L"Invalid inherited updater handle.", L"");
        HANDLE updater = reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(handleValue));
        const DWORD waited = WaitForSingleObject(updater, 2000);
        CloseHandle(updater);
        if (waited != WAIT_OBJECT_0)
            return Fail(L"The updater did not exit or its inherited handle is unavailable.", L"");
    }

    wchar_t module[MAX_PATH];
    const DWORD length = GetModuleFileNameW(NULL, module, MAX_PATH);
    if (!length || length >= MAX_PATH)
        return Fail(L"Cannot resolve the SMC directory.", L"");
    const std::wstring modulePath(module, length);
    const std::wstring root = modulePath.substr(0, modulePath.find_last_of(L'\\') + 1);
    const std::wstring staging = root + L"temppath";
    const std::wstring updaterPath = root + L"SMCUpdater.exe";
    const DWORD stagingAttributes = GetFileAttributesW(staging.c_str());
    if (stagingAttributes == INVALID_FILE_ATTRIBUTES || !(stagingAttributes & FILE_ATTRIBUTE_DIRECTORY)
        || (stagingAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
        return Fail(L"Cannot open the SMC staging directory.", staging);

    WIN32_FIND_DATAW entry;
    HANDLE search = FindFirstFileW((staging + L"\\*").c_str(), &entry);
    if (search == INVALID_HANDLE_VALUE)
        return Fail(L"Cannot enumerate SMC update files.", staging);
    std::vector<std::wstring> files;
    bool hasUpdater = false;
    do
    {
        if (!(entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        {
            const std::wstring name(entry.cFileName);
            if (entry.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT
                || !_wcsicmp(name.c_str(), L"SMCReplacer.exe")
                || !_wcsicmp(name.c_str(), L"SMC_Version.dat"))
            {
                FindClose(search);
                return Fail(L"Unsupported staged update file.", name);
            }
            const wchar_t* extension = wcsrchr(name.c_str(), L'.');
            if (extension && (!_wcsicmp(extension, L".exe") || !_wcsicmp(extension, L".dll"))
                && !MatchesArchitecture(staging + L"\\" + name))
            {
                FindClose(search);
                return Fail(L"Staged binary has an invalid PE header or the wrong architecture.", name);
            }
            if (!_wcsicmp(name.c_str(), L"SMCUpdater.exe"))
                hasUpdater = true;
            files.push_back(name);
        }
    } while (FindNextFileW(search, &entry));
    const DWORD enumerationError = GetLastError();
    FindClose(search);
    if (enumerationError != ERROR_NO_MORE_FILES || files.empty())
        return Fail(L"No complete list of staged update files was found.", staging);
    if (restartUpdater && !hasUpdater && GetFileAttributesW(updaterPath.c_str()) == INVALID_FILE_ATTRIBUTES)
        return Fail(L"Cannot find the updater to restart.", updaterPath);

    for (size_t i = 0; i < files.size(); ++i)
    {
        const std::wstring source = staging + L"\\" + files[i];
        const std::wstring destination = root + files[i];
        if (!MoveFileExW(source.c_str(), destination.c_str(),
                         MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            return Fail(L"Cannot replace the installed file. Close SMC and retry.", destination);
    }
    if (!WriteVersion(root, static_cast<DWORD>(version)))
        return Fail(L"Cannot write the installed SMC version.", root);
    RemoveDirectoryW(staging.c_str());

    if (restartUpdater)
    {
        STARTUPINFOW startup = {sizeof(startup)};
        PROCESS_INFORMATION process = {};
        if (!CreateProcessW(updaterPath.c_str(), NULL, NULL, NULL, FALSE, 0, NULL, root.c_str(),
                            &startup, &process))
            return Fail(L"The files were updated, but the updater could not restart.", updaterPath);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    return 0;
}

static INT_PTR CALLBACK UpdateDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM)
{
    if (message == WM_INITDIALOG)
    {
        SendDlgItemMessageW(dialog, IDC_SMC_VERSION, EM_SETLIMITTEXT, 10, 0);
        return TRUE;
    }
    if (message == WM_CLOSE || (message == WM_COMMAND && LOWORD(wParam) == IDCANCEL))
    {
        EndDialog(dialog, 0);
        return TRUE;
    }
    if (message == WM_COMMAND && LOWORD(wParam) == IDOK)
    {
        wchar_t version[11];
        GetDlgItemTextW(dialog, IDC_SMC_VERSION, version, ARRAYSIZE(version));
        const wchar_t* arguments[] = {L"SMCReplacer.exe", L"--apply", version};
        updateDialog = dialog;
        const int result = RunUpdate(ARRAYSIZE(arguments), arguments);
        updateDialog = NULL;
        if (!result)
        {
            MessageBoxW(dialog, L"The SMC update was installed.", L"SMC Update Installer",
                        MB_OK | MB_ICONINFORMATION);
            EndDialog(dialog, 0);
        }
        return TRUE;
    }
    return FALSE;
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int)
{
    int count = 0;
    LPWSTR* arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!arguments)
        return 1;
    if (count == 1)
    {
        LocalFree(arguments);
        if (DialogBoxParamW(instance, MAKEINTRESOURCEW(IDD_SMC_REPLACER), NULL, UpdateDialogProc, 0) != -1)
            return 0;
        MessageBoxW(NULL, L"Cannot open the update installer dialog.", L"SMC Update Installer",
                    MB_OK | MB_ICONERROR);
        return 1;
    }
    const int result = RunUpdate(count, arguments);
    LocalFree(arguments);
    return result;
}
