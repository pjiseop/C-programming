#ifndef UI_H
#define UI_H

#define SIZE 15 // 오목판 크기
#define KEY_NONE 0 // 입력 없음
#define KEY_UP 1 // 위로 이동
#define KEY_DOWN 2 // 아래로 이동
#define KEY_LEFT 3 // 왼쪽으로 이동
#define KEY_RIGHT 4 // 오른쪽으로 이동
#define KEY_PLACE 5 // 돌 놓기
#define KEY_PAUSE 6 // 정지 또는 계속
#define KEY_AGAIN 7 // 다시하기
#define KEY_QUIT 8 // 나가기

extern int board[15][15]; // 화면에 보여줄 오목판
extern int x, y, turn; // 선택 위치와 차례
extern int count, winner, paused; // 돌 개수와 게임 상태
extern int lastX, lastY, notice; // 마지막 돌 위치와 안내 상태

int OpenWindow(void); // 창 열기: 성공하면 1, 실패하면 0
void ShowBoard(void); // 현재 오목판 보여주기
int ReadKey(void); // 키보드 또는 버튼 입력 받기
void PlayStoneSound(void); // 탁 효과음 재생
void CloseWindow(void); // 창 닫기

#endif
