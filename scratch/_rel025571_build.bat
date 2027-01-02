@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "Y:\Claude local\SDRProject\Lyra-P2"
"C:\Qt\Tools\CMake_64\bin\cmake.exe" -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_PREFIX_PATH=C:/Qt/6.11.1/msvc2022_64 -DLYRA_WITH_ASIO=ON || exit /b 1
"C:\Qt\Tools\CMake_64\bin\cmake.exe" --build build --target lyra test_monitor_filter test_tx_audio_tap test_key_shortcuts test_cw_swr test_midi_engine test_wav_io test_clip_bank test_recorder test_replay test_player test_oc_control test_profile test_profile_rack test_clip_recorder test_band_jump test_power_coupler test_p2_g2_profile test_ivac -j 10 || exit /b 1
set PATH=C:\Qt\6.11.1\msvc2022_64\bin;%PATH%
build\test_midi_engine.exe data\midi\ctr2-max.json data\midi\hercules-djcontrol-compact.json || exit /b 1
for %%T in (test_monitor_filter test_tx_audio_tap test_key_shortcuts test_cw_swr test_wav_io test_clip_bank test_recorder test_replay test_player test_oc_control test_profile test_profile_rack test_clip_recorder test_band_jump test_power_coupler test_p2_g2_profile test_ivac) do (
  echo == %%T
  build\%%T.exe || exit /b 1
)
"C:\Program Files (x86)\Inno Setup 6\ISCC.exe" installer\lyra.iss || exit /b 1
dir dist\Lyra-Setup-0.25.57.1.exe
exit /b 0
