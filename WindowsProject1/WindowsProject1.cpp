// WindowsProject1.cpp : Defines the entry point for the application.
//

#include "framework.h"
#include "WindowsProject1.h"
#include <cmath>
#include <functional>
#include "KVector2.h"
#include <MMSystem.h>
#include "KTime.h"
#include "KComplex.h"
#include <gdiplus.h>
#include <vector>
#include <time.h>
#include <windowsx.h>
#include "KMatrix2.h"
#include "KMatrix3.h"
#include "KTileManager.h"
#include <vector>
#include "KSpriteAnimator.h"
#include <string>

using namespace Gdiplus;
#pragma comment(lib,"winmm.lib")
#pragma comment( lib, "gdiplus.lib" )

#define MAX_LOADSTRING 100
#define VK_W 'W'
#define VK_A 'A'
#define VK_S 'S'
#define VK_D 'D'

// Global Bullet struct and container
struct Bullet {
    KVector2 position;
    KVector2 velocity;
    RECT collision;
};

struct Player {
    KVector2 position = KVector2::zero;
    int health = 3;
    bool side = false; //False = face right ; True = face left
    RECT collision;

    bool ghost = false;
    double ghostTime = 0.0;
    double ghostDuration = 2.0;
};

struct BasicEnemy {
    KVector2 position;
    bool side = false;
    float speed = 3.0f;
    RECT collision;
};

struct ShootingEnemy {
    KVector2 position;
    int health = 2;
    bool side = false;
    float speed = 2.0f;
    RECT collision;
    double lastShot = 0.0f;
    double shotCooldown = 1.0f;
};

struct EnemyBullet {
    KVector2 position;
    KVector2 velocity;
    RECT collision;
};


// Global Variables:
HINSTANCE hInst;                                // current instance
WCHAR szTitle[MAX_LOADSTRING];                  // The title bar text
WCHAR szWindowClass[MAX_LOADSTRING];            // the main window class name

POINT g_center;
int g_pixelPerUnit = 10;
HWND    g_hwnd = NULL;
HDC     g_hdc = 0;
HBITMAP g_hBitmap = 0;
RECT    g_clientRect;
KTime   g_time;
Image* g_image = nullptr;
Image*  g_bulletImage = nullptr;
int		g_mouseLButtonDown = 0;
KVector2 g_worldPoint = KVector2::zero;
double g_angle = 0.0;
double g_pi = 0.0;
KTileManager* g_tileManager = nullptr;
std::vector<Bullet> g_bullets;
std::vector<BasicEnemy> g_basicEnemy;
KSpriteAnimator g_animator;
KSpriteAnimator g_animatorBasicEnemy;
KTileManager* g_tileManagerBasicEnemy = nullptr;
Player player;
double g_lastShot = 0.0;
double g_shotCooldown = 0.1;
int levelCounter = 1;
int basicEnemySpawn = 3;
int g_score;
int shootingEnemySpawn = 0;
std::vector<ShootingEnemy> g_shootingEnemy;
std::vector<EnemyBullet> g_enemyBullets;
KTileManager* g_tileManagerShootingEnemy = nullptr;
KSpriteAnimator g_animatorShootingEnemy;
Image* g_enemyBulletImage = nullptr;
KTileManager* g_tileManagerHeart = nullptr;


// Forward declarations of functions included in this code module:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);
void OnPaint(HDC hdc);
void DrawFunction(HDC hdc, std::function<double(double)> MyFunction
    , double begin, double end, COLORREF c, double step);
void OnSize(HWND hwnd);
void Transform(double* x, double* y);
void InverseTransform(double* x, double* y);
double GetStdDeviation(double base_, double beginX, double endX, double xstep);
void DrawLine(HDC hdc, double x1, double y1, double x2, double y2, COLORREF c = RGB(0, 0, 0), int penStyle = PS_SOLID, int lineWidth=1);
void DrawVector(HDC hdc, KVector2 p1, KVector2 p2, COLORREF c, int penStyle = PS_SOLID, int lineWidth = 1);
void DrawVector(HDC hdc, KComplex c1, KComplex c2, COLORREF c, int penStyle = PS_SOLID, int lineWidth = 1);
void DrawImage(HDC hdc, Image* image, KVector2 p);
void Initialize();
void Finalize();
void OnIdle();
void LButtonDown(int x, int y);
void OnLButtonDown(int x, int y);
void OnLButtonUp();
double CalculatePi();
void BasicEnemySpawnIn();
void ShootingEnemySpawnIn();
void UpdateBasicEnemy();
void EnemyShootingUpdate();
void UpdateEnemyBullets();
void PlayerMovement();
void InitCollisionRect();
void CheckCollisionPlayer();
void UpdateGhost();
void CheckCollisionBullet();
void CheckCollisionEnemyBullet();
void LevelReset();

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // TODO: Place code here.

    // Initialize global strings
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_WINDOWSPROJECT1, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    // Perform application initialization:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_WINDOWSPROJECT1));

    Initialize();
    DWORD dwOldTime = ::timeGetTime();
    MSG msg;

    // Main message loop:

    g_basicEnemy.clear();
    for (int i = 0; i < basicEnemySpawn; i++)
    {
        BasicEnemySpawnIn();
    }

    while (true)
    {
        ::PeekMessage(&msg, NULL, 0, 0, PM_REMOVE);
        const DWORD dwNewTime = ::timeGetTime();
        const BOOL bIsTranslateMessage = TranslateAccelerator(msg.hwnd, hAccelTable, &msg);
        if (!bIsTranslateMessage)
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }//if

        g_time.deltaTime = (dwNewTime - dwOldTime) / 1000.0;
        OnIdle();
        Sleep(10);

        dwOldTime = dwNewTime;

        if (msg.message == WM_QUIT)
        {
            break;
        }//if
    }//while

    Finalize();
    Gdiplus::GdiplusShutdown(gdiplusToken);

    return (int) msg.wParam;
}



//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_WINDOWSPROJECT1));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_WINDOWSPROJECT1);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   FUNCTION: InitInstance(HINSTANCE, int)
//
//   PURPOSE: Saves instance handle and creates main window
//
//   COMMENTS:
//
//        In this function, we save the instance handle in a global variable and
//        create and display the main program window.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // Store instance handle in our global variable

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      0, 0, 1920, 1080, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   g_hwnd = hWnd;
   OnSize(hWnd);
   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

//
//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  PURPOSE: Processes messages for the main window.
//
//  WM_COMMAND  - process the application menu
//  WM_PAINT    - Paint the main window
//  WM_DESTROY  - post a quit message and return
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            // Parse the menu selections:
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            // TODO: Add any drawing code that uses hdc here...
            //OnPaint(hdc);
            EndPaint(hWnd, &ps);
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    case WM_SIZE:
        OnSize(hWnd);
        break;
    case WM_LBUTTONDOWN:
        OnLButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        break;
    case WM_LBUTTONUP:
        OnLButtonUp();
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// Message handler for about box.
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

double Square(double x)
{
    return x * x;
}

double SqureRoot(double x)
{
    //return std::sqrt(x);
    return std::pow(x, 1 / 2.0);
}

double Exp(double x)
{
    return std::exp(x);
}

double ExpFunction(double base_, double x)
{
    return std::pow(base_, x);
}

double Logistic(double x)
{
    // Logistic Function
    const double L = 1.0;
    const double k = 3.0;
    const double x0 = 0.0;
    return L / (1 + std::exp(-k * (x - x0)));
}

double Gaussian(double x)
{
    // Gaussian Function
    const double a = 1.0;
    const double b = 0.0;
    const double c = 1.0;
    return a * std::exp(-((x - b) * (x - b)) / (2 * c * c));
}

//double(*CALLBACK)(double x)

void DrawFunction(HDC hdc,
    std::function<double(double)> MyFunction,
    double begin, double end, COLORREF c, double step = 0.2)
{
    double prevx = begin;
    double prevy = MyFunction(prevx);

    for (double x = begin; x <= end; x += step) {
        double y = MyFunction(x);
        DrawLine(hdc, prevx, prevy, x, y, c, PS_SOLID, 2);
        prevx = x;
        prevy = y;
    }//for
}

void DrawFunction(HDC hdc,
    std::function<double(double,double)> MyFunction,
    double base_,
    double begin, double end, COLORREF c, double step = 0.2)
{
    double prevx = begin;
    double prevy = MyFunction(base_,prevx);

    for (double x = begin; x <= end; x += step) {
        double y = MyFunction(base_,x);
        DrawLine(hdc, prevx, prevy, x, y, c, PS_SOLID, 2);
        prevx = x;
        prevy = y;
    }//for
}

double NewtonsDifference(std::function<double(double)> f, double x, double dx = 0.0001)
{
    const double y0 = f(x);
    const double y1 = f(x + dx);
    return (y1 - y0) / dx;
}

double SymmetricDifference(std::function<double(double)> f, double x, double dx = 0.0001)
{
    const double y0 = f(x - dx);
    const double y1 = f(x + dx);
    return (y1 - y0) / (2.0 * dx);
}

double SymmetricDifference(std::function<double(double,double)> f, double base_, double x, double dx = 0.0001)
{
    const double y0 = f(base_, x - dx);
    const double y1 = f(base_, x + dx);
    return (y1 - y0) / (2.0 * dx);
}

double GetStdDeviation(double base_, double beginX, double endX, double xstep)
{
    std::vector<double> vecDiff;

    double x = beginX;
    double ydiff;
    double N = 0;
    while (x < endX) {
        ydiff = ExpFunction(base_, x) - SymmetricDifference(&ExpFunction, base_, x);
        x += xstep;
        N += 1;
        vecDiff.push_back(ydiff);
    }//while

    double sum = 0;
    for (const double diff : vecDiff) {
        sum += (diff * diff);
    }

    return sqrt(sum / (N - 1));
}

void DrawGrid(HDC hdc, int gridCount)
{
    int width = g_clientRect.right - g_clientRect.left;
    int height = g_clientRect.bottom - g_clientRect.top;

    double halfWidthUnits = (double)width / (2.0 * g_pixelPerUnit);
    double halfHeightUnits = (double)height / (2.0 * g_pixelPerUnit);

    for (int i = 1; i <= gridCount; ++i) {
        double offset = i;

        // Vertical lines (ÁÂ¿ì)
        DrawLine(hdc, -offset, -halfHeightUnits, -offset, +halfHeightUnits, RGB(200, 200, 200), PS_DASH);
        DrawLine(hdc, +offset, -halfHeightUnits, +offset, +halfHeightUnits, RGB(200, 200, 200), PS_DASH);

        // Horizontal lines (»óÇÏ)
        DrawLine(hdc, -halfWidthUnits, -offset, +halfWidthUnits, -offset, RGB(200, 200, 200), PS_DASH);
        DrawLine(hdc, -halfWidthUnits, +offset, +halfWidthUnits, +offset, RGB(200, 200, 200), PS_DASH);
    }
}

void DrawImage(HDC hdc, Image* image, KVector2 p, double degree)
{
    if (image != nullptr) {
        int imageWidth = image->GetWidth();
        int imageHeight = image->GetHeight();

        Transform(&p.x, &p.y); // transform to client coordinate

        Graphics graphics(hdc);
        graphics.SetSmoothingMode(SmoothingModeHighQuality);
        graphics.SetInterpolationMode(InterpolationModeHighQualityBicubic);

        // push transform to the stack
        graphics.TranslateTransform((REAL)p.x, (REAL)p.y);
        graphics.RotateTransform((REAL)degree);
        graphics.TranslateTransform((REAL)-imageWidth / 2, (REAL)-imageHeight / 2);

        graphics.DrawImage(image, 0, 0, imageWidth, imageHeight);

        // reset transform
        graphics.ResetTransform();
    }
}

void OnPaint(HDC hdc)
{
    char buffer[80];
    int len = 0;

    if (player.health > 0)
    {

        DrawLine(hdc, -8, 8, -8, -8, RGB(0, 0, 0), PS_SOLID, 4);
        DrawLine(hdc, -8, 8, 8, 8, RGB(0, 0, 0), PS_SOLID, 4);
        DrawLine(hdc, -8, -8, 8, -8, RGB(0, 0, 0), PS_SOLID, 4);
        DrawLine(hdc, 8, 8, 8, -8, RGB(0, 0, 0), PS_SOLID, 4);
        //Draw Hearts

        for (int i = 1; i <= player.health; i++)
        {
            g_tileManagerHeart->DrawTile(hdc, -79 + (80 * i), 1, 0, 0, false, 5.0);
        }

        // Draw bullets
        for (const Bullet& bullet : g_bullets) {
            DrawImage(hdc, g_bulletImage, bullet.position);
        }

        for (const EnemyBullet& bullet : g_enemyBullets)
        {
            DrawImage(hdc, g_enemyBulletImage, bullet.position);
        }

        KVector2 posE;
        for (const BasicEnemy& basicEnemy : g_basicEnemy)
        {
            posE = basicEnemy.position;
            Transform(&posE.x, &posE.y);
            g_animatorBasicEnemy.Draw(hdc, 0, posE.x - 16, posE.y - 40, basicEnemy.side, 2.0);
        }

        KVector2 posES;
        for (const ShootingEnemy& shootingEnemy : g_shootingEnemy)
        {
            posES = shootingEnemy.position;
            Transform(&posES.x, &posES.y);
            g_animatorShootingEnemy.Draw(hdc, 0, posES.x - 16, posES.y - 40, shootingEnemy.side, 2.0);
        }

        KVector2 pos = player.position;
        Transform(&pos.x, &pos.y);
        g_animator.Draw(hdc, 0, pos.x - 16, pos.y - 40, player.side, 2.0);

        sprintf_s(buffer, "Score: %i", g_score);
        ::TextOutA(hdc, 1590, 1, buffer, (int)strlen(buffer));

        sprintf_s(buffer, "Level: %i", levelCounter);
        ::TextOutA(hdc, 830, 1, buffer, (int)strlen(buffer));

        //DSDraw FPS
        static int prevFps = 0;
        int fps = (int)(1.0 / g_time.deltaTime);
        if (std::abs(prevFps - fps) > 10) {
            prevFps = fps;
        }
        sprintf_s(buffer, "FPS: %d", prevFps);
        ::TextOutA(hdc, 1, 80, buffer, (int)strlen(buffer));
    }

    if (player.health <= 0)
    {
        KVector2 score = KVector2::zero;
        Transform(&score.x, &score.y);
        sprintf_s(buffer, "Score: %i", g_score);
        ::TextOutA(hdc, score.x, score.y, buffer, (int)strlen(buffer));
    }
}

void DrawLine(HDC hdc, double x1, double y1, double x2, double y2, COLORREF c, int penStyle, int lineWidth)
{
    HPEN hPen;
    HPEN hPrevPen;
    hPen = CreatePen(penStyle, lineWidth, c);
    hPrevPen = (HPEN)SelectObject(hdc, hPen);

    Transform(&x1, &y1);
    MoveToEx(hdc, (int)x1, (int)y1, NULL);
    Transform(&x2, &y2);
    LineTo(hdc, (int)x2, (int)y2);

    SelectObject(hdc, hPrevPen);
    DeleteObject(hPen);
}

void DrawVector(HDC hdc, KVector2 p1, KVector2 p2, COLORREF c, int penStyle, int lineWidth)
{
    DrawLine(hdc, p1.x, p1.y, p2.x, p2.y, c, penStyle, lineWidth);
}

void DrawVector(HDC hdc, KComplex c1, KComplex c2, COLORREF c, int penStyle, int lineWidth)
{
    DrawLine(hdc, c1.r, c1.i, c2.r, c2.i, c, penStyle, lineWidth);
}

void DrawImage(HDC hdc, Image* image, KVector2 p)
{
    if (image != nullptr) {
        int imageWidth = image->GetWidth();
        int imageHeight = image->GetHeight();
        Graphics graphics(hdc);
        Transform(&p.x, &p.y);
        graphics.DrawImage(image, (int)p.x - imageWidth / 2, (int)p.y - imageHeight / 2);
    }
}

void OnSize(HWND hwnd)
{
    Finalize();

    ::GetClientRect(g_hwnd, &g_clientRect);
    const int width = g_clientRect.right - g_clientRect.left + 1;
    const int height = g_clientRect.bottom - g_clientRect.top + 1;
    g_center.x = width / 2;
    g_center.y = height / 2;
    g_pixelPerUnit = 50;

    HDC hdc = ::GetDC(g_hwnd);
    g_hdc = CreateCompatibleDC(hdc);
    g_hBitmap = CreateCompatibleBitmap(hdc, width, height);
    SelectObject(g_hdc, g_hBitmap);

    Initialize();
}

void Transform(double* x, double* y)
{
    *x = g_center.x + (*x) * g_pixelPerUnit;
    *y = g_center.y + -(*y) * g_pixelPerUnit;
}

void InverseTransform(double* x, double* y)
{
    *x = ((*x) - g_center.x) / g_pixelPerUnit;
    *y = -((*y) - g_center.y) / g_pixelPerUnit;
}

void Initialize()
{
    srand(time(NULL));
    if (g_image == nullptr)
        g_image = new Image(L"Baren.png");

    if (g_bulletImage == nullptr)
        g_bulletImage = new Image(L"bullet.png");

    if (g_tileManager == nullptr)
        g_tileManager = new KTileManager();
    g_tileManager->LoadTileSheet(L"Atlas-working.png", 16, 32);

    if (g_tileManagerBasicEnemy == nullptr)
        g_tileManagerBasicEnemy = new KTileManager;
    g_tileManagerBasicEnemy->LoadTileSheet(L"Basic_Enemy.png", 16, 32);

    if (g_tileManagerShootingEnemy == nullptr)
        g_tileManagerShootingEnemy = new KTileManager;
    g_tileManagerShootingEnemy->LoadTileSheet(L"Shooting_Enemy.png", 16, 32);

    if (g_enemyBulletImage == nullptr)
        g_enemyBulletImage = new Image(L"Enemy_Bullet.png");

    if (g_tileManagerHeart == nullptr)
        g_tileManagerHeart = new KTileManager;
    g_tileManagerHeart->LoadTileSheet(L"Hearts 16x16.png", 16, 16);

    g_animator.ClearAll();
    g_animator.SetTilemap(g_tileManager);

    g_animatorBasicEnemy.ClearAll();
    g_animatorBasicEnemy.SetTilemap(g_tileManagerBasicEnemy);

    g_animatorShootingEnemy.ClearAll();
    g_animatorShootingEnemy.SetTilemap(g_tileManagerShootingEnemy);

    std::vector<KVector2> walkRightFrames = {
        KVector2(0, 0), // col=0, row=0
        KVector2(1, 0),
        KVector2(2, 0),
        KVector2(3, 0)  // repeat middle for loop
    };

    g_animator.SetAnimation(0, walkRightFrames, 0.15); // 0.15 sec per frame
    g_animatorBasicEnemy.SetAnimation(0, walkRightFrames, 0.15);
    g_animatorShootingEnemy.SetAnimation(0, walkRightFrames, 0.15);
}//Initialize()

void Finalize()
{
    if (g_tileManager != nullptr) {
        delete g_tileManager;
        g_tileManager = nullptr;
    }

    if (g_tileManagerBasicEnemy != nullptr)
    {
        delete g_tileManagerBasicEnemy;
        g_tileManagerBasicEnemy = nullptr;
    }
    if (g_hdc != 0) {
        DeleteDC(g_hdc);
        g_hdc = 0;
    }//if
    if (g_hBitmap != 0) {
        DeleteObject(g_hBitmap);
        g_hBitmap = 0;
    }//if
    if (g_image != nullptr) {
        delete g_image;
        g_image = nullptr;
    }//if
    if (g_bulletImage != nullptr) {
        delete g_bulletImage;
        g_bulletImage = nullptr;
    }//if
    if (g_tileManagerShootingEnemy != nullptr)
    {
        delete g_tileManagerShootingEnemy;
        g_tileManagerShootingEnemy = nullptr;
    }
    if (g_enemyBulletImage != nullptr)
    {
        delete g_enemyBulletImage;
        g_enemyBulletImage = nullptr;
    }

    if (g_tileManagerHeart != nullptr)
    {
        delete g_tileManagerHeart;
        g_tileManagerHeart = nullptr;
    }
}//Finalize()

void UpdateBullets()
{
    const double speed = 8.0; // units per second
    double dt = g_time.deltaTime;

    for (auto& bullet : g_bullets) {
        bullet.position = bullet.position + bullet.velocity * (float)(speed * dt);
    }

    for (auto bullet = g_bullets.begin(); bullet != g_bullets.end();)
    {
        if (bullet->position.x <= -20 || bullet->position.x >= 20 || bullet->position.y <= -20 || bullet->position.y >= 20)
        {
            bullet = g_bullets.erase(bullet);
        }
        else
        {
            bullet++;
        }
    }
}

void UpdateBasicEnemy()
{
    double dt = g_time.deltaTime;
    KVector2 dir;

    for (auto& basicEnemy : g_basicEnemy)
    {

        dir.x = player.position.x - basicEnemy.position.x;
        dir.y = player.position.y - basicEnemy.position.y;
        dir = dir.Normalize();

        basicEnemy.position.x += dir.x * basicEnemy.speed * (float)dt;
        basicEnemy.position.y += dir.y * basicEnemy.speed * (float)dt;
    }
}

void UpdateShootingEnemy()
{
    double dt = g_time.deltaTime;

    KMatrix3 translation;
    KMatrix3 rotation;
    KVector2 pos;

    double radian = 0.0;

    for (auto& shootingEnemy : g_shootingEnemy)
    {
        radian += 0.5f * dt;
        translation.SetTranslation(shootingEnemy.position.x, shootingEnemy.position.y);
        shootingEnemy.position = KVector2::zero;
        rotation.SetRotation(radian);
        pos = rotation * translation * KVector2::zero;

        shootingEnemy.position.x += pos.x;
        shootingEnemy.position.y += pos.y;

        radian = 0.0;
    }
    
}

void OnIdle()
{
    const int iWidth = g_clientRect.right - g_clientRect.left + 1;
    const int iHeight = g_clientRect.bottom - g_clientRect.top + 1;

    HDC hdc = ::GetDC(g_hwnd);

    HBRUSH brush;
    brush = CreateSolidBrush(RGB(255, 255, 255));
    SelectObject(g_hdc, brush);
    Rectangle(g_hdc, 0, 0, iWidth, iHeight);
    {
        PlayerMovement();
        UpdateBullets();
        UpdateBasicEnemy();
        UpdateShootingEnemy();
        EnemyShootingUpdate();
        UpdateEnemyBullets();
        InitCollisionRect();
        UpdateGhost();
        CheckCollisionPlayer();
        CheckCollisionBullet();
        CheckCollisionEnemyBullet();
        g_animator.Update(g_time.deltaTime);
        g_animatorBasicEnemy.Update(g_time.deltaTime);
        g_animatorShootingEnemy.Update(g_time.deltaTime);
        g_lastShot += g_time.deltaTime;
        for (auto& shootingEnemy : g_shootingEnemy)
        {
            shootingEnemy.lastShot += g_time.deltaTime;
        }

        if(g_basicEnemy.empty() && g_shootingEnemy.empty())
            LevelReset();
        OnPaint(g_hdc);
    }

    BitBlt(hdc, 0, 0, iWidth, iHeight, g_hdc, 0, 0, SRCCOPY);
    DeleteObject(brush);

    ::ReleaseDC(g_hwnd, hdc);
}//OnIdle()

void LButtonDown(int x, int y)
{
    // (x,y) is already point in client coordinate
    KVector2 mousePoint;
    mousePoint.x = x;
    mousePoint.y = y;
    InverseTransform(&mousePoint.x, &mousePoint.y); // transform to world space
    g_worldPoint = mousePoint;
    g_angle = 0.0;

    KVector2 dir = g_worldPoint - player.position;

    if  (g_lastShot >= g_shotCooldown)
    {
        if (dir.Length() > 0.0001) {
            dir = dir.Normalize();
            Bullet bullet;
            bullet.position = player.position;
            bullet.velocity = dir * 2;
            g_bullets.push_back(bullet);
        }

        g_lastShot = 0.0f;
    }
}

void OnLButtonDown(int x, int y)
{
    if (g_mouseLButtonDown != 1) {
        LButtonDown(x, y);
    }
    g_mouseLButtonDown = 1;
}

void OnLButtonUp()
{
    g_mouseLButtonDown = 0;
}

double Random()
{
    return (double)rand() / RAND_MAX;
}

double CalculatePi()
{
    const long numPoints = 1000000;
    long numPointsInCircle = 0;
    double x, y;

    for (long i = 0; i < numPoints; i++) {
        x = Random() * 2 - 1;
        y = Random() * 2 - 1;

        // count number of points in circle
        if (x * x + y * y <= 1) {
            numPointsInCircle += 1;
        }
    }

    return 4.0 * numPointsInCircle / numPoints;
}

void PlayerMovement()
{
    {
        const float moveSpeed = 5.0f; // units per second
        float dt = (float)g_time.deltaTime;

        if (GetAsyncKeyState(VK_A) & 0x8000)
            if (player.position.x > -7.8)
            {
                player.position.x -= moveSpeed * dt;
                player.side = true;
            }
        if (GetAsyncKeyState(VK_D) & 0x8000)
            if (player.position.x < 7.8)
            {
                player.position.x += moveSpeed * dt;
                player.side = false;
            }
        if (GetAsyncKeyState(VK_W) & 0x8000)
            if (player.position.y < 7.8)
            {
                player.position.y += moveSpeed * dt;
            }
        if (GetAsyncKeyState(VK_S) & 0x8000)
            if (player.position.y > -7.8)
            {
                player.position.y -= moveSpeed * dt;
            }
    }
}

void BasicEnemySpawnIn()
{
    BasicEnemy enemy;
    KVector2 pos, center;
    bool location = false;

    const float width = 16;
    const float height = 16;

    center.x = width / 2;
    center.y = height / 2;

    while (!location)
    {
        pos.x = center.x + (rand() % 17) - width;
        pos.y = center.y + (rand() % 17) - height;

        if (pos.Length() > 4 && pos.Length() < 8)
            location = true;
    }

    enemy.position.x = pos.x;
    enemy.position.y = pos.y;

    g_basicEnemy.push_back(enemy);

}

void ShootingEnemySpawnIn()
{
    ShootingEnemy enemy;
    KVector2 pos, center;

    bool location = false;

    const float width = 16;
    const float height = 16;

    center.x = width / 2;
    center.y = height / 2;

    while (!location)
    {
        pos.x = center.x + (rand() % 17) - width;
        pos.y = center.y + (rand() % 17) - height;

        if (pos.Length() > 5 && pos.Length() < 7)
        {
            location = true;
        }
    }

    enemy.position.x = pos.x;
    enemy.position.y = pos.y;

    g_shootingEnemy.push_back(enemy);
}

void EnemyShootingUpdate()
{
    KVector2 dir;

    for (auto& shootingEnemy : g_shootingEnemy)
    {
        dir = player.position - shootingEnemy.position;

        if (shootingEnemy.lastShot >= shootingEnemy.shotCooldown)
        {
            if (dir.Length() > 0.0001) {
                dir = dir.Normalize();
                EnemyBullet bulletEnemy;
                bulletEnemy.position = shootingEnemy.position;
                bulletEnemy.velocity = dir * 2;
                g_enemyBullets.push_back(bulletEnemy);
            }

            shootingEnemy.lastShot = 0.0f;
        }
    }
}

void UpdateEnemyBullets()
{
    const double speed = 4.0; // units per second
    double dt = g_time.deltaTime;

    for (auto& bullet : g_enemyBullets) {
        bullet.position = bullet.position + bullet.velocity * (float)(speed * dt);
    }

    for (auto bullet = g_enemyBullets.begin(); bullet != g_enemyBullets.end();)
    {
        if (bullet->position.x <= -15 || bullet->position.x >= 15 || bullet->position.y <= -15 || bullet->position.y >= 15)
        {
            bullet = g_enemyBullets.erase(bullet);
        }
        else
        {
            bullet++;
        }
    }
}

void InitCollisionRect()
{
    KVector2 posP, posE, posB;

    posP = player.position;
    Transform(&posP.x, &posP.y);
    player.collision = {(long)posP.x - 12, (long)posP.y - 10, (long)posP.x + 12, (long)posP.y + 24};

    for (auto& basicEnemy : g_basicEnemy)
    {
        posE = basicEnemy.position;
        Transform(&posE.x, &posE.y);
        basicEnemy.collision = {(long)posE.x - 12, (long)posE.y - 10, (long)posE.x + 12, (long)posE.y + 24 };
    }

    for (auto& shootingEnemy : g_shootingEnemy)
    {
        posE = shootingEnemy.position;
        Transform(&posE.x, &posE.y);
        shootingEnemy.collision = { (long)posE.x - 12, (long)posE.y - 10, (long)posE.x + 12, (long)posE.y + 24 };
    }

    for (auto& bullet : g_bullets)
    {
        posB = bullet.position;
        Transform(&posB.x, &posB.y);
        bullet.collision = {(int)posB.x - 4, (int)posB.y - 4, (int)posB.x + 4, (int)posB.y + 4};
    }

    for (auto& bullet : g_enemyBullets)
    {
        posB = bullet.position;
        Transform(&posB.x, &posB.y);
        bullet.collision = { (int)posB.x - 4, (int)posB.y - 4, (int)posB.x + 4, (int)posB.y + 4 };
    }
}

void CheckCollisionPlayer()
{
    RECT overlap;

    if (player.ghost)
    {
        return;
    }
    for (auto& basicEnemy : g_basicEnemy)
    {
        if (IntersectRect(&overlap, &player.collision, &basicEnemy.collision))
        {
            player.health -= 1;
            player.ghost = true;
            player.ghostTime = 0.0;
        }
    }

    for (auto& shootingEnemy : g_shootingEnemy)
    {
        if (IntersectRect(&overlap, &player.collision, &shootingEnemy.collision))
        {
            player.health -= 1;
            player.ghost = true;
            player.ghostTime = 0.0;
        }
    }
}

void UpdateGhost()
{
    if (player.ghost)
    {
        player.ghostTime += g_time.deltaTime;

        if (player.ghostTime >= player.ghostDuration)
        {
            player.ghost = false;
        }
    }
}

void CheckCollisionBullet()
{
    RECT overlap;
    bool pHit = false;

    for (auto bullet = g_bullets.begin(); bullet != g_bullets.end(); )
    {
        pHit = false;

        for (auto bEnemy = g_basicEnemy.begin(); bEnemy != g_basicEnemy.end(); )
        {
            pHit = false;

            if (IntersectRect(&overlap, &bEnemy->collision, &bullet->collision))
            {
                bEnemy = g_basicEnemy.erase(bEnemy);
                bullet = g_bullets.erase(bullet);
                pHit = true;
                g_score += 100;
                break;
            }

            else
            {
                bEnemy++;
            }
        }

        if (!pHit)
        {
            bullet++;
        }
    }

    for (auto bullet = g_bullets.begin(); bullet != g_bullets.end(); )
    {
        pHit = false;

        for (auto sEnemy = g_shootingEnemy.begin(); sEnemy != g_shootingEnemy.end(); )
        {
            pHit = false;

            if (IntersectRect(&overlap, &sEnemy->collision, &bullet->collision))
            {
                if (sEnemy->health > 1)
                {
                    sEnemy->health -= 1;
                    bullet = g_bullets.erase(bullet);
                    pHit = true;
                    break;
                }

                else
                {
                    sEnemy = g_shootingEnemy.erase(sEnemy);
                    bullet = g_bullets.erase(bullet);
                    pHit = true;
                    g_score += 200;
                    break;
                }
            }

            else
            {
                sEnemy++;
            }
        }

        if (!pHit)
        {
            bullet++;
        }
    }
}

void CheckCollisionEnemyBullet()
{
    bool pHit;
    RECT overlap;

    for (auto bullet = g_enemyBullets.begin(); bullet != g_enemyBullets.end(); )
    {
        if (player.ghost)
        {
            ++bullet;
            continue;
        }

        if (IntersectRect(&overlap, &player.collision, &bullet->collision))
        {
            player.health -= 1;
            player.ghost = true;
            player.ghostTime = 0.0;

            bullet = g_enemyBullets.erase(bullet);
        }

        else
        {
            bullet++;
        }
    }
}

void LevelReset()
{
    player.position = KVector2::zero;

    levelCounter++;

    basicEnemySpawn++;

    g_basicEnemy.clear();

    g_shootingEnemy.clear();

    g_bullets.clear();
    
    g_enemyBullets.clear();

    for (int i = 0; i < basicEnemySpawn; i++)
    {
        BasicEnemySpawnIn();
    }

    if (levelCounter >= 3)
    {
        shootingEnemySpawn++;
        for (int i = 0; i < shootingEnemySpawn; i++)
        {
            ShootingEnemySpawnIn();
        }
    }

    player.ghost = true;
    player.ghostTime = 1.0;
}
