#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <string.h>
#include <ctype.h>

#define MAX_LINE 100       // 최대 줄 수
#define BUF_SIZE 256       // 한 줄 최대 글자 수

#define CSFIFO "CSfifo"
#define SCFIFO "SCfifo"

int main() {
    // 기존 FIFO 삭제 후 새로 생성
    unlink(CSFIFO);
    unlink(SCFIFO);

    if (mkfifo(CSFIFO, 0666) < 0) perror("mkfifo CSfifo");
    if (mkfifo(SCFIFO, 0666) < 0) perror("mkfifo SCfifo");

    int fdCS = open(CSFIFO, O_RDONLY);
    int fdSC = open(SCFIFO, O_WRONLY);

    char mode[BUF_SIZE];          // 처리 모드
    char line[BUF_SIZE];          // 클라이언트에서 받은 한 줄
    char result[BUF_SIZE];        // 처리 결과
    int line_num = 0;             // 현재 줄 번호

    // 모드 먼저 읽기
    read(fdCS, mode, sizeof(mode));

    while (1) {
        ssize_t n = read(fdCS, line, sizeof(line));
        if (n <= 0) break;

        if (strcmp(line, "END") == 0) break;

        line_num++;
        printf("%d번째 줄 처리 중...\n", line_num);

        memset(result, 0, sizeof(result));  // 결과 초기화

        if (strcmp(mode, "count") == 0) {
            int chars = strlen(line);
            int words = 0;
            int in_word = 0;

            for (int i = 0; line[i]; i++) {
                if (line[i] != ' ' && line[i] != '\t' && line[i] != '\n') {
                    if (!in_word) {
                        words++;
                        in_word = 1;
                    }
                } else {
                    in_word = 0;
                }
            }
            snprintf(result, sizeof(result), "Line %d: %d chars, %d words", line_num, chars, words);
        } 
        else if (strcmp(mode, "upper") == 0) {
            for (int i = 0; line[i]; i++) line[i] = toupper(line[i]);
            snprintf(result, sizeof(result), "%s", line);
        } 
        else if (strcmp(mode, "lower") == 0) {
            for (int i = 0; line[i]; i++) line[i] = tolower(line[i]);
            snprintf(result, sizeof(result), "%s", line);
        } 
        else if (strcmp(mode, "reverse") == 0) {
            int len = strlen(line);
            for (int i = 0; i < len / 2; i++) {
                char tmp = line[i];
                line[i] = line[len - i - 1];
                line[len - i - 1] = tmp;
            }
            snprintf(result, sizeof(result), "%s", line);
        }

        // 처리 결과 클라이언트로 전송
        write(fdSC, result, strlen(result) + 1);
    }

    close(fdCS);
    close(fdSC);

    return 0;
}
