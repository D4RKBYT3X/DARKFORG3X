@echo off
setlocal
pushd "%~dp0"
cl /nologo /EHsc /std:c++17 /O2 /MT /LD Backend.cpp d3d12.lib psapi.lib /link /DEF:Backend.def /IMPLIB:Darkforge.Backend.lib /OUT:Darkforge.Backend.dll
if errorlevel 1 exit /b 1
cl /nologo /EHsc /std:c++17 /O2 /MT /DUNICODE /D_UNICODE Renderer.cpp d3d11.lib dxgi.lib d3dcompiler.lib user32.lib /link /SUBSYSTEM:WINDOWS /OUT:Renderer.exe
if errorlevel 1 exit /b 1
cl /nologo /EHsc /std:c++17 /O2 /MT /LD MemBridge.cpp Darkforge.Backend.lib /link /IMPLIB:XMemBridge.lib /OUT:xmem.dll
if errorlevel 1 exit /b 1
cl /nologo /EHsc /std:c++17 /O2 /MT /LD GraphicsBridge.cpp d3d12.lib /link /DEF:GraphicsBridge.def /IMPLIB:GraphicsBridge.lib /OUT:d3d12_xs.dll
if errorlevel 1 exit /b 1
cl /nologo /EHsc /std:c++17 /O2 /MT /DUNICODE /D_UNICODE Renderer12.cpp XMemBridge.lib GraphicsBridge.lib Darkforge.Backend.lib d3d12.lib dxgi.lib d3dcompiler.lib user32.lib /link /SUBSYSTEM:WINDOWS /OUT:Renderer12.exe
if errorlevel 1 exit /b 1
popd
exit /b 0
