#include "Space_invaders.h"
#include "resource1.h"
#include <stdexcept>
#include <dwmapi.h>

#pragma comment(lib, "Msimg32.lib")


#define ID_TIMER_ENEMY 1
#define ID_TIMER_BULLET 2

#define BULLET_SPEED 15

std::wstring const invaders::s_class_name{ L"Space Invaders" };

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
bool SaveHBITMAPToFile(HBITMAP hBitmap, const std::wstring& filePath);

#define CONFIG_FILE L"D:\\config.ini"
void EnsureConfigExists()
{
    FILE* file;
    _wfopen_s(&file, CONFIG_FILE, L"a+");
    if (file) fclose(file);
}

bool invaders::register_class()
{
    WNDCLASSEXW desc{};
    if (GetClassInfoExW(m_instance, s_class_name.c_str(), &desc) != 0)
        return true;
    desc = {
        .cbSize = sizeof(WNDCLASSEXW),
        .lpfnWndProc = window_proc_static,
        .hInstance = m_instance,
        .hCursor = LoadCursorW(nullptr, IDC_ARROW),
        .hbrBackground = CreateSolidBrush(RGB(255,255,255)),
        
        .lpszMenuName = MAKEINTRESOURCEW(ID_MAINMENU),
        .lpszClassName = s_class_name.c_str()
    };

    return RegisterClassExW(&desc) != 0;
}

LRESULT invaders::window_proc_static(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    invaders* app = nullptr;
    if (message == WM_NCCREATE)
    {
        auto p = reinterpret_cast<LPCREATESTRUCTW>(lparam);
        app = static_cast<invaders*>(p->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
    }
    else {
        app = reinterpret_cast<invaders*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    }

    if (app != nullptr) {
        return app->window_proc(window, message, wparam, lparam);
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

LRESULT invaders::window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message)
    {
    case WM_CLOSE:
        DestroyWindow(window);
        return 0;

    case WM_DESTROY:
        if (window == m_main)
            PostQuitMessage(EXIT_SUCCESS);
        return 0;

    case WM_ACTIVATE:

        if (LOWORD(wparam) == WA_INACTIVE)
            SetLayeredWindowAttributes(window, 0, (BYTE)(255 * 0.4), LWA_ALPHA);
        else
            SetLayeredWindowAttributes(window, 0, 255, LWA_ALPHA);
        return 0;

    case WM_TIMER:
        switch (wparam)
        {
        case ID_TIMER_ENEMY:
            move_enemy();
            break;
        case ID_TIMER_BULLET:
            move_bullet();
            break;
        }
        return 0;

    case WM_KEYDOWN:
        switch (wparam)
        {
        case VK_LEFT:
            move_player(-1);
            break;
        case VK_RIGHT:
            move_player(1);
            break;
        case VK_SPACE:
            shoot_bullet();
            break;
        }
        return 0;

    case WM_CTLCOLORSTATIC:
    {

        HWND hwndControl = (HWND)lparam;
        HBRUSH hBrush = (HBRUSH)GetWindowLongPtr(hwndControl, GWLP_USERDATA);

        if (hBrush) {
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (LRESULT)hBrush;
        }
        break;
    }
    case WM_COMMAND:
    {
        int wmId = LOWORD(wparam);
        HMENU menu = GetMenu(window);
        switch (wmId)
        {
        case ID_GAME_NEWGAME:
            StartNewGame();
            break;
     
        case ID_OPTIONS_SMALL:
            CheckMenuItem(menu, ID_OPTIONS_SMALL, MF_BYCOMMAND | MF_CHECKED);
            CheckMenuItem(menu, ID_OPTIONS_MEDIUM, MF_BYCOMMAND | MF_UNCHECKED);
            CheckMenuItem(menu, ID_OPTIONS_LARGE, MF_BYCOMMAND | MF_UNCHECKED);
            mainWidth = 600;
            mainHeight = 450;
            StartNewGame();
            break;
        case ID_OPTIONS_MEDIUM:
            CheckMenuItem(menu, ID_OPTIONS_SMALL, MF_BYCOMMAND | MF_UNCHECKED);
            CheckMenuItem(menu, ID_OPTIONS_MEDIUM, MF_BYCOMMAND | MF_CHECKED);
            CheckMenuItem(menu, ID_OPTIONS_LARGE, MF_BYCOMMAND | MF_UNCHECKED);
            mainWidth = 800;
            mainHeight = 600;
            StartNewGame();
            break;
        case ID_OPTIONS_LARGE:
            CheckMenuItem(menu, ID_OPTIONS_SMALL, MF_BYCOMMAND | MF_UNCHECKED);
            CheckMenuItem(menu, ID_OPTIONS_MEDIUM, MF_BYCOMMAND | MF_UNCHECKED);
            CheckMenuItem(menu, ID_OPTIONS_LARGE, MF_BYCOMMAND | MF_CHECKED);
            mainWidth = 1200;
            mainHeight = 900;
            StartNewGame();
            break;
        case ID_BACKGROUND_SOLIDCOLOR:
            background = 0;
            CheckMenuItem(menu, ID_BACKGROUND_IMAGE, MF_BYCOMMAND | MF_UNCHECKED);
            CheckMenuItem(menu, ID_BACKGROUND_SOLIDCOLOR, MF_BYCOMMAND | MF_CHECKED);
            CHOOSECOLOR cc;
            static COLORREF acrCustClr[16];
            ZeroMemory(&cc, sizeof(cc));
            cc.lStructSize = sizeof(cc);
            cc.hwndOwner = window;
            cc.lpCustColors = (LPDWORD)acrCustClr;
            cc.Flags = CC_FULLOPEN | CC_RGBINIT;

            if (ChooseColor(&cc) == TRUE)
            {
                backgroundColor = cc.rgbResult;
                InvalidateRect(window, NULL, TRUE);
            }
            backgroundImage = NULL;
            break;
        case ID_BACKGROUND_IMAGE:
            background = 1;
            CheckMenuItem(menu, ID_BACKGROUND_IMAGE, MF_BYCOMMAND | MF_CHECKED);
            CheckMenuItem(menu, ID_BACKGROUND_SOLIDCOLOR, MF_BYCOMMAND | MF_UNCHECKED);
            OPENFILENAME ofn;
            wchar_t szFile[260];
            ZeroMemory(&ofn, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = window;
            ofn.lpstrFile = szFile;
            ofn.nMaxFile = sizeof(szFile);
            ofn.lpstrFilter = L"Image Files\0*.BMP\0All Files\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.lpstrFile[0] = '\0';
            ofn.nMaxFile = sizeof(szFile);
            ofn.lpstrFileTitle = NULL;
            ofn.nMaxFileTitle = 0;
            ofn.lpstrInitialDir = NULL;
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
            if (GetOpenFileName(&ofn) == TRUE)
            {
                wcscpy_s(imageFilePath, ARRAYSIZE(imageFilePath), ofn.lpstrFile);
                backgroundImage = (HBITMAP)LoadImageW(NULL, imageFilePath, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
                backgroundColor = RGB(255, 255, 255);
                InvalidateRect(window, NULL, TRUE);
            }
            break;
        case ID_BACKGROUND_CENTER:
            backgroundmode = 0;
            UpdateMenuChecks_BG(menu, ID_BACKGROUND_CENTER);
            InvalidateRect(window, NULL, TRUE);
            break;
        case ID_BACKGROUND_FILL:
            backgroundmode = 1;
            UpdateMenuChecks_BG(menu, ID_BACKGROUND_FILL);
            InvalidateRect(window, NULL, TRUE);
            break;
        case ID_BACKGROUND_TILE:
            backgroundmode = 2;
            UpdateMenuChecks_BG(menu, ID_BACKGROUND_TILE);
            InvalidateRect(window, NULL, TRUE);
            break;
        case ID_BACKGROUND_FIT:
            backgroundmode = 3;
            UpdateMenuChecks_BG(menu, ID_BACKGROUND_FIT);
            InvalidateRect(window, NULL, TRUE);
            break;
        }
    
    }
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(window, &ps);


        if (backgroundColor != RGB(255, 255, 255))
        {
            HBRUSH hBrush = CreateSolidBrush(backgroundColor);
            FillRect(hdc, &ps.rcPaint, hBrush);
            DeleteObject(hBrush);
        }
        else if (backgroundImage != NULL)
        {
            HDC hdcMem = CreateCompatibleDC(hdc);
            SelectObject(hdcMem, backgroundImage);

            BITMAP bitmap;
            GetObjectW(backgroundImage, sizeof(bitmap), &bitmap);

            switch (backgroundmode)
            {
            case 0:
                BitBlt(
                    hdc,
                    (ps.rcPaint.right - bitmap.bmWidth) / 2,
                    (ps.rcPaint.bottom - bitmap.bmHeight) / 2,
                    bitmap.bmWidth,
                    bitmap.bmHeight,
                    hdcMem,
                    0, 0,
                    SRCCOPY
                );
                break;
            case 1:
                StretchBlt(
                    hdc,
                    0, 0,
                    mainWidth, mainHeight,
                    hdcMem,
                    0, 0,
                    bitmap.bmWidth, bitmap.bmHeight,
                    SRCCOPY
                );
                break;
            case 2:
                for (int y = 0; y < ps.rcPaint.bottom; y += bitmap.bmHeight) {
                    for (int x = 0; x < ps.rcPaint.right; x += bitmap.bmWidth) {
                        BitBlt(hdc, x, y, bitmap.bmWidth, bitmap.bmHeight, hdcMem, 0, 0, SRCCOPY);
                    }
                }
                break;
            case 3:
            {
                float ratio = std::min(
                    (float)(ps.rcPaint.right - ps.rcPaint.left) / bitmap.bmWidth,
                    (float)(ps.rcPaint.bottom - ps.rcPaint.top) / bitmap.bmHeight
                );
                int newWidth = (int)(bitmap.bmWidth * ratio);
                int newHeight = (int)(bitmap.bmHeight * ratio);
                int xPos = (ps.rcPaint.right - newWidth) / 2;
                int yPos = (ps.rcPaint.bottom - newHeight) / 2;

                StretchBlt(
                    hdc,
                    xPos, yPos,
                    newWidth, newHeight,
                    hdcMem,
                    0, 0,
                    bitmap.bmWidth, bitmap.bmHeight,
                    SRCCOPY
                );
            }
            break;
            }
            DeleteDC(hdcMem);
        }


        HFONT hFont = CreateFontW(
            25, 0, 0, 0, FW_NORMAL,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY,
            FF_DONTCARE,
            L"Lucida Console"
        );
        HFONT oldFont = (HFONT)SelectObject(hdc, hFont);

        std::wstring scoreText = L"Score: " + std::to_wstring(score);
        SetTextColor(hdc, RGB(0, 0, 0));
        SetBkMode(hdc, TRANSPARENT);

        RECT rect;
        GetClientRect(window, &rect);
        rect.top = rect.bottom - 30;
        rect.left = 10;

        DrawTextW(
            hdc,
            scoreText.c_str(),
            -1,
            &rect,
            DT_LEFT | DT_NOCLIP
        );

        SelectObject(hdc, oldFont);
        DeleteObject(hFont);


        RenderSprites(hdc);

        EndPaint(window, &ps);
        return 0;
    }


    }
    return DefWindowProcW(window, message, wparam, lparam);
}

void invaders::StartNewGame() 
{

    score = 0;
    enemies.clear();
    create_enemy();
    create_player();
    int screen_width = GetSystemMetrics(SM_CXSCREEN);
    int screen_height = GetSystemMetrics(SM_CYSCREEN);
    int pos_x = (screen_width - mainWidth) / 2;
    int pos_y = (screen_height - mainHeight) / 2;
    MoveWindow(m_main, pos_x, pos_y, mainWidth, mainHeight, TRUE);
    InvalidateRect(m_main, NULL, TRUE);
}

void invaders::UpdateMenuChecks_BG(HMENU menu, int backgroundMode)
{
    
    CheckMenuItem(menu, ID_BACKGROUND_CENTER, MF_BYCOMMAND | MF_UNCHECKED);
    CheckMenuItem(menu, ID_BACKGROUND_FILL, MF_BYCOMMAND | MF_UNCHECKED);
    CheckMenuItem(menu, ID_BACKGROUND_TILE, MF_BYCOMMAND | MF_UNCHECKED);
    CheckMenuItem(menu, ID_BACKGROUND_FIT, MF_BYCOMMAND | MF_UNCHECKED);

    
    switch (backgroundmode)
    {
    case 0:
        CheckMenuItem(menu, ID_BACKGROUND_CENTER, MF_BYCOMMAND | MF_CHECKED);
        break;
    case 1:
        CheckMenuItem(menu, ID_BACKGROUND_FILL, MF_BYCOMMAND | MF_CHECKED);
        break;
    case 2:
        CheckMenuItem(menu, ID_BACKGROUND_TILE, MF_BYCOMMAND | MF_CHECKED);
        break;
    case 3:
        CheckMenuItem(menu, ID_BACKGROUND_FIT, MF_BYCOMMAND | MF_CHECKED);
        break;
    }
}

void invaders::RenderSprites(HDC hdc)
{

    if (h_player && BMPlayer)
    {
        RECT rc;
        GetWindowRect(h_player, &rc);
        MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&rc, 2);

        HDC memDC = CreateCompatibleDC(hdc);
        HGDIOBJ oldObj = SelectObject(memDC, BMPlayer);

        
        int frame_width = 50;
        int frame_height = 50;
        int frame_x = player_frame * frame_width;
        COLORREF transparentColor = GetPixel(memDC, 0, 0);

        TransparentBlt(
            hdc,
            rc.left, rc.top,
            frame_width, frame_height,
            memDC,
            frame_x, 0,
            frame_width, frame_height,
            transparentColor
        );

        SelectObject(memDC, oldObj);
        DeleteDC(memDC);
    }

    

    if (!enemies.empty() && BMPEnemy)
    {
        HDC memDC = CreateCompatibleDC(hdc);
        HGDIOBJ oldObj = SelectObject(memDC, BMPEnemy);

        int enemyWidth = 50;
        int enemyHeight = 40;

        COLORREF transparentCr = GetPixel(memDC, 0, 0);

        int frame_x = enemy_frame * 50;

        for (auto& e : enemies)
        {
            RECT r;
            GetWindowRect(e.hwnd, &r);
            MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&r, 2);

            TransparentBlt(
                hdc,
                r.left, r.top,
                enemyWidth, enemyHeight,
                memDC,
                frame_x, 0,
                enemyWidth, enemyHeight,
                transparentCr
            );
        }

        SelectObject(memDC, oldObj);
        DeleteDC(memDC);
    }
}

HWND invaders::create_window()
{
    int screen_width = GetSystemMetrics(SM_CXSCREEN);
    int screen_height = GetSystemMetrics(SM_CYSCREEN);
    int pos_x = (screen_width - mainWidth) / 2;
    int pos_y = (screen_height - mainHeight) / 2;

    HWND window = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_LAYERED,
        s_class_name.c_str(),
        L"Space Invaders",
        WS_OVERLAPPED | WS_SYSMENU | WS_CAPTION | WS_MINIMIZEBOX,
        pos_x, pos_y,
        mainWidth, mainHeight,
        nullptr,
        nullptr,
        m_instance,
        this
    );

    SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    return window;
}



void invaders::create_player()
{
    player_x = 375; 

    h_player = CreateWindowExW(
        0,
        L"STATIC",
        nullptr,
        WS_CHILD | WS_VISIBLE | SS_BITMAP,
        player_x, 450,
        50, 50,
        m_main,
        nullptr,
        m_instance,
        NULL
    );
    //SetWindowLongPtr(h_player, GWLP_USERDATA, (LONG_PTR)CreateSolidBrush(RGB(255, 0, 0)));

   
}

void invaders::create_enemy()
{
   
    int enemy_width = 50;
    int enemy_height = 40;
    int rows = 3;
    int columns = 7;

    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < columns; j++)
        {
            int pos_x = j * (enemy_width + 10) + 225 - 30;
            int pos_y = i * (enemy_height + 10) + 75;

            HWND h_enemy_local = CreateWindowExW(
                0,
                L"STATIC",
                nullptr,
                WS_CHILD | WS_VISIBLE | SS_BITMAP,
                pos_x, pos_y,
                enemy_width, enemy_height,
                m_main,
                nullptr,
                m_instance,
                nullptr
            );

            enemy new_enemy;
            new_enemy.hwnd = h_enemy_local;
            new_enemy.x = pos_x;
            new_enemy.y = pos_y;
            enemies.push_back(new_enemy);
        }
    }

    
    for (int i = 0; i < (int)enemies.size(); i++)
    {
        SetWindowPos(enemies[i].hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    }

    SetTimer(m_main, ID_TIMER_ENEMY, 60, nullptr);
}

void invaders::move_enemy()
{
   
    static int offset = 0;
    static int direction = 1;
    const int step = 2;
    const int maxOffset = 25;
    offset += direction * step;
    if (offset >= maxOffset)
    {
        offset = maxOffset;
        direction = -1;
    }
    else if (offset <= -maxOffset)
    {
        offset = -maxOffset;
        direction = 1;
    }
    for (auto& e : enemies)
    {
        RECT rc;
        GetWindowRect(e.hwnd, &rc);
        MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&rc, 2);
        int width = rc.right - rc.left;
        int height = rc.bottom - rc.top;
        int new_x = e.x + offset;
        MoveWindow(e.hwnd, new_x, rc.top, width, height, TRUE);
    }
    enemy_frame = (enemy_frame + 1) %4;
}

void invaders::move_player(int direction)
{
    RECT rc;
    GetWindowRect(h_player, &rc);
    MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&rc, 2);

    int new_x = rc.left + (direction * 10);
    
    if (new_x >= 10 && new_x <= 730) {
        MoveWindow(h_player, new_x, rc.top, 50, 50, TRUE);
    }
    player_frame = (player_frame + 1) % 3;
}


void invaders::shoot_bullet()
{
    RECT rc;
    GetWindowRect(h_player, &rc);
    MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&rc, 2);

    HWND new_bullet = CreateWindowExW(
        0,
        L"STATIC",
        NULL,
        WS_CHILD | WS_VISIBLE,
        rc.left + 23, rc.top - 15,
        5, 15,
        m_main,
        nullptr,
        m_instance,
        NULL
    );
    SetWindowLongPtr(new_bullet, GWLP_USERDATA, (LONG_PTR)CreateSolidBrush(RGB(0, 0, 0)));

    bullets.push_back(new_bullet);
}


void invaders::move_bullet()
{
  
    for (auto bulletIt = bullets.begin(); bulletIt != bullets.end(); )
    {
        HWND bullet = *bulletIt;
        RECT bullet_rc;
        GetWindowRect(bullet, &bullet_rc);
        MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&bullet_rc, 2);

        int new_y = bullet_rc.top - BULLET_SPEED;
        if (new_y > 0)
        {
            
            MoveWindow(bullet, bullet_rc.left, new_y, 5, 15, TRUE);

            
            bool bulletDestroyed = false;
            for (auto enemyIt = enemies.begin(); enemyIt != enemies.end(); )
            {
                RECT enemy_rc;
                GetWindowRect(enemyIt->hwnd, &enemy_rc);
                MapWindowPoints(HWND_DESKTOP, m_main, (LPPOINT)&enemy_rc, 2);

                
                RECT overlap;
                if (IntersectRect(&overlap, &bullet_rc, &enemy_rc))
                {
                    
                    DestroyWindow(bullet);
                    bulletIt = bullets.erase(bulletIt);

                    
                    DestroyWindow(enemyIt->hwnd);
                    enemyIt = enemies.erase(enemyIt);
                    score++;

                    bulletDestroyed = true;
                    break;
                }
                else
                {
                    ++enemyIt;
                }
            }
            // If bullet was destroyed during collision, skip increment here
            if (!bulletDestroyed)
            {
                ++bulletIt;
            }
        }
        else
        {
            // bullet went off the top, remove it
            DestroyWindow(bullet);
            bulletIt = bullets.erase(bulletIt);
        }
    }
    InvalidateRect(m_main, NULL, TRUE);
}


invaders::invaders(HINSTANCE instance)
{
    register_class();
    DWORD main_style = WS_OVERLAPPED | WS_SYSMENU | WS_CAPTION | WS_MINIMIZEBOX;
    m_main = create_window();

    BMPlayer = (HBITMAP)LoadImageW(
        m_instance,
        L"ShipSprite.bmp",
        IMAGE_BITMAP,
        0, 0,
        LR_LOADFROMFILE);
  
    BMPEnemy = (HBITMAP)LoadImageW(
        m_instance,
        L"InvaderSprite.bmp",
        IMAGE_BITMAP,
        0, 0,
        LR_LOADFROMFILE);
    enemy_direction = 1;

    create_player();
    create_enemy();

    // Start bullet timer
    SetTimer(m_main, ID_TIMER_BULLET, 50, NULL);
}


int invaders::run(int show_command)
{
    ShowWindow(m_main, show_command);
    MSG msg{};
    BOOL result = TRUE;
    HACCEL shortcuts = LoadAcceleratorsW(m_instance, MAKEINTRESOURCEW(IDR_SHORTCUTS));

    while ((result = GetMessageW(&msg, nullptr, 0, 0)) != 0)
    {
        if (result == -1)
            return EXIT_FAILURE;
        if (!TranslateAcceleratorW(
            msg.hwnd, shortcuts, &msg))
        {

            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return EXIT_SUCCESS;
}

