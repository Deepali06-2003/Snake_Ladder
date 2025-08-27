#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <iostream>
#include <vector>
#include <map>
#include <random>
#include <cmath>
#include <string>

const int SCREEN_WIDTH = 900; // Increased window width
const int SCREEN_HEIGHT = 800;
const int GRID_SIZE = 10;
const int CELL_SIZE = 800 / GRID_SIZE; // Board size remains 800x800
const int BOARD_OFFSET_X = 100; // Offset to shift board to the right
const int WIN_POSITION = 100;
const int MIN_PLAYERS = 2;
const int MAX_PLAYERS = 4;
const int DICE_SIZE = 60; // Size of the dice
const int DICE_X = 10;    // Position in the left margin
const int DICE_Y = SCREEN_HEIGHT / 2; // Centered vertically

// Player structure with name
struct Player {
    int position;
    SDL_Color color;
    std::string name;
};

// Encapsulate all game logic and state into a Game class.
class Game {
public:
    // Constructor to initialize game state
    Game() : window(nullptr), renderer(nullptr), font(nullptr), currentPlayerIndex(0), gameWon(false), lastDiceRoll(0) {}

    // Destructor to clean up resources
    ~Game() {
        closeSDL();
    }

    // Initialize SDL, window, renderer, and font
    bool init() {
        if (SDL_Init(SDL_INIT_VIDEO) < 0) {
            std::cerr << "SDL Error: " << SDL_GetError() << std::endl;
            return false;
        }
        if (TTF_Init() < 0) {
            std::cerr << "TTF Error: " << TTF_GetError() << std::endl;
            return false;
        }
        window = SDL_CreateWindow("Snakes and Ladders", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
            SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
        if (!window) {
            std::cerr << "Window creation error: " << SDL_GetError() << std::endl;
            return false;
        }
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
        if (!renderer) {
            std::cerr << "Renderer creation error: " << SDL_GetError() << std::endl;
            return false;
        }
        // Using a relative path to the font file
        font = TTF_OpenFont("Meow_Script/arial.ttf", 18);
        if (!font) {
            std::cerr << "Font load error: " << TTF_GetError() << std::endl;
            return false;
        }
        // Initialize players after getting the number of players
        int numPlayers;
        do {
            std::cout << "Enter number of players (2-4): ";
            std::cin >> numPlayers;
        } while (numPlayers < MIN_PLAYERS || numPlayers > MAX_PLAYERS);
        std::vector<SDL_Color> colors = {
            {255, 0, 0, 255}, {0, 0, 255, 255},
            {0, 255, 0, 255}, {255, 255, 0, 255}
        };
        players.resize(numPlayers);
        for (int i = 0; i < numPlayers; ++i) {
            players[i] = {1, colors[i], "Player " + std::to_string(i + 1)};
        }
        // Define snakes and ladders
        snakesAndLadders[16] = 6;
        snakesAndLadders[47] = 26;
        snakesAndLadders[49] = 11;
        snakesAndLadders[56] = 53;
        snakesAndLadders[62] = 19;
        snakesAndLadders[64] = 60;
        snakesAndLadders[87] = 24;
        snakesAndLadders[93] = 73;
        snakesAndLadders[95] = 75;
        snakesAndLadders[98] = 78;
        snakesAndLadders[1] = 38;
        snakesAndLadders[4] = 14;
        snakesAndLadders[9] = 31;
        snakesAndLadders[21] = 42;
        snakesAndLadders[28] = 84;
        snakesAndLadders[36] = 44;
        snakesAndLadders[51] = 67;
        snakesAndLadders[71] = 91;
        snakesAndLadders[80] = 100;
        return true;
    }

    // Main game loop
    void run() {
        SDL_Event e;
        bool quit = false;

        drawBoard();
        std::cout << players[currentPlayerIndex].name << " turn. Press Space to roll dice." << std::endl;
        while (!quit && !gameWon) {
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_QUIT) {
                    quit = true;
                } else if (e.type == SDL_KEYDOWN) {
                    if (e.key.keysym.sym == SDLK_ESCAPE) {
                        quit = true;
                    } else if (e.key.keysym.sym == SDLK_SPACE && !gameWon) {
                        handlePlayerTurn();
                    }
                }
            }
        }
        if (gameWon) {
            std::cout << "Game over. Press ESC to exit." << std::endl;
            bool waitForExit = true;
            while (waitForExit) {
                while (SDL_PollEvent(&e)) {
                    if (e.type == SDL_QUIT || (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE)) {
                        waitForExit = false;
                    }
                }
                SDL_Delay(100);
            }
        }
    }

private:
    // Member variables
    SDL_Window* window;
    SDL_Renderer* renderer;
    TTF_Font* font;
    std::vector<Player> players;
    int currentPlayerIndex;
    bool gameWon;
    std::map<int, int> snakesAndLadders;
    int lastDiceRoll; // Store the last dice roll value

    // Helper functions
    void closeSDL() {
        TTF_CloseFont(font);
        TTF_Quit();
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
    }

    void drawFilledCircle(int x, int y, int r, SDL_Color c) const {
        SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
        for (int w = 0; w < r * 2; ++w) {
            for (int h = 0; h < r * 2; ++h) {
                if ((w - r) * (w - r) + (h - r) * (h - r) <= r * r) {
                    SDL_RenderDrawPoint(renderer, x + w - r, y + h - r);
                }
            }
        }
    }

    void drawSemiCircle(int x, int y, int r, SDL_Color c, bool isHead, float snakeAngle) const {
        SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
        float startAngle = isHead ? (snakeAngle - M_PI / 2) : (snakeAngle + M_PI / 2);
        float endAngle = startAngle + M_PI;
        for (int w = 0; w < r * 2; ++w) {
            for (int h = 0; h < r * 2; ++h) {
                int dx = w - r;
                int dy = h - r;
                if (dx * dx + dy * dy <= r * r) {
                    float angle = atan2(dy, dx);
                    if (angle < 0) angle += 2 * M_PI;
                    if (startAngle < 0) startAngle += 2 * M_PI;
                    if (endAngle < 0) endAngle += 2 * M_PI;
                    if (startAngle > 2 * M_PI) startAngle -= 2 * M_PI;
                    if (endAngle > 2 * M_PI) endAngle -= 2 * M_PI;
                    if ((startAngle < endAngle && angle >= startAngle && angle <= endAngle) ||
                        (startAngle > endAngle && (angle >= startAngle || angle <= endAngle))) {
                        SDL_RenderDrawPoint(renderer, x + dx, y + dy);
                    }
                }
            }
        }
    }

    std::pair<int, int> positionToGrid(int pos) const {
        int row = (pos - 1) / GRID_SIZE;
        int col = (pos - 1) % GRID_SIZE;
        if (row % 2 != 0) {
            col = GRID_SIZE - 1 - col;
        }
        row = GRID_SIZE - 1 - row;
        return std::make_pair(col, row);
    }

    // Function to draw the dice with a dot pattern and player name with "Turn"
    void drawDice(int value) const {
        std::cout << "Drawing dice with value " << value << " for " << players[currentPlayerIndex].name
                  << " at (" << DICE_X << "," << DICE_Y << ")" << std::endl;
        // Dark brown background for the dice
        SDL_SetRenderDrawColor(renderer, 101, 67, 33, 255); // Dark brown
        SDL_Rect diceRect = {DICE_X, DICE_Y, DICE_SIZE, DICE_SIZE};
        SDL_RenderFillRect(renderer, &diceRect);

        // Black border for the dice
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderDrawRect(renderer, &diceRect);

        // White dots
        SDL_Color dotColor = {255, 255, 255, 255};
        int dotRadius = 5;
        int offset = DICE_SIZE / 4;
        int center = DICE_SIZE / 2;

        // Dot positions for each dice value
        switch (value) {
            case 1:
                drawFilledCircle(DICE_X + center, DICE_Y + center, dotRadius, dotColor);
                break;
            case 2:
                drawFilledCircle(DICE_X + offset, DICE_Y + offset, dotRadius, dotColor);
                drawFilledCircle(DICE_X + 3 * offset, DICE_Y + 3 * offset, dotRadius, dotColor);
                break;
            case 3:
                drawFilledCircle(DICE_X + offset, DICE_Y + offset, dotRadius, dotColor);
                drawFilledCircle(DICE_X + center, DICE_Y + center, dotRadius, dotColor);
                drawFilledCircle(DICE_X + 3 * offset, DICE_Y + 3 * offset, dotRadius, dotColor);
                break;
            case 4:
                drawFilledCircle(DICE_X + offset, DICE_Y + offset, dotRadius, dotColor);
                drawFilledCircle(DICE_X + 3 * offset, DICE_Y + offset, dotRadius, dotColor);
                drawFilledCircle(DICE_X + offset, DICE_Y + 3 * offset, dotRadius, dotColor);
                drawFilledCircle(DICE_X + 3 * offset, DICE_Y + 3 * offset, dotRadius, dotColor);
                break;
            case 5:
                drawFilledCircle(DICE_X + offset, DICE_Y + offset, dotRadius, dotColor);
                drawFilledCircle(DICE_X + 3 * offset, DICE_Y + offset, dotRadius, dotColor);
                drawFilledCircle(DICE_X + center, DICE_Y + center, dotRadius, dotColor);
                drawFilledCircle(DICE_X + offset, DICE_Y + 3 * offset, dotRadius, dotColor);
                drawFilledCircle(DICE_X + 3 * offset, DICE_Y + 3 * offset, dotRadius, dotColor);
                break;
            case 6:
                drawFilledCircle(DICE_X + offset, DICE_Y + offset, dotRadius, dotColor);
                drawFilledCircle(DICE_X + 3 * offset, DICE_Y + offset, dotRadius, dotColor);
                drawFilledCircle(DICE_X + offset, DICE_Y + center, dotRadius, dotColor);
                drawFilledCircle(DICE_X + 3 * offset, DICE_Y + center, dotRadius, dotColor);
                drawFilledCircle(DICE_X + offset, DICE_Y + 3 * offset, dotRadius, dotColor);
                drawFilledCircle(DICE_X + 3 * offset, DICE_Y + 3 * offset, dotRadius, dotColor);
                break;
            default:
                break;
        }

        // Draw the current player's name with "Turn" above the dice
        if (value > 0) {
            std::string turnText = players[currentPlayerIndex].name + " Turn";
            SDL_Color textColor = {0, 0, 0, 255}; // Black text
            SDL_Surface* surf = TTF_RenderText_Solid(font, turnText.c_str(), textColor);
            if (surf) {
                SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
                if (tex) {
                    SDL_Rect dst = {
                        DICE_X + (DICE_SIZE - surf->w) / 2, // Center horizontally relative to dice
                        DICE_Y - surf->h - 5,               // 5 pixels above the dice
                        surf->w,
                        surf->h
                    };
                    SDL_RenderCopy(renderer, tex, nullptr, &dst);
                    SDL_DestroyTexture(tex);
                }
                SDL_FreeSurface(surf);
            } else {
                std::cerr << "TTF_RenderText_Solid Error for player turn text: " << TTF_GetError() << std::endl;
            }
        }
    }

    void drawSnakesAndLadders() const {
        std::vector<SDL_Color> snakeColors = {
            {255, 0, 0, 200}, // Red with slight transparency
            {0, 0, 255, 200}, // Blue
            {0, 255, 0, 200}, // Green
            {255, 255, 0, 200} // Yellow
        };
        int colorIndex = 0;
        for (const auto& pair : snakesAndLadders) {
            int startPos = pair.first;
            int endPos = pair.second;

            std::pair<int, int> startGrid = positionToGrid(startPos);
            int startCol = startGrid.first;
            int startRow = startGrid.second;
            std::pair<int, int> endGrid = positionToGrid(endPos);
            int endCol = endGrid.first;
            int endRow = endGrid.second;

            int startX = BOARD_OFFSET_X + startCol * CELL_SIZE + CELL_SIZE / 2;
            int startY = startRow * CELL_SIZE + CELL_SIZE / 2;
            int endX = BOARD_OFFSET_X + endCol * CELL_SIZE + CELL_SIZE / 2;
            int endY = endRow * CELL_SIZE + CELL_SIZE / 2;

            float pathAngle = atan2(endY - startY, endX - startX);
            if (startPos > endPos) { // It's a snake
                SDL_Color snakeColor = snakeColors[colorIndex % snakeColors.size()];
                SDL_SetRenderDrawColor(renderer, snakeColor.r, snakeColor.g, snakeColor.b, snakeColor.a);
                const int segments = 20;
                const float amplitude = 15.0f;
                for (int i = 0; i < segments; ++i) {
                    float t1 = i / static_cast<float>(segments);
                    float t2 = (i + 1) / static_cast<float>(segments);
                    int x1 = BOARD_OFFSET_X + startCol * CELL_SIZE + CELL_SIZE / 2 + static_cast<int>((endX - startX) * t1);
                    int y1 = startRow * CELL_SIZE + CELL_SIZE / 2 + static_cast<int>((endY - startY) * t1 + amplitude * sin(t1 * M_PI * 6));
                    int x2 = BOARD_OFFSET_X + startCol * CELL_SIZE + CELL_SIZE / 2 + static_cast<int>((endX - startX) * t2);
                    int y2 = startRow * CELL_SIZE + CELL_SIZE / 2 + static_cast<int>((endY - startY) * t2 + amplitude * sin(t2 * M_PI * 6));
                    for (int offset = -4; offset <= 4; ++offset) {
                        SDL_RenderDrawLine(renderer, x1 + offset, y1, x2 + offset, y2);
                    }
                }
                SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
                const int circleSegments = 10;
                for (int i = 0; i <= circleSegments; ++i) {
                    float t = i / static_cast<float>(circleSegments);
                    int x = startX + static_cast<int>((endX - startX) * t);
                    int y = startY + static_cast<int>((endY - startY) * t + amplitude * sin(t * M_PI * 6));
                    drawFilledCircle(x, y, 4, {0, 0, 0, 255});
                }
                SDL_SetRenderDrawColor(renderer, snakeColor.r, snakeColor.g, snakeColor.b, snakeColor.a);
                drawSemiCircle(startX, startY, 8, snakeColor, true, pathAngle);
                drawSemiCircle(endX, endY, 8, snakeColor, false, pathAngle);
                colorIndex++;
            } else { // It's a ladder
                SDL_SetRenderDrawColor(renderer, 34, 139, 34, 200); // Forest Green for ladders
                float sideOffset = 12.0f; // Increased width
                float angle = atan2(endY - startY, endX - startX);
                float perpAngle = angle + M_PI / 2;
                int offsetX = static_cast<int>(sideOffset * cos(perpAngle));
                int offsetY = static_cast<int>(sideOffset * sin(perpAngle));

                // Draw main rails
                SDL_RenderDrawLine(renderer, startX - offsetX, startY - offsetY, endX - offsetX, endY - offsetY);
                SDL_RenderDrawLine(renderer, startX + offsetX, startY + offsetY, endX + offsetX, endY + offsetY);

                const int numRungs = 6; // More rungs for a better ladder look
                for (int i = 1; i < numRungs; ++i) {
                    float t = i / static_cast<float>(numRungs);
                    int rungCenterX = startX + static_cast<int>((endX - startX) * t);
                    int rungCenterY = startY + static_cast<int>((endY - startY) * t);
                    int rungX1 = rungCenterX - offsetX;
                    int rungY1 = rungCenterY - offsetY;
                    int rungX2 = rungCenterX + offsetX;
                    int rungY2 = rungCenterY + offsetY;
                    SDL_RenderDrawLine(renderer, rungX1, rungY1, rungX2, rungY2);
                }
            }
        }
    }

    void drawBoardBackground() const {
        for (int r = 0; r < GRID_SIZE; ++r) {
            for (int c = 0; c < GRID_SIZE; ++c) {
                // Use lighter shades of brown for the board cells
                SDL_Color color = {
                    static_cast<Uint8>((r + c) % 2 == 0 ? 245 : 188), // R (Lighter Beige / Medium Brown)
                    static_cast<Uint8>((r + c) % 2 == 0 ? 222 : 149), // G
                    static_cast<Uint8>((r + c) % 2 == 0 ? 179 : 102), // B
                    static_cast<Uint8>(255)                             // A
                };
                SDL_Rect rect = {BOARD_OFFSET_X + c * CELL_SIZE, r * CELL_SIZE, CELL_SIZE, CELL_SIZE};
                SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
                SDL_RenderFillRect(renderer, &rect);
                int pos;
                int rowFromBottom = GRID_SIZE - 1 - r;
                if (rowFromBottom % 2 == 0) {
                    pos = rowFromBottom * GRID_SIZE + c + 1;
                } else {
                    pos = rowFromBottom * GRID_SIZE + (GRID_SIZE - c);
                }
                SDL_Color numColor = {0, 0, 0, 255};
                SDL_Surface* surf = TTF_RenderText_Solid(font, std::to_string(pos).c_str(), numColor);
                if (surf == nullptr) {
                    std::cerr << "TTF_RenderText_Solid Error: " << TTF_GetError() << std::endl;
                    continue;
                }
                SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
                if (tex == nullptr) {
                    std::cerr << "SDL_CreateTextureFromSurface Error: " << SDL_GetError() << std::endl;
                    SDL_FreeSurface(surf);
                    continue;
                }
                SDL_Rect dst = {
                    BOARD_OFFSET_X + c * CELL_SIZE + (CELL_SIZE - surf->w) / 2,
                    r * CELL_SIZE + (CELL_SIZE - surf->h) / 2,
                    surf->w, surf->h
                };
                SDL_RenderCopy(renderer, tex, nullptr, &dst);
                SDL_FreeSurface(surf);
                SDL_DestroyTexture(tex);
            }
        }
    }

    void drawPlayers(const std::vector<Player>& currentPlayers) const {
        std::map<int, int> cellCounts;
        for (size_t i = 0; i < currentPlayers.size(); ++i) {
            const auto& player = currentPlayers[i];
            std::pair<int, int> grid = positionToGrid(player.position);
            int col = grid.first;
            int row = grid.second;
            int count = cellCounts[player.position]++;
            int offsetX = (count % 2) * 15 - 7;
            int offsetY = (count / 2) * 15 - 7;
            int x = BOARD_OFFSET_X + col * CELL_SIZE + CELL_SIZE / 2 + offsetX;
            int y = row * CELL_SIZE + CELL_SIZE / 2 + offsetY;
            std::cout << "Drawing " << player.name << " at position " << player.position
                      << " (grid: " << col << "," << row << "), coords: (" << x << "," << y << ")" << std::endl;
            drawFilledCircle(x, y, 10, player.color);
        }
    }

    void drawBoard() const {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderClear(renderer);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        for (int offset = -3; offset <= 3; ++offset) {
            if (offset == 0) continue;
            SDL_Rect borderRect = {
                BOARD_OFFSET_X + offset,
                offset,
                800 - 2 * offset, // Board width remains 800
                SCREEN_HEIGHT - 2 * offset
            };
            SDL_RenderDrawRect(renderer, &borderRect);
        }
        drawBoardBackground();
        drawSnakesAndLadders();
        drawPlayers(players);
        if (lastDiceRoll > 0) {
            drawDice(lastDiceRoll);
        }
        SDL_RenderPresent(renderer);
    }

    int rollDice() {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(1, 6);
        return dis(gen);
    }

    void animateMove(Player& player, int startPos, int endPos) {
        std::pair<int, int> startGrid = positionToGrid(startPos);
        int startCol = startGrid.first;
        int startRow = startGrid.second;
        std::pair<int, int> endGrid = positionToGrid(endPos);
        int endCol = endGrid.first;
        int endRow = endGrid.second;
        int startX = BOARD_OFFSET_X + startCol * CELL_SIZE + CELL_SIZE / 2;
        int startY = startRow * CELL_SIZE + CELL_SIZE / 2;
        int endX = BOARD_OFFSET_X + endCol * CELL_SIZE + CELL_SIZE / 2;
        int endY = endRow * CELL_SIZE + CELL_SIZE / 2;
        const int steps = 30;
        for (int i = 1; i <= steps; ++i) {
            float t = i / static_cast<float>(steps);
            int x = startX + static_cast<int>((endX - startX) * t);
            int y = startY + static_cast<int>((endY - startY) * t);
            std::cout << "Animating " << player.name << " step " << i
                      << ": from (" << startX << "," << startY << ") to (" << x << "," << y << ")" << std::endl;
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            SDL_RenderClear(renderer);
            drawBoardBackground();
            drawSnakesAndLadders();
            std::vector<Player> tempPlayers = players;
            tempPlayers[currentPlayerIndex].position = startPos;
            drawPlayers(tempPlayers);
            drawFilledCircle(x, y, 10, player.color);
            if (lastDiceRoll > 0) {
                drawDice(lastDiceRoll);
            }
            SDL_RenderPresent(renderer);
            SDL_Delay(50);
        }
    }

    void handlePlayerTurn() {
        Player& currentPlayer = players[currentPlayerIndex];
        lastDiceRoll = rollDice();
        std::cout << currentPlayer.name << " rolled " << lastDiceRoll << std::endl;

        int oldPos = currentPlayer.position;
        int newPos = oldPos + lastDiceRoll;
        if (newPos <= WIN_POSITION) {
            animateMove(currentPlayer, oldPos, newPos);
            currentPlayer.position = newPos;
            if (snakesAndLadders.count(newPos)) {
                int finalPos = snakesAndLadders[newPos];
                if (finalPos > newPos) {
                    std::cout << currentPlayer.name << " landed on a ladder! Going from " << newPos << " to " << finalPos << "!" << std::endl;
                    animateMove(currentPlayer, newPos, finalPos);
                    currentPlayer.position = finalPos;
                } else {
                    std::cout << currentPlayer.name << " landed on a snake! Going from " << newPos << " to " << finalPos << "!" << std::endl;
                    animateMove(currentPlayer, newPos, finalPos);
                    currentPlayer.position = finalPos;
                }
            }
        }

        if (currentPlayer.position >= WIN_POSITION) {
            std::cout << currentPlayer.name << " wins!" << std::endl;
            gameWon = true;
        }
        drawBoard();
        if (!gameWon) {
            currentPlayerIndex = (currentPlayerIndex + 1) % players.size();
            std::cout << players[currentPlayerIndex].name << " turn. Press Space to roll dice." << std::endl;
        }
    }
};

int main(int argc, char* argv[]) {
    Game game;
    if (game.init()) {
        game.run();
    }
    return 0;
}
