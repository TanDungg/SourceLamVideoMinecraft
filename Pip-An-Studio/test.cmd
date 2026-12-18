@echo off
setlocal
cd /d "%~dp0"
if not exist output mkdir output
powershell.exe -NoProfile -Command "Get-CimInstance Win32_Processor | Select-Object Name,NumberOfCores,NumberOfLogicalProcessors; Get-CimInstance Win32_ComputerSystem | Select-Object @{Name='RAM_GB';Expression={[math]::Round($_.TotalPhysicalMemory/1GB,1)}} | Format-List; Get-CimInstance Win32_VideoController | Select-Object Name | Format-Table" > output\hardware.txt
type output\hardware.txt
where py >nul 2>&1
if errorlevel 1 (
 python studio.py rain
) else (
 py -3 studio.py rain
)
if errorlevel 1 echo See README.md for prerequisites.
pause
