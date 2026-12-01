#include "ui.h" // 화면과 소리를 처리하는 함수 사용

int board[15][15]; // 0은 빈칸, 1은 흑돌, 2는 백돌
int x = 7; // 현재 선택한 열
int y = 7; // 현재 선택한 행
int turn = 1; // 1은 흑돌 차례, 2는 백돌 차례
int count = 0; // 놓은 돌의 개수
int winner = 0; // 0은 진행 중, 1은 흑돌 승리, 2는 백돌 승리, 3은 무승부
int paused = 0; // 0은 진행 중, 1은 일시정지
int lastX = -1; // 마지막으로 놓은 돌의 열
int lastY = -1; // 마지막으로 놓은 돌의 행
int notice = 0; // 1이면 이미 돌이 있는 자리라는 안내 표시

void Reset(void) {
    for(int i = 0; i < 15; i++) {
        for(int j = 0; j < 15; j++) {
            board[i][j] = 0; // 모든 칸을 빈칸으로 만들기
        }
    }

    x = 7; // 선택 위치를 가운데 열로 이동
    y = 7; // 선택 위치를 가운데 행으로 이동
    turn = 1; // 흑돌부터 시작
    count = 0; // 돌 개수 초기화
    winner = 0; // 승리 상태 초기화
    paused = 0; // 일시정지 해제
    lastX = -1; // 마지막 돌 위치 초기화
    lastY = -1; // 마지막 돌 위치 초기화
    notice = 0; // 안내 지우기
}

int CheckWin(void) {
    int dx[4] = {1, 0, 1, 1}; // 가로, 세로, 오른쪽 아래, 오른쪽 위
    int dy[4] = {0, 1, 1, -1}; // 네 방향의 행 변화량

    for(int i = 0; i < 4; i++) {
        int same = 1; // 방금 놓은 돌을 포함해 시작
        int nx = x + dx[i]; // 확인할 다음 열
        int ny = y + dy[i]; // 확인할 다음 행

        while(nx >= 0 && nx < 15 && ny >= 0 && ny < 15) {
            if(board[ny][nx] != turn) break; // 다른 색이나 빈칸이면 멈추기
            same++; // 같은 색 돌을 하나 더 세기
            nx = nx + dx[i]; // 같은 방향의 다음 열로 이동
            ny = ny + dy[i]; // 같은 방향의 다음 행으로 이동
        }

        nx = x - dx[i]; // 처음 위치에서 반대 방향의 열
        ny = y - dy[i]; // 처음 위치에서 반대 방향의 행

        while(nx >= 0 && nx < 15 && ny >= 0 && ny < 15) {
            if(board[ny][nx] != turn) break; // 다른 색이나 빈칸이면 멈추기
            same++; // 반대편에 이어진 같은 색 돌도 세기
            nx = nx - dx[i]; // 반대 방향의 다음 열로 이동
            ny = ny - dy[i]; // 반대 방향의 다음 행으로 이동
        }

        if(same >= 5) return 1; // 같은 색이 다섯 개 이상 이어지면 승리
    }

    return 0; // 네 방향 모두 확인했지만 승리하지 못함
}

int Place(void) {
    if(paused == 1 || winner != 0) return 0; // 멈췄거나 끝났으면 놓지 않기

    if(board[y][x] != 0) {
        notice = 1; // 이미 돌이 있다는 안내 표시
        return 0; // 돌과 차례를 바꾸지 않기
    }

    board[y][x] = turn; // 현재 사람의 돌 놓기
    lastX = x; // 마지막으로 놓은 열 저장
    lastY = y; // 마지막으로 놓은 행 저장
    count++; // 놓은 돌의 개수 증가
    notice = 0; // 이전 안내 지우기

    if(CheckWin() == 1) {
        winner = turn; // 현재 사람을 승자로 저장
    }
    else if(count == 225) {
        winner = 3; // 15 곱하기 15칸이 다 찼으면 무승부
    }
    else {
        if(turn == 1) {
            turn = 2; // 흑돌 다음에는 백돌 차례
        }
        else {
            turn = 1; // 백돌 다음에는 흑돌 차례
        }
    }

    return 1; // 돌을 정상적으로 놓았다는 뜻
}

int main(void) {
    if(OpenWindow() == 0) return 1; // 창을 열지 못하면 종료

    while(1) {
        ShowBoard(); // 현재 오목판과 차례를 화면에 표시
        int key = ReadKey(); // 사용자가 누른 키 받기

        if(key == KEY_QUIT) {
            break; // 나가기를 누르면 반복 종료
        }
        else if(key == KEY_AGAIN) {
            Reset(); // 처음 상태로 다시 시작
        }
        else if(key == KEY_PAUSE) {
            if(winner == 0) {
                if(paused == 0) {
                    paused = 1; // 진행 중이면 정지
                }
                else {
                    paused = 0; // 정지 중이면 계속
                }
            }
        }
        else if(paused == 0 && winner == 0) {
            notice = 0; // 이동하거나 착수하기 전에 이전 안내 지우기

            if(key == KEY_UP && y > 0) {
                y--; // 위로 한 칸 이동
            }
            else if(key == KEY_DOWN && y < 14) {
                y++; // 아래로 한 칸 이동
            }
            else if(key == KEY_LEFT && x > 0) {
                x--; // 왼쪽으로 한 칸 이동
            }
            else if(key == KEY_RIGHT && x < 14) {
                x++; // 오른쪽으로 한 칸 이동
            }
            else if(key == KEY_PLACE) {
                if(Place() == 1) {
                    PlayStoneSound(); // 돌을 놓았을 때만 탁 효과음 재생
                }
            }
        }
    }

    CloseWindow(); // 게임 창 닫기
    return 0; // 프로그램 정상 종료
}
