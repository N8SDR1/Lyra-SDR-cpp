@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
cd /d "Y:\Claude local\SDRProject\Lyra-P2"
"C:\Qt\Tools\CMake_64\bin\cmake.exe" -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_PREFIX_PATH=C:/Qt/6.11.1/msvc2022_64 -DLYRA_WITH_ASIO=ON || exit /b 1
"C:\Qt\Tools\CMake_64\bin\cmake.exe" --build build --target lyra -j || exit /b 1
"C:\Qt\Tools\CMake_64\bin\cmake.exe" --build build --target test_midi_engine test_oc_control test_p2_g2_profile test_ivac test_portaudio test_ps_att_hunt test_profile test_profile_rack test_tx_audio_tap test_power_coupler -j || exit /b 1
build\test_midi_engine.exe data\midi\ctr2-max.json data\midi\hercules-djcontrol-compact.json || exit /b 1
build\test_power_coupler.exe || exit /b 1
build\test_oc_control.exe || exit /b 1
build\test_p2_g2_profile.exe || exit /b 1
build\test_ivac.exe || exit /b 1
build\test_profile.exe || exit /b 1
build\test_profile_rack.exe || exit /b 1
build\test_tx_audio_tap.exe || exit /b 1
"C:\Program Files (x86)\Inno Setup 6\ISCC.exe" installer\lyra.iss || exit /b 1
dir dist\Lyra-Setup-0.25.56.2.exe
exit /b 0
