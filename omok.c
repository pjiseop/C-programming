/* Windows 창 기반 2인용 오목 / UTF-8로 저장
 * MinGW: gcc -std=c11 -O2 -Wall -Wextra omok.c -o omok.exe -mwindows -lgdi32 -lwinmm
 * MSVC 개발자 명령 프롬프트: cl /nologo /std:c11 /utf-8 omok.c /link /SUBSYSTEM:WINDOWS
 * 화면과 음향 API 참고 자료 (게임 규칙과 화면 배치는 이 파일에서 구현):
 * https://learn.microsoft.com/ko-kr/windows/win32/learnwin32/your-first-windows-program
 * https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-ellipse
 * https://learn.microsoft.com/en-us/windows/win32/multimedia/the-playsound-function
 */
#define SIZE 15 // 오목판은 15행 15열

int board[SIZE][SIZE]; // 0은 빈칸, 1은 흑돌, 2는 백돌
int x = 7, y = 7, turn = 1; // 선택 위치는 중앙, 흑돌부터 시작
int count = 0, winner = 0, paused = 0; // 돌 개수, 승자, 일시정지
int lastX = -1, lastY = -1, notice = 0; // 마지막 착수 위치와 안내 상태

void Reset(void) {
    for(int i = 0; i < SIZE; i++) {
        for(int j = 0; j < SIZE; j++) board[i][j] = 0; // 오목판 비우기
    }
    x = y = SIZE / 2; // 선택 위치를 중앙으로 이동
    turn = 1; // 흑돌부터 시작
    count = winner = paused = notice = 0; // 진행 상태 초기화
    lastX = lastY = -1; // 마지막 착수 표시 지우기
}

void Move(int dx, int dy) {
    if(paused || winner) return; // 정지하거나 종료했으면 이동 금지
    if(x + dx >= 0 && x + dx < SIZE) x += dx; // 가로로 한 칸 이동
    if(y + dy >= 0 && y + dy < SIZE) y += dy; // 세로로 한 칸 이동
    notice = 0; // 이전 안내 지우기
}

int CheckWin(void) {
    int dx[4] = {1, 0, 1, 1}; // 가로, 세로, 두 대각선
    int dy[4] = {0, 1, 1, -1}; // 각 방향의 세로 이동
    for(int i = 0; i < 4; i++) {
        int total = 1; // 방금 놓은 돌부터 세기
        for(int dir = -1; dir <= 1; dir += 2) { // 양쪽 방향 확인
            int nx = x + dx[i] * dir, ny = y + dy[i] * dir;
            while(nx >= 0 && nx < SIZE && ny >= 0 && ny < SIZE && board[ny][nx] == turn) {
                total++; // 같은 색 돌의 개수 증가
                nx += dx[i] * dir; // 다음 칸으로 이동
                ny += dy[i] * dir; // 다음 칸으로 이동
            }
        }
        if(total >= 5) return 1; // 다섯 개 이상 연결되면 승리
    }
    return 0; // 아직 승리하지 않음
}

int Place(void) {
    if(paused || winner) return 0; // 일시정지 또는 종료 상태에서 착수 금지
    if(board[y][x]) {
        notice = 1; // 이미 돌이 있음을 안내
        return 0; // 차례와 돌 개수 유지
    }
    board[y][x] = turn; // 현재 사람의 돌 놓기
    lastX = x; lastY = y; // 마지막 착수 위치 기록
    count++; // 놓은 돌 개수 증가
    notice = 0; // 오류 안내 지우기
    if(CheckWin()) winner = turn; // 승자 기록
    else if(count == SIZE * SIZE) winner = 3; // 빈칸이 없으면 무승부
    else turn = 3 - turn; // 상대방 차례로 변경
    return 1; // 착수 성공
}

#ifndef OMOK_CORE_TEST // 아래는 화면과 음향 처리 부분
#include <windows.h> // Windows 창과 그림 그리기
#include <mmsystem.h> // WAV 효과음 재생
#include <string.h> // 효과음 파일의 머리말 복사
#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "winmm.lib")
#endif

#define WIDTH 1040 // 창 내부 가로 크기
#define HEIGHT 720 // 창 내부 세로 크기
#define LEFT 76 // 첫 번째 교차점의 가로 위치
#define TOP 142 // 첫 번째 교차점의 세로 위치
#define GAP 35 // 교차점 사이 간격

HINSTANCE app; // 프로그램 인스턴스
unsigned char sound[44 + 1103 * 2]; // 짧은 효과음의 WAV 데이터를 메모리에 보관
RECT againButton = {682, 568, 838, 620}; // 다시하기 버튼 범위
RECT exitButton = {852, 568, 1008, 620}; // 나가기 버튼 범위

void Text(HDC dc, int px, int py, int size, COLORREF color, const WCHAR* text, int bold) {
    HFONT font = CreateFontW(-size, 0, 0, 0, bold ? 700 : 400, 0, 0, 0,
                            DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Malgun Gothic");
    HGDIOBJ old = SelectObject(dc, font); // 사용할 글꼴 선택
    SetTextColor(dc, color); // 글자 색 지정
    SetBkMode(dc, TRANSPARENT); // 글자 배경은 투명하게 처리
    TextOutW(dc, px, py, text, lstrlenW(text)); // 한국어 글자 출력
    SelectObject(dc, old); // 이전 글꼴 복구
    DeleteObject(font); // 만든 글꼴 해제
}

void Number(WCHAR* out, int value) {
    WCHAR temp[12]; // 숫자를 거꾸로 저장할 공간
    int n = 0, i = 0; // 숫자 길이와 출력 위치
    do { temp[n++] = (WCHAR)(L'0' + value % 10); value /= 10; } while(value);
    while(n) out[i++] = temp[--n]; // 숫자를 올바른 순서로 복사
    out[i] = 0; // 문자열 끝 표시
}

void Box(HDC dc, int l, int t, int r, int b, COLORREF color, int radius) {
    SelectObject(dc, GetStockObject(DC_BRUSH)); // 기본 브러시 사용
    SelectObject(dc, GetStockObject(DC_PEN)); // 기본 펜 사용
    SetDCBrushColor(dc, color); SetDCPenColor(dc, color); // 테두리와 내부 색
    RoundRect(dc, l, t, r, b, radius, radius); // 모서리가 둥근 사각형
}

void Line(HDC dc, int x1, int y1, int x2, int y2, COLORREF color) {
    SelectObject(dc, GetStockObject(DC_PEN)); // 기본 펜 선택
    SetDCPenColor(dc, color); // 선 색 지정
    MoveToEx(dc, x1, y1, NULL); LineTo(dc, x2, y2); // 두 점 사이 선 그리기
}

void Stone(HDC dc, int cx, int cy, int player, int radius) {
    SelectObject(dc, GetStockObject(DC_BRUSH)); // 원 내부를 칠할 브러시
    SelectObject(dc, GetStockObject(DC_PEN)); // 원 테두리를 그릴 펜
    SetDCBrushColor(dc, RGB(180, 151, 109)); SetDCPenColor(dc, RGB(180, 151, 109));
    Ellipse(dc, cx - radius + 1, cy - radius + 2, cx + radius + 2, cy + radius + 3); // 그림자
    SetDCBrushColor(dc, player == 1 ? RGB(31, 33, 36) : RGB(252, 251, 246)); // 흑백 돌 색
    SetDCPenColor(dc, player == 1 ? RGB(15, 17, 20) : RGB(177, 171, 156)); // 테두리
    Ellipse(dc, cx - radius, cy - radius, cx + radius + 1, cy + radius + 1); // 실제 돌
    SetDCBrushColor(dc, player == 1 ? RGB(62, 65, 69) : RGB(255, 255, 255));
    SetDCPenColor(dc, player == 1 ? RGB(62, 65, 69) : RGB(255, 255, 255));
    Ellipse(dc, cx - radius / 2, cy - radius / 2, cx + 2, cy + 1); // 작은 반사광
}

void Button(HDC dc, RECT rect, const WCHAR* label, int primary) {
    Box(dc, rect.left, rect.top, rect.right, rect.bottom,
        primary ? RGB(43, 69, 59) : RGB(229, 229, 222), 12); // 버튼 배경
    Text(dc, rect.left + 37, rect.top + 14, 19,
         primary ? RGB(255, 255, 255) : RGB(56, 65, 60), label, 1); // 버튼 이름
}

void Paint(HDC dc) {
    WCHAR num[12]; // 숫자를 글자로 표시할 때 사용
    Box(dc, 0, 0, WIDTH, HEIGHT, RGB(246, 245, 240), 0); // 전체 배경
    Text(dc, 30, 22, 34, RGB(33, 47, 40), L"오목", 1); // 제목
    Text(dc, 118, 36, 15, RGB(113, 119, 108), L"TWO PLAYERS · FIVE IN A ROW", 0);
    Text(dc, 850, 34, 16, RGB(101, 109, 100), L"15 × 15  /  자유룰", 0);
    Box(dc, 26, 90, 638, 686, RGB(224, 188, 132), 16); // 바둑판 테두리
    Box(dc, 37, 101, 627, 675, RGB(234, 204, 157), 10); // 바둑판 내부
    for(int i = 0; i < SIZE; i++) {
        Line(dc, LEFT, TOP + i * GAP, LEFT + 14 * GAP, TOP + i * GAP, RGB(132, 102, 65));
        Line(dc, LEFT + i * GAP, TOP, LEFT + i * GAP, TOP + 14 * GAP, RGB(132, 102, 65));
        Number(num, i + 1); // 행과 열 번호 생성
        Text(dc, LEFT + i * GAP - 5, 113, 13, RGB(127, 98, 63), num, 0);
        Text(dc, 47, TOP + i * GAP - 8, 13, RGB(127, 98, 63), num, 0);
    }
    SelectObject(dc, GetStockObject(DC_BRUSH)); SelectObject(dc, GetStockObject(DC_PEN));
    SetDCBrushColor(dc, RGB(119, 87, 50)); SetDCPenColor(dc, RGB(119, 87, 50));
    for(int i = 3; i <= 11; i += 4) {
        for(int j = 3; j <= 11; j += 4) {
            int px = LEFT + j * GAP, py = TOP + i * GAP; // 화점 위치
            Ellipse(dc, px - 3, py - 3, px + 4, py + 4); // 바둑판의 작은 점
        }
    }
    for(int i = 0; i < SIZE; i++) {
        for(int j = 0; j < SIZE; j++) {
            if(board[i][j]) Stone(dc, LEFT + j * GAP, TOP + i * GAP, board[i][j], 15);
        }
    }
    if(lastX >= 0) { // 마지막에 놓은 돌의 중심 표시
        int px = LEFT + lastX * GAP, py = TOP + lastY * GAP;
        Box(dc, px - 2, py - 2, px + 3, py + 3, RGB(192, 82, 59), 2);
    }
    int cx = LEFT + x * GAP, cy = TOP + y * GAP; // 현재 선택 교차점
    for(int a = -1; a <= 1; a += 2) {
        for(int b = -1; b <= 1; b += 2) { // 네 모서리로 선택 위치 표시
            Line(dc, cx + a * 19, cy + b * 19, cx + a * 10, cy + b * 19, RGB(176, 61, 42));
            Line(dc, cx + a * 19, cy + b * 19, cx + a * 19, cy + b * 10, RGB(176, 61, 42));
        }
    }
    Text(dc, 683, 99, 13, RGB(127, 134, 122), L"CURRENT TURN", 1);
    Box(dc, 680, 129, 1010, 232, RGB(233, 235, 225), 16); // 현재 상태 카드
    Stone(dc, 716, 165, turn, 15); // 현재 사람의 돌 색
    const WCHAR* status = winner == 1 ? L"흑돌 승리!" : winner == 2 ? L"백돌 승리!" :
                          winner == 3 ? L"무승부" : paused ? L"일시정지" :
                          turn == 1 ? L"흑돌 차례" : L"백돌 차례";
    Text(dc, 746, 146, 25, RGB(40, 56, 46), status, 1);
    Text(dc, 701, 195, 15, RGB(102, 114, 99), L"같은 색 돌 5개를 연결하세요.", 0);
    Text(dc, 686, 257, 16, RGB(115, 123, 111), L"놓은 돌", 0);
    Number(num, count); Text(dc, 925, 252, 26, RGB(42, 59, 47), num, 1);
    Text(dc, 686, 300, 16, RGB(115, 123, 111), L"선택 위치", 0);
    Number(num, y + 1); Text(dc, 872, 299, 17, RGB(42, 59, 47), num, 1);
    Text(dc, 898, 300, 15, RGB(115, 123, 111), L"행", 0);
    Number(num, x + 1); Text(dc, 932, 299, 17, RGB(42, 59, 47), num, 1);
    Text(dc, 960, 300, 15, RGB(115, 123, 111), L"열", 0);
    Line(dc, 684, 345, 1007, 345, RGB(218, 222, 210)); // 구분선
    Text(dc, 685, 367, 14, RGB(112, 125, 108), L"KEYBOARD CONTROLS", 1);
    Text(dc, 685, 403, 18, RGB(58, 73, 61), L"방향키 / WASD     한 칸 이동", 0);
    Text(dc, 685, 439, 18, RGB(58, 73, 61), L"Enter / Space        돌 놓기", 0);
    Text(dc, 685, 475, 18, RGB(58, 73, 61), L"Esc                       정지 · 계속", 0);
    Text(dc, 685, 529, 15, notice ? RGB(177, 58, 41) : RGB(111, 120, 105),
         notice ? L"이미 돌이 있는 자리입니다." : L"빨간 모서리가 선택 위치입니다.", 0);
    Button(dc, againButton, L"다시하기", 1); Button(dc, exitButton, L"나가기", 0);
    Text(dc, 686, 650, 13, RGB(136, 141, 128), L"2인용 오목 · 착수할 때 ‘탁’ 효과음", 0);
    if(paused) { // 정지 중에는 바둑판 위에 안내 표시
        Box(dc, 170, 293, 500, 456, RGB(249, 247, 237), 16);
        Text(dc, 266, 318, 28, RGB(43, 62, 48), L"일시정지", 1);
        Text(dc, 204, 372, 17, RGB(102, 117, 100), L"Esc를 누르면 계속합니다.", 0);
        Text(dc, 208, 404, 14, RGB(133, 141, 125), L"정지 중에는 돌을 놓을 수 없습니다.", 0);
    }
}

void PutNumber(int at, unsigned int value, int bytes) {
    for(int i = 0; i < bytes; i++) sound[at + i] = (unsigned char)(value >> (8 * i)); // 작은 바이트부터 저장
}

void MakeSound(void) {
    memcpy(sound, "RIFF", 4); memcpy(sound + 8, "WAVEfmt ", 8); // WAV 형식의 머리말
    PutNumber(4, sizeof(sound) - 8, 4); PutNumber(16, 16, 4); // 파일과 형식 정보 크기
    PutNumber(20, 1, 2); PutNumber(22, 1, 2); // PCM 형식, 모노 채널
    PutNumber(24, 22050, 4); PutNumber(28, 44100, 4); // 초당 샘플 수와 바이트 수
    PutNumber(32, 2, 2); PutNumber(34, 16, 2); // 샘플당 2바이트, 16비트
    memcpy(sound + 36, "data", 4); PutNumber(40, 1103 * 2, 4); // 실제 소리 데이터 크기
    unsigned int seed = 17; // 효과음을 만들 때 사용할 시작값
    for(int i = 0; i < 1103; i++) {
        seed = seed * 1664525u + 1013904223u; // 일정한 잡음 생성
        int noise = (int)((seed >> 16) & 32767u) - 16384; // 양수와 음수가 섞인 소리
        int tone = i % 12 < 6 ? 8000 : -8000; // 짧은 진동 성분
        int value = (noise + tone) / 2; // 두 성분 합치기
        value = value * (1103 - i) / 1103; // 시간이 지나면서 소리 줄이기
        value = value * (1103 - i) / 1103; // 끝부분을 더 빠르게 줄이기
        PutNumber(44 + i * 2, (unsigned short)value, 2); // 샘플을 WAV 배열에 저장
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if(msg == WM_ERASEBKGND) return 1; // 화면 깜빡임 방지
    if(msg == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(hwnd, &ps); // 그리기 시작
        HDC back = CreateCompatibleDC(dc); // 임시 화면 생성
        HBITMAP image = CreateCompatibleBitmap(dc, WIDTH, HEIGHT); // 화면 크기 비트맵
        HGDIOBJ old = SelectObject(back, image); // 임시 화면에 그림 연결
        Paint(back); // 화면 전체 그리기
        BitBlt(dc, 0, 0, WIDTH, HEIGHT, back, 0, 0, SRCCOPY); // 완성된 화면 표시
        SelectObject(back, old); DeleteObject(image); DeleteDC(back); // 임시 자원 해제
        EndPaint(hwnd, &ps); // 그리기 종료
        return 0;
    }
    if(msg == WM_KEYDOWN) {
        if(lp & (1L << 30)) return 0; // 길게 누를 때의 자동 반복은 무시
        if(wp == VK_UP || wp == 'W') Move(0, -1); // 위로 한 칸
        else if(wp == VK_DOWN || wp == 'S') Move(0, 1); // 아래로 한 칸
        else if(wp == VK_LEFT || wp == 'A') Move(-1, 0); // 왼쪽으로 한 칸
        else if(wp == VK_RIGHT || wp == 'D') Move(1, 0); // 오른쪽으로 한 칸
        else if(wp == VK_ESCAPE && !winner) paused = !paused; // 정지와 재개
        else if(wp == 'R') Reset(); // 새 게임 시작
        else if(wp == VK_RETURN || wp == VK_SPACE) {
            if(Place()) { // 착수에 성공했을 때만 소리 재생
                PlaySoundA((LPCSTR)sound, NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
            }
        }
        InvalidateRect(hwnd, NULL, FALSE); // 변경된 화면 표시 요청
        return 0;
    }
    if(msg == WM_LBUTTONDOWN) {
        POINT p = {(short)(lp & 0xffff), (short)((lp >> 16) & 0xffff)}; // 클릭 좌표
        if(PtInRect(&againButton, p)) Reset(); // 다시하기 버튼
        else if(PtInRect(&exitButton, p)) DestroyWindow(hwnd); // 나가기 버튼
        InvalidateRect(hwnd, NULL, FALSE); // 화면 갱신
        return 0;
    }
    if(msg == WM_DESTROY) {
        PlaySoundW(NULL, NULL, 0); // 재생 중인 효과음 정지
        PostQuitMessage(0); // 메시지 루프 종료
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp); // 나머지 창 동작은 Windows에 맡기기
}

int Run(void) {
    WNDCLASSW wc = {0}; // 창 정보 초기화
    wc.lpfnWndProc = WindowProc; wc.hInstance = app; // 메시지 처리 함수 등록
    wc.lpszClassName = L"JiseopOmok"; // 창 종류 이름
    wc.hCursor = LoadCursorW(NULL, (const WCHAR*)32512); // 기본 화살표 커서
    if(!RegisterClassW(&wc)) return 1; // 창 등록 실패 확인
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX; // 고정 크기 창
    RECT size = {0, 0, WIDTH, HEIGHT}; // 필요한 내부 크기
    AdjustWindowRect(&size, style, FALSE); // 제목 표시줄과 테두리 크기 반영
    MakeSound(); // 외부 파일 없이 짧은 착수 효과음 준비
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"오목 | 2인용", style,
        CW_USEDEFAULT, CW_USEDEFAULT, size.right - size.left, size.bottom - size.top,
        NULL, NULL, app, NULL); // 프로그램 창 생성
    if(!hwnd) return 1; // 생성 실패 확인
    ShowWindow(hwnd, SW_SHOW); UpdateWindow(hwnd); // 창 표시
    MSG msg; int state; // Windows 메시지와 반환값
    while((state = GetMessageW(&msg, NULL, 0, 0)) > 0) {
        TranslateMessage(&msg); DispatchMessageW(&msg); // 키보드와 마우스 이벤트 처리
    }
    return state < 0 ? 1 : 0; // 메시지 오류 여부 반환
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE prev, LPSTR cmd, int show) {
    (void)prev; (void)cmd; (void)show; // 사용하지 않는 시작 인자
    app = instance; // 프로그램 인스턴스 저장
    SetProcessDPIAware(); // 픽셀 좌표로 창을 표시
    return Run(); // 창 프로그램 실행
}
#endif
