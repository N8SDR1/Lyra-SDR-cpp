@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0.."
"C:\Qt\Tools\CMake_64\bin\cmake.exe" -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_PREFIX_PATH=C:/Qt/6.11.1/msvc2022_64 -DLYRA_WITH_ASIO=ON -DLYRA_APP_NAME=Lyra-WDSP22-Test "-DLYRA_NATIVE_DIR=Y:/Claude local/SDRProject/Lyra-P2/_backups/wdsp-2.2.0-trial/native" || exit /b 1
"C:\Qt\Tools\CMake_64\bin\cmake.exe" --build build --target %* -j 10 || exit /b 1
exit /b 0
