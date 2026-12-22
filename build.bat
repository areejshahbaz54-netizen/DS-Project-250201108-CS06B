@echo off
REM ==========================================================================
REM  WordHunt one-click build (Windows + MinGW g++).
REM  Produces: wordhunt.exe, benchmark.exe, generate_words.exe, plot_svg.exe
REM ==========================================================================
setlocal
set CXX=g++
set FLAGS=-std=c++14 -O2 -Wall -Isrc
set CORE=src\wordle.cpp src\dynamic_array.cpp src\trie.cpp src\bitset_index.cpp src\dataset.cpp

echo Building wordhunt.exe ...
%CXX% %FLAGS% %CORE% src\main.cpp -o wordhunt.exe || goto :error

echo Building benchmark.exe ...
%CXX% %FLAGS% %CORE% benchmarks\benchmark.cpp -o benchmark.exe -lpsapi || goto :error

echo Building generate_words.exe ...
%CXX% %FLAGS% data_scripts\generate_words.cpp -o generate_words.exe || goto :error

echo Building plot_svg.exe ...
%CXX% %FLAGS% benchmarks\plot_svg.cpp -o plot_svg.exe || goto :error

echo.
echo Build OK.  Next:
echo   generate_words.exe --count 120000 --out data\words_full.txt
echo   benchmark.exe
echo   plot_svg.exe
echo   wordhunt.exe
goto :eof

:error
echo.
echo BUILD FAILED.
exit /b 1
