/* 화면과 소리를 담당하는 보조 코드입니다. 게임 규칙은 omok.c에 있습니다.
 * Windows API 공식 예제를 참고해 구성했으며, 그대로 복사한 외부 UI 코드는 아닙니다.
 * 참고: https://learn.microsoft.com/ko-kr/windows/win32/learnwin32/your-first-windows-program
 * 참고: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-ellipse
 * 참고: https://learn.microsoft.com/en-us/windows/win32/multimedia/the-playsound-function
 * MinGW: gcc -std=c11 -O2 -Wall -Wextra omok.c ui.c -o omok.exe -mwindows -lgdi32 -lwinmm
 * MSVC 개발자 명령 프롬프트: cl /std:c11 /utf-8 omok.c ui.c /link /SUBSYSTEM:WINDOWS
 */
#include "ui.h" // 게임 코드와 공유할 변수와 함수
#include <windows.h> // Windows 창과 그림 그리기
#include <mmsystem.h> // WAV 효과음 재생
#include <string.h> // 효과음 파일의 머리말 복사
#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "winmm.lib")
#endif

#define WINDOW_SIZE 580 // 정사각형 창 내부의 크기
#define MARGIN 31 // 창 가장자리부터 첫 교차점까지의 거리
#define GAP 37 // 교차점 사이 간격

HINSTANCE app; // 프로그램 인스턴스
HWND window; // 게임 창
int input = KEY_NONE; // 게임 코드에 전달할 입력
unsigned char sound[44 + 1103 * 2]; // 짧은 효과음의 WAV 데이터를 메모리에 보관

void CenterText(HDC dc, RECT rect, int size, const WCHAR* text) {
    HFONT font = CreateFontW(-size, 0, 0, 0, 700, 0, 0, 0,
                            DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Malgun Gothic");
    HGDIOBJ old = SelectObject(dc, font); // 결과 문구에 사용할 글꼴 선택
    SetTextColor(dc, RGB(255, 255, 255)); // 글자 색은 흰색
    SetBkMode(dc, TRANSPARENT); // 바탕색이 글자 뒤로 보이게 설정
    DrawTextW(dc, text, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE); // 가운데 출력
    SelectObject(dc, old); // 원래 글꼴 복구
    DeleteObject(font); // 결과 문구에 사용한 글꼴 해제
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

void CursorCorners(HDC dc, int cx, int cy, COLORREF color, int width) {
    HPEN pen = CreatePen(PS_SOLID, width, color); // 원하는 색과 굵기로 선 만들기
    if(pen == NULL) return;
    HGDIOBJ old = SelectObject(dc, pen); // 현재 커서에 사용할 펜 선택

    for(int a = -1; a <= 1; a += 2) {
        for(int b = -1; b <= 1; b += 2) {
            MoveToEx(dc, cx + a * 8, cy + b * 18, NULL);
            LineTo(dc, cx + a * 18, cy + b * 18);
            LineTo(dc, cx + a * 18, cy + b * 8); // 네모의 모서리를 ㄱ자로 그리기
        }
    }

    SelectObject(dc, old); // 기존 펜을 복구한 뒤 커서용 펜 해제
    DeleteObject(pen);
}

void Paint(HDC dc) {
    int end = MARGIN + (SIZE - 1) * GAP; // 마지막 교차점 위치
    COLORREF grid = RGB(113, 85, 54); // 오목판 선의 색
    Box(dc, 0, 0, WINDOW_SIZE, WINDOW_SIZE, RGB(234, 204, 157), 0); // 나무색 판

    for(int i = 0; i < SIZE; i++) {
        int pos = MARGIN + i * GAP; // 각 행과 열의 픽셀 위치
        Line(dc, MARGIN, pos, end, pos, grid); // 가로선
        Line(dc, pos, MARGIN, pos, end, grid); // 세로선
    }

    SetDCBrushColor(dc, grid);
    for(int i = 3; i <= 11; i += 4) {
        for(int j = 3; j <= 11; j += 4) {
            int px = MARGIN + j * GAP, py = MARGIN + i * GAP;
            Ellipse(dc, px - 3, py - 3, px + 4, py + 4); // 기준점 표시
        }
    }

    for(int i = 0; i < SIZE; i++) {
        for(int j = 0; j < SIZE; j++) {
            if(board[i][j] != 0) {
                Stone(dc, MARGIN + j * GAP, MARGIN + i * GAP, board[i][j], 15); // 놓인 돌 표시
            }
        }
    }

    if(lastX >= 0) {
        int px = MARGIN + lastX * GAP, py = MARGIN + lastY * GAP;
        Box(dc, px - 2, py - 2, px + 3, py + 3, RGB(192, 82, 59), 2); // 마지막 착수 표시
    }

    if(winner == 0) {
        int cx = MARGIN + x * GAP, cy = MARGIN + y * GAP; // 선택한 교차점
        COLORREF dark = RGB(20, 20, 20);
        COLORREF light = RGB(255, 255, 255);
        COLORREF color = (turn == 1) ? dark : light; // 차례에 맞춰 검은색 또는 흰색 표시
        COLORREF border = (turn == 1) ? light : dark; // 반대 색 테두리로 배경과 구별
        CursorCorners(dc, cx, cy, border, 7); // 굵은 테두리 먼저 그리기
        CursorCorners(dc, cx, cy, color, 3); // 가운데에 차례 색 그리기
    }
    else {
        const WCHAR* result = L"DRAW"; // 모든 칸을 채운 경우
        if(winner == 1) result = L"BLACK WIN";
        else if(winner == 2) result = L"WHITE WIN";

        RECT title = {125, 236, 455, 294}; // 승리 문구 위치
        RECT hint = {125, 294, 455, 334}; // 재시작 안내 위치
        Box(dc, 125, 232, 455, 344, RGB(36, 33, 29), 12);
        CenterText(dc, title, 36, result); // 판 위에 결과 표시
        CenterText(dc, hint, 18, L"Space를 누르면 다시 시작");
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
        HBITMAP image = CreateCompatibleBitmap(dc, WINDOW_SIZE, WINDOW_SIZE); // 화면 크기 비트맵
        HGDIOBJ old = SelectObject(back, image); // 임시 화면에 그림 연결
        Paint(back); // 화면 전체 그리기
        BitBlt(dc, 0, 0, WINDOW_SIZE, WINDOW_SIZE, back, 0, 0, SRCCOPY); // 완성된 화면 표시
        SelectObject(back, old); DeleteObject(image); DeleteDC(back); // 임시 자원 해제
        EndPaint(hwnd, &ps); // 그리기 종료
        return 0;
    }
    if(msg == WM_KEYDOWN) {
        if(lp & (1L << 30)) return 0; // 길게 누를 때의 자동 반복 무시
        if(wp == VK_UP || wp == 'W') input = KEY_UP;
        else if(wp == VK_DOWN || wp == 'S') input = KEY_DOWN;
        else if(wp == VK_LEFT || wp == 'A') input = KEY_LEFT;
        else if(wp == VK_RIGHT || wp == 'D') input = KEY_RIGHT;
        else if(wp == VK_SPACE && winner != 0) input = KEY_AGAIN; // 결과 화면에서 재시작
        else if(wp == VK_RETURN || wp == VK_SPACE) input = KEY_PLACE; // 대국 중에는 돌 놓기
        else if(wp == VK_ESCAPE) input = KEY_PAUSE;
        return 0; // 입력값을 게임 코드에 전달
    }
    if(msg == WM_DESTROY) {
        PlaySoundW(NULL, NULL, 0); // 재생 중인 효과음 정지
        PostQuitMessage(0); // 메시지 루프 종료
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp); // 나머지 창 동작은 Windows에 맡기기
}

int OpenWindow(void) {
    app = GetModuleHandleW(NULL); // 실행 중인 프로그램 정보
    SetProcessDPIAware(); // 화면 좌표 설정
    WNDCLASSW wc = {0}; // 창 정보 초기화
    wc.lpfnWndProc = WindowProc; wc.hInstance = app;
    wc.lpszClassName = L"JiseopOmok";
    wc.hCursor = LoadCursorW(NULL, (const WCHAR*)32512);
    if(!RegisterClassW(&wc)) return 0;
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT size = {0, 0, WINDOW_SIZE, WINDOW_SIZE};
    AdjustWindowRect(&size, style, FALSE); // 창 내부 크기 맞추기
    MakeSound(); // 짧은 효과음을 메모리에 준비
    window = CreateWindowExW(0, wc.lpszClassName, L"오목 | 흑돌 차례", style,
        CW_USEDEFAULT, CW_USEDEFAULT, size.right - size.left, size.bottom - size.top,
        NULL, NULL, app, NULL);
    if(!window) return 0;
    ShowWindow(window, SW_SHOW); // 창 표시
    return 1;
}

void ShowBoard(void) {
    const WCHAR* title = L"오목 | 흑돌 차례";
    if(winner == 1) title = L"오목 | BLACK WIN";
    else if(winner == 2) title = L"오목 | WHITE WIN";
    else if(winner == 3) title = L"오목 | DRAW";
    else if(paused) title = L"오목 | 일시정지 · Esc로 계속";
    else if(notice) title = L"오목 | 이미 돌이 있는 자리입니다";
    else if(turn == 2) title = L"오목 | 백돌 차례";
    SetWindowTextW(window, title); // 차례와 안내는 제목 표시줄에 표시
    InvalidateRect(window, NULL, FALSE); // 화면 갱신 요청
    UpdateWindow(window); // 현재 상태를 화면에 표시
}

int ReadKey(void) {
    MSG msg; // Windows가 전달한 입력
    input = KEY_NONE; // 이전 입력 지우기
    while(input == KEY_NONE) {
        if(GetMessageW(&msg, NULL, 0, 0) <= 0) return KEY_QUIT;
        TranslateMessage(&msg); DispatchMessageW(&msg); // 입력을 처리 함수에 전달
    }
    return input; // 단순한 정수 입력값 반환
}

void PlayStoneSound(void) {
    PlaySoundA((LPCSTR)sound, NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT); // 착수 효과음
}

void CloseWindow(void) {
    PlaySoundW(NULL, NULL, 0); // 효과음 정지
    if(IsWindow(window)) DestroyWindow(window); // 창이 남아 있으면 닫기
}

int main(void); // omok.c의 시작 함수
int WINAPI WinMain(HINSTANCE a, HINSTANCE b, LPSTR c, int d) {
    (void)a; (void)b; (void)c; (void)d;
    return main(); // Windows 창 프로그램에서도 main부터 시작
}
