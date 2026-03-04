# ==============================================================================
# 디렉토리 설정
# ==============================================================================
ROOT_DIR = helper_c
SRC_DIR = /src
OBJ_DIR = /obj
BIN_DIR = /exe

# ==============================================================================
# 컴파일러 및 기본 옵션
# ==============================================================================
CC = gcc
CFLAGS = -Wall -Wextra -I$(SRC_DIR) -g

# ==============================================================================
# 운영체제 자동 감지 및 플랫폼별 플래그 설정
# ==============================================================================
ifeq ($(OS),Windows_NT)
    # Windows 환경 (MinGW/MSYS2)
    EXT = .exe
    LDFLAGS_WATCHDOG =
    LDFLAGS_HOST     = -lws2_32
    LDFLAGS_CLIENT   = -lws2_32
    # Windows 기본 cmd에서 폴더 생성/삭제 처리용 명령어
    MKDIR = if not exist "$(subst /,\,$1)" mkdir "$(subst /,\,$1)"
    RMDIR = if exist "$(subst /,\,$1)" rmdir /s /q "$(subst /,\,$1)"
else
    # Linux 환경
    EXT =
    LDFLAGS_WATCHDOG = -pthread -lrt
    LDFLAGS_HOST     = -pthread -lrt
    LDFLAGS_CLIENT   = -pthread -lrt
    # Linux 폴더 생성/삭제 처리용 명령어
    MKDIR = mkdir -p $1
    RMDIR = rm -rf $1
endif

# ==============================================================================
# 실행 파일 이름 및 오브젝트 파일 매핑
# ==============================================================================
TARGET_WATCHDOG = $(BIN_DIR)/watchdog$(EXT)
TARGET_HOST     = $(BIN_DIR)/sample_host$(EXT)
TARGET_CLIENT   = $(BIN_DIR)/sample_client$(EXT)

# Watchdog이 필요로 하는 오브젝트 파일들
OBJS_WATCHDOG = $(addprefix $(OBJ_DIR)/, watchdog.o logger.o ini_helper.o shm_helper.o thread_helper.o)

# Host가 필요로 하는 오브젝트 파일들
OBJS_HOST     = $(addprefix $(OBJ_DIR)/, sample_host.o logger.o tcp_helper.o msg_helper.o thread_helper.o)

# Client가 필요로 하는 오브젝트 파일들
OBJS_CLIENT   = $(addprefix $(OBJ_DIR)/, sample_client.o logger.o tcp_helper.o msg_helper.o thread_helper.o)

# ==============================================================================
# 빌드 규칙 (Rules)
# ==============================================================================

# 기본 타겟: 세 개의 프로그램을 모두 빌드
all: dirs $(TARGET_WATCHDOG) $(TARGET_HOST) $(TARGET_CLIENT)

# 디렉토리 생성 규칙
dirs:
	@$(call MKDIR,$(OBJ_DIR))
	@$(call MKDIR,$(BIN_DIR))

# Watchdog 빌드
$(TARGET_WATCHDOG): $(OBJS_WATCHDOG)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS_WATCHDOG)
	@echo "Build complete: $@"

# Host 빌드
$(TARGET_HOST): $(OBJS_HOST)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS_HOST)
	@echo "Build complete: $@"

# Client 빌드
$(TARGET_CLIENT): $(OBJS_CLIENT)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS_CLIENT)
	@echo "Build complete: $@"

# 소스 파일(.c)을 오브젝트 파일(.o)로 컴파일
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# 정리 (Clean)
clean:
	@$(call RMDIR,$(OBJ_DIR))
	@$(call RMDIR,$(BIN_DIR))
	@echo "Clean complete."