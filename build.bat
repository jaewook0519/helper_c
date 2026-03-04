@echo off
chcp 65001 > nul
:: 한글 깨짐 방지를 위해 터미널을 UTF-8로 설정합니다.

:: ==============================================================================
:: 디렉토리 및 컴파일러 설정
:: ==============================================================================
:: 배치 파일이 helper_c 안에 있으므로 하위 폴더명을 바로 적어줍니다.
set SRC_DIR=src
set OBJ_DIR=obj
set BIN_DIR=exe
set CC=gcc
set CFLAGS=-Wall -Wextra -I%SRC_DIR% -g

:: "build clean"을 입력했을 때 정리(Clean) 모드로 분기합니다.
if /I "%1"=="clean" goto clean

:: ==============================================================================
:: 디렉토리 생성
:: ==============================================================================
if not exist "%OBJ_DIR%" mkdir "%OBJ_DIR%"
if not exist "%BIN_DIR%" mkdir "%BIN_DIR%"

echo ========================================
echo 1. 컴파일 진행 중... (소스 -^> 오브젝트)
echo ========================================

:: 헬퍼 모듈 컴파일
%CC% %CFLAGS% -c "%SRC_DIR%\logger.c" -o "%OBJ_DIR%\logger.o"
%CC% %CFLAGS% -c "%SRC_DIR%\ini_helper.c" -o "%OBJ_DIR%\ini_helper.o"
%CC% %CFLAGS% -c "%SRC_DIR%\shm_helper.c" -o "%OBJ_DIR%\shm_helper.o"
%CC% %CFLAGS% -c "%SRC_DIR%\thread_helper.c" -o "%OBJ_DIR%\thread_helper.o"
%CC% %CFLAGS% -c "%SRC_DIR%\tcp_helper.c" -o "%OBJ_DIR%\tcp_helper.o"
%CC% %CFLAGS% -c "%SRC_DIR%\msg_helper.c" -o "%OBJ_DIR%\msg_helper.o"

:: 메인 프로그램 컴파일
%CC% %CFLAGS% -c "%SRC_DIR%\watchdog.c" -o "%OBJ_DIR%\watchdog.o"
%CC% %CFLAGS% -c "%SRC_DIR%\sample_host.c" -o "%OBJ_DIR%\sample_host.o"
%CC% %CFLAGS% -c "%SRC_DIR%\sample_client.c" -o "%OBJ_DIR%\sample_client.o"

echo ========================================
echo 2. 링크 진행 중... (오브젝트 -^> 실행 파일)
echo ========================================

echo [1/3] Watchdog 빌드 중...
%CC% %CFLAGS% -o "%BIN_DIR%\watchdog.exe" "%OBJ_DIR%\watchdog.o" "%OBJ_DIR%\logger.o" "%OBJ_DIR%\ini_helper.o" "%OBJ_DIR%\shm_helper.o" "%OBJ_DIR%\thread_helper.o"

echo [2/3] Host 빌드 중...
:: shm_helper.o 추가 및 윈도우 네트워크 라이브러리(-lws2_32) 링크
%CC% %CFLAGS% -o "%BIN_DIR%\sample_host.exe" "%OBJ_DIR%\sample_host.o" "%OBJ_DIR%\logger.o" "%OBJ_DIR%\shm_helper.o" "%OBJ_DIR%\tcp_helper.o" "%OBJ_DIR%\msg_helper.o" "%OBJ_DIR%\thread_helper.o" -lws2_32

echo [3/3] Client 빌드 중...
:: shm_helper.o 추가 및 윈도우 네트워크 라이브러리(-lws2_32) 링크
%CC% %CFLAGS% -o "%BIN_DIR%\sample_client.exe" "%OBJ_DIR%\sample_client.o" "%OBJ_DIR%\logger.o" "%OBJ_DIR%\shm_helper.o" "%OBJ_DIR%\tcp_helper.o" "%OBJ_DIR%\msg_helper.o" "%OBJ_DIR%\thread_helper.o" -lws2_32

echo ========================================
echo 빌드가 성공적으로 완료되었습니다! (exe 폴더 확인)
echo ========================================
goto :eof

:: ==============================================================================
:: 정리 (Clean) 루틴
:: ==============================================================================
:clean
echo 정리(Clean)를 시작합니다...
if exist "%OBJ_DIR%" rmdir /s /q "%OBJ_DIR%"
if exist "%BIN_DIR%" rmdir /s /q "%BIN_DIR%"
echo 정리가 완료되었습니다.
goto :eof