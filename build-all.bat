mkdir build
cd build

cmake -DPROJECT_NAME="VideoLow" ..
if errorlevel 1 exit /b 1
cmake --build . --config Release
if errorlevel 1 exit /b 1

if not defined CI pause