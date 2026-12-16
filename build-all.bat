mkdir build
cd build

if exist ..\install rmdir /s /q ..\install
if errorlevel 1 exit /b 1

cmake -DPROJECT_NAME="VideoLow" ..
if errorlevel 1 exit /b 1
cmake --build . --config Release
if errorlevel 1 exit /b 1

cmake --install . --config Release --prefix ..\install
if errorlevel 1 exit /b 1

if not defined CI pause