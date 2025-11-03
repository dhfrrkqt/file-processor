#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <time.h>

#define BUF_SIZE 256

int main(int argc, char *argv[]) {
    if (argc < 3) {
        printf("사용법: %s <input_file> <mode>\n", argv[0]);
        return 1;
    }

    const char *input_file = argv[1];
    const char *mode = argv[2];

    int fdCS = open("CSfifo", O_WRONLY);
    int fdSC = open("SCfifo", O_RDONLY);

    if (fdCS == -1 || fdSC == -1) {
        perror("FIFO OPEN ERROR");
        exit(1);
    }

    // 서버에 모드 먼저 전송
    write(fdCS, mode, strlen(mode) + 1);

    FILE *fp = fopen(input_file, "r");
    if (!fp) {
        perror("파일 열기 실패");
        close(fdCS);
        close(fdSC);
        return 1;
    }

    char buf[BUF_SIZE];
    char result[BUF_SIZE];
    int line_count = 0;
    clock_t start_time, end_time;

    start_time = clock();

    // 한 줄씩 읽어서 서버로 전송
    while (fgets(buf, sizeof(buf), fp)) {
        write(fdCS, buf, strlen(buf) + 1);
        line_count++;

        // 서버로부터 처리 결과 받기
        ssize_t n = read(fdSC, result, sizeof(result));
        if (n <= 0) break;
        result[n] = '\0';

        printf("%d번째 줄 결과 수신: %s\n", line_count, result);
    }

    // 처리 종료 신호 전송
    strcpy(buf, "END");
    write(fdCS, buf, strlen(buf) + 1);

    end_time = clock();

    // 통계 출력
    double elapsed = (double)(end_time - start_time) / CLOCKS_PER_SEC;
    printf("=== 처리 통계 ===\n");
    printf("처리 모드: %s\n", mode);
    printf("처리한 줄 수: %d줄\n", line_count);
    printf("소요 시간: %.2f초\n", elapsed);

    fclose(fp);
    close(fdCS);
    close(fdSC);

    return 0;
}
