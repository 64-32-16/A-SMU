@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
if not exist tmp\range-tests mkdir tmp\range-tests
cl /nologo /EHsc /std:c++14 /Itest\host /Isrc test\host\scpi_commands.cpp src\Core\Scpi.cpp src\Core\System.cpp src\Core\SettingsPersistence.cpp src\Core\Hardware\SimulationBackend.cpp src\Core\Histogram.cpp src\Core\Buffer.cpp /Fotmp\range-tests\ /Fetmp\range-tests\scpi.exe
if errorlevel 1 exit /b 1
tmp\range-tests\scpi.exe
