@echo off
setlocal

REM ---------------------------------------------------------------------------------------
REM Regenerates the Visual Studio solution that Rider opens.
REM
REM Rider cannot open a CMake project -- its C++ project model is MSBuild -- so CMake
REM generates build\vs2022\<Project>.sln and Rider consumes that. Run this after ADDING or
REM REMOVING a source file in CMakeLists.txt. Editing an existing file needs nothing; just
REM build in Rider.
REM
REM Double-click it, or run it from any shell including Rider's own terminal, from any
REM working directory. It does NOT need a Visual Studio developer prompt: the Visual Studio
REM generator locates MSVC by itself. (The Ninja presets DO need one, which is why they are
REM not what this runs.)
REM
REM It waits for a keypress at the end so that a double-clicked window does not vanish before
REM you can read it. Pass "nopause" to skip that when calling it from a script. Detecting a
REM double-click automatically does not work: Explorer and PowerShell both launch a .cmd
REM through `cmd /c`, so they are indistinguishable from inside.
REM
REM This exists because cmake.exe is not on PATH on a normal Windows box -- it ships inside
REM Visual Studio -- so `cmake --preset vs2022` fails with "not recognized" in every shell
REM except a developer prompt.
REM ---------------------------------------------------------------------------------------

cd /d "%~dp0"

call :FindCMake
if not defined CMAKE_EXE (
    echo.
    echo Could not find cmake.exe.
    echo It ships with Visual Studio 2022, under "Desktop development with C++".
    goto :Finish
)

echo Using %CMAKE_EXE%
echo.
"%CMAKE_EXE%" --preset vs2022
if errorlevel 1 (
    echo.
    echo Generation FAILED -- see the error above.
    goto :Finish
)

echo.
echo Done. Open the .sln in build\vs2022\ with Rider.
goto :Finish


:FindCMake
REM Prefer whatever is on PATH, in case one is installed properly later; otherwise ask
REM vswhere where Visual Studio is and take the copy bundled with it.
set "CMAKE_EXE="
where cmake.exe >nul 2>&1
if not errorlevel 1 (
    set "CMAKE_EXE=cmake.exe"
    exit /b
)

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" exit /b

for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do (
    if exist "%%i\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" (
        set "CMAKE_EXE=%%i\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
    )
)
exit /b


:Finish
if /i "%~1"=="nopause" exit /b
pause
exit /b
