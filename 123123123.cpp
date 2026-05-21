#include <windows.h>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <ctime>

using namespace std;

// =====================================================
// SINGLETON
// =====================================================

class GameManager
{
private:
    static GameManager* instance;

    GameManager() {}

public:
    int boardSize = 4;
    int timeLeft = 600;
    bool gameStarted = false;

    static GameManager* Get()
    {
        if (!instance)
            instance = new GameManager();

        return instance;
    }
};

GameManager* GameManager::instance = nullptr;

GameManager* game = GameManager::Get();

// =====================================================
// GLOBALS
// =====================================================

HWND hMain;

HWND labelTimer;
HWND comboSize;
HWND comboDifficulty;

HWND buttons[100] = {};

vector<int> board;

int emptyIndex = 0;

// =====================================================
// PORTALS
// =====================================================

int portalA = -1;
int portalB = -1;

bool portalsActive = false;

// =====================================================
// STRATEGY PATTERN
// =====================================================

class ISpecialTileStrategy
{
public:
    virtual void Apply() = 0;
};

class PortalStrategy : public ISpecialTileStrategy
{
public:
    void Apply() override
    {
        if (!portalsActive)
            return;

        if (emptyIndex == portalA)
        {
            swap(board[portalA], board[portalB]);

            emptyIndex = portalB;
        }
        else if (emptyIndex == portalB)
        {
            swap(board[portalB], board[portalA]);

            emptyIndex = portalA;
        }
    }
};

PortalStrategy portalStrategy;

// =====================================================
// MEDIATOR PATTERN
// =====================================================

class GameMediator
{
public:

    void SpawnPortals()
    {
        RemovePortals();

        random_device rd;
        mt19937 gen(rd());

        uniform_int_distribution<> chance(1, 100);

        // 99% шанс для тесту
        if (chance(gen) > 99)
            return;

        uniform_int_distribution<> dist(
            0,
            board.size() - 1
        );

        do
        {
            portalA = dist(gen);
        }
        while (board[portalA] == 0);

        do
        {
            portalB = dist(gen);
        }
        while (
            portalB == portalA ||
            board[portalB] == 0
        );

        portalsActive = true;
    }

    void RemovePortals()
    {
        portalA = -1;
        portalB = -1;

        portalsActive = false;
    }
};

GameMediator mediator;

// =====================================================
// TIMER
// =====================================================

void UpdateTimer()
{
    int m = game->timeLeft / 60;
    int s = game->timeLeft % 60;

    string text =
        "Time: "
        + to_string(m)
        + ":"
        + (s < 10 ? "0" : "")
        + to_string(s);

    SetWindowText(
        labelTimer,
        text.c_str()
    );
}

// =====================================================
// CHECK WIN
// =====================================================

bool CheckWin()
{
    for (int i = 0; i < board.size() - 1; i++)
    {
        if (board[i] != i + 1)
            return false;
    }

    return board.back() == 0;
}

// =====================================================
// RENDER
// =====================================================

void RenderBoard()
{
    for (int i = 0; i < board.size(); i++)
    {
        string text;

        if (board[i] == 0)
        {
            if (i == portalA || i == portalB)
                text = "[]";

            else
                text = "";
        }
        else
        {
            text = to_string(board[i]);

            if (i == portalA || i == portalB)
            {
                text =
                    "[" +
                    text +
                    "]";
            }
        }

        SetWindowText(
            buttons[i],
            text.c_str()
        );
    }
}

// =====================================================
// SHUFFLE
// =====================================================

void ShuffleBoard()
{
    random_device rd;
    mt19937 gen(rd());

    do
    {
        shuffle(
            board.begin(),
            board.end(),
            gen
        );

        for (int i = 0; i < board.size(); i++)
        {
            if (board[i] == 0)
            {
                emptyIndex = i;
                break;
            }
        }
    }
    while (CheckWin());

    RenderBoard();
}

// =====================================================
// COMMAND PATTERN
// =====================================================

class ICommand
{
public:
    virtual void Execute() = 0;
};

class MoveCommand : public ICommand
{
private:
    int index;

public:

    MoveCommand(int i)
    {
        index = i;
    }

    void Execute() override
    {
        int sz = game->boardSize;

        int er = emptyIndex / sz;
        int ec = emptyIndex % sz;

        int r = index / sz;
        int c = index % sz;

        // move only nearby tile
        if (abs(er - r) + abs(ec - c) != 1)
            return;

        // normal move
        swap(
            board[index],
            board[emptyIndex]
        );

        emptyIndex = index;

        // portal teleport
        portalStrategy.Apply();

        RenderBoard();

        if (CheckWin())
        {
            KillTimer(hMain, 1);
            KillTimer(hMain, 2);

            game->gameStarted = false;

            MessageBox(
                hMain,
                "YOU WIN!",
                "Victory",
                MB_OK
            );
        }
    }
};

// =====================================================
// CREATE BUTTONS
// =====================================================

void CreateButtons(HWND hwnd)
{
    for (int i = 0; i < 100; i++)
    {
        if (!buttons[i])
        {
            buttons[i] = CreateWindow(
                "BUTTON",
                "",
                WS_VISIBLE
                | WS_CHILD
                | BS_PUSHBUTTON,
                0,
                0,
                0,
                0,
                hwnd,
                (HMENU)(1000 + i),
                NULL,
                NULL
            );
        }
    }
}

// =====================================================
// LAYOUT
// =====================================================

void LayoutBoard(HWND hwnd)
{
    int sz =
        game->boardSize;

    int cell = 70;

    int startY = 120;

    for (int i = 0; i < 100; i++)
    {
        if (i < sz * sz)
            ShowWindow(buttons[i], SW_SHOW);

        else
            ShowWindow(buttons[i], SW_HIDE);
    }

    for (int i = 0; i < sz * sz; i++)
    {
        int r = i / sz;
        int c = i % sz;

        SetWindowPos(
            buttons[i],
            NULL,
            c * cell + 20,
            r * cell + startY,
            cell,
            cell,
            SWP_NOZORDER
        );
    }

    InvalidateRect(hwnd, NULL, TRUE);
}

// =====================================================
// RESET
// =====================================================

void ResetGame()
{
    KillTimer(hMain, 1);
    KillTimer(hMain, 2);

    game->gameStarted = false;

    board.clear();

    mediator.RemovePortals();
}

// =====================================================
// START GAME
// =====================================================

void StartGame(HWND hwnd)
{
    char sizeText[10];
    char diffText[20];

    GetWindowText(
        comboSize,
        sizeText,
        10
    );

    GetWindowText(
        comboDifficulty,
        diffText,
        20
    );

    int size =
        atoi(sizeText);

    if (size < 4)
        size = 4;

    if (size > 7)
        size = 7;

    ResetGame();

    game->boardSize = size;

    string diff = diffText;

    if (diff == "Easy")
        game->timeLeft = 600;

    else if (diff == "Medium")
        game->timeLeft = 300;

    else
        game->timeLeft = 120;

    board.assign(size * size, 0);

    for (int i = 0; i < size * size - 1; i++)
        board[i] = i + 1;

    game->gameStarted = true;

    ShuffleBoard();

    LayoutBoard(hwnd);

    UpdateTimer();

    SetTimer(hwnd, 1, 1000, NULL);

    // portal timer
    SetTimer(hwnd, 2, 10000, NULL);
}

// =====================================================
// WINDOW PROC
// =====================================================

LRESULT CALLBACK WndProc(
    HWND hwnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            hMain = hwnd;

            labelTimer = CreateWindow(
                "STATIC",
                "Time",
                WS_VISIBLE | WS_CHILD,
                20,
                20,
                200,
                25,
                hwnd,
                NULL,
                NULL,
                NULL
            );

            comboSize = CreateWindow(
                "COMBOBOX",
                "",
                CBS_DROPDOWNLIST
                | WS_VISIBLE
                | WS_CHILD,
                20,
                60,
                100,
                200,
                hwnd,
                NULL,
                NULL,
                NULL
            );

            const char* sizes[] =
            {
                "4",
                "5",
                "6",
                "7"
            };

            for (auto s : sizes)
            {
                SendMessage(
                    comboSize,
                    CB_ADDSTRING,
                    0,
                    (LPARAM)s
                );
            }

            SendMessage(
                comboSize,
                CB_SETCURSEL,
                0,
                0
            );

            comboDifficulty = CreateWindow(
                "COMBOBOX",
                "",
                CBS_DROPDOWNLIST
                | WS_VISIBLE
                | WS_CHILD,
                140,
                60,
                120,
                200,
                hwnd,
                NULL,
                NULL,
                NULL
            );

            const char* diffs[] =
            {
                "Easy",
                "Medium",
                "Hard"
            };

            for (auto d : diffs)
            {
                SendMessage(
                    comboDifficulty,
                    CB_ADDSTRING,
                    0,
                    (LPARAM)d
                );
            }

            SendMessage(
                comboDifficulty,
                CB_SETCURSEL,
                0,
                0
            );

            CreateWindow(
                "BUTTON",
                "Start Game",
                WS_VISIBLE | WS_CHILD,
                300,
                60,
                120,
                30,
                hwnd,
                (HMENU)1,
                NULL,
                NULL
            );

            CreateButtons(hwnd);

            break;
        }

        case WM_TIMER:
        {
            // game timer
            if (wParam == 1)
            {
                if (!game->gameStarted)
                    break;

                game->timeLeft--;

                UpdateTimer();

                if (game->timeLeft <= 0)
                {
                    KillTimer(hwnd, 1);
                    KillTimer(hwnd, 2);

                    game->gameStarted = false;

                    MessageBox(
                        hwnd,
                        "TIME IS OVER!",
                        "Game Over",
                        MB_OK
                    );
                }
            }

            // portal timer
            else if (wParam == 2)
            {
                mediator.SpawnPortals();

                RenderBoard();
            }

            break;
        }

        case WM_COMMAND:
        {
            int id =
                LOWORD(wParam);

            if (id == 1)
            {
                StartGame(hwnd);
            }
            else if (id >= 1000)
            {
                MoveCommand move(
                    id - 1000
                );

                move.Execute();
            }

            break;
        }

        case WM_SIZE:
        {
            if (game->boardSize > 0)
                LayoutBoard(hwnd);

            break;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT:
        {
            PAINTSTRUCT ps;

            HDC hdc =
                BeginPaint(hwnd, &ps);

            FillRect(
                hdc,
                &ps.rcPaint,
                (HBRUSH)(COLOR_WINDOW + 1)
            );

            EndPaint(hwnd, &ps);

            return 0;
        }

        case WM_DESTROY:
        {
            PostQuitMessage(0);

            return 0;
        }
    }

    return DefWindowProc(
        hwnd,
        msg,
        wParam,
        lParam
    );
}

// =====================================================
// MAIN
// =====================================================

int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE,
    LPSTR,
    int nCmdShow
)
{
    srand((unsigned)time(0));

    WNDCLASS wc = {};

    wc.lpfnWndProc = WndProc;

    wc.hInstance = hInstance;

    wc.lpszClassName =
        "PuzzleGame";

    wc.hbrBackground =
        (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(
        0,
        "PuzzleGame",
        "15 Puzzle Portal Edition",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        620,
        720,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    ShowWindow(hwnd, nCmdShow);

    MSG msg;

    while (
        GetMessage(
            &msg,
            NULL,
            0,
            0
        )
    )
    {
        TranslateMessage(&msg);

        DispatchMessage(&msg);
    }

    return 0;
}