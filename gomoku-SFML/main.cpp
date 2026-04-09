#include <SFML/Graphics.hpp>
#include <cmath>
#include <iostream>

const int BOARD_SIZE = 19; // e.g., BOARD_SIZE=4 means 4x4 board means 4 lines and 4 columns
const int CELL_SIZE = 30;
const int MARGIN = 40;
const int DISTANCE_FAR_FROM_EDGE = 2;
const int HOVER_THRESHOLD = 12;

int board[BOARD_SIZE][BOARD_SIZE] = {};
int currentPlayer = 1; // 1 for player 1, -1 for player 2

const int windowSize = MARGIN * 2 + CELL_SIZE * (BOARD_SIZE - 1);

using namespace std;

bool isInsideCircle(int x, int y, int cx, int cy, int r) {
    int dx = x - cx;
    int dy = y - cy;
    return dx * dx + dy * dy <= r * r;
}

int main()
{
    sf::RenderWindow window(sf::VideoMode(800, 600), "Gomoku");
    window.setFramerateLimit(60);

    while (window.isOpen())
    {
        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
            {
                window.close();
            }
            if (event.type == sf::Event::MouseButtonPressed)
            {
                if (event.mouseButton.button == sf::Mouse::Left)
                {
                    int mouseX = event.mouseButton.x;
                    int mouseY = event.mouseButton.y;

                    int col = (mouseX - MARGIN + CELL_SIZE / 2) / CELL_SIZE;
                    int row = (mouseY - MARGIN + CELL_SIZE / 2) / CELL_SIZE;

                    if (col >= 0 && col < BOARD_SIZE && row >= 0 && row < BOARD_SIZE && board[row][col] == 0)
                    {
                        // Handle the click on the cell at (row, col)
                        // For example, you can print the cell coordinates
                        std::cout << "Clicked on cell: (" << row << ", " << col << ")\n";
                        board[row][col] = currentPlayer; // Place the piece
                        currentPlayer = -currentPlayer; // Switch player
                    }
                }
            }
        }

        int hoveredRow = -1;
        int hoveredCol = -1;
        sf::Vector2i mousePos = sf::Mouse::getPosition(window);
        // Snap mouse coordinates to the nearest board intersection index.
        int nearestCol = std::lround(static_cast<float>(mousePos.x - MARGIN) / CELL_SIZE);
        int nearestRow = std::lround(static_cast<float>(mousePos.y - MARGIN) / CELL_SIZE);

        // Only evaluate hover when the nearest intersection is on the board.
        if (nearestCol >= 0 && nearestCol < BOARD_SIZE && nearestRow >= 0 && nearestRow < BOARD_SIZE)
        {
            int intersectionX = MARGIN + nearestCol * CELL_SIZE;
            int intersectionY = MARGIN + nearestRow * CELL_SIZE;

            // Compare squared distance to avoid sqrt; marks hover only when close enough.
            if (isInsideCircle(mousePos.x, mousePos.y, intersectionX, intersectionY, HOVER_THRESHOLD))
            {
                hoveredRow = nearestRow;
                hoveredCol = nearestCol;
            }
        }

        window.clear(sf::Color(240, 200, 120));

        // Draw grid
        for (int i = 0; i < BOARD_SIZE; i++)
        {
            int pos = MARGIN + i * CELL_SIZE;

            // Horizontal line
            sf::Vertex hLine[] = {
                sf::Vertex(sf::Vector2f(MARGIN, pos), sf::Color::Black),
                sf::Vertex(sf::Vector2f(windowSize - MARGIN, pos), sf::Color::Black)};

            // Vertical line
            sf::Vertex vLine[] = {
                sf::Vertex(sf::Vector2f(pos, MARGIN), sf::Color::Black),
                sf::Vertex(sf::Vector2f(pos, windowSize - MARGIN), sf::Color::Black)};

            window.draw(hLine, 2, sf::Lines);
            window.draw(vLine, 2, sf::Lines);
        }

        // Draw pieces
        for (int row = 0; row < BOARD_SIZE; row++)
        {
            for (int col = 0; col < BOARD_SIZE; col++)
            {
                if (board[row][col] == 1 || board[row][col] == -1)
                {

                    sf::CircleShape piece(CELL_SIZE / 2 - DISTANCE_FAR_FROM_EDGE);
                    if (board[row][col] == 1)
                        piece.setFillColor(sf::Color::White);
                    else
                        piece.setFillColor(sf::Color::Black);
                    piece.setPosition(MARGIN + col * CELL_SIZE - piece.getRadius(), MARGIN + row * CELL_SIZE - piece.getRadius());
                    window.draw(piece);
                }
            }
        }

        if (hoveredRow != -1 && hoveredCol != -1 && board[hoveredRow][hoveredCol] == 0)
        {
            sf::CircleShape preview(CELL_SIZE / 2 - DISTANCE_FAR_FROM_EDGE);
            if (currentPlayer == 1)
                preview.setFillColor(sf::Color(255, 255, 255, 140));
            else
                preview.setFillColor(sf::Color(0, 0, 0, 140));
            preview.setPosition(MARGIN + hoveredCol * CELL_SIZE - preview.getRadius(), MARGIN + hoveredRow * CELL_SIZE - preview.getRadius());
            window.draw(preview);
        }

        window.display();
    }

    return 0;
}

/*
Explanation of this hover check:

    if (dx * dx + dy * dy <= HOVER_THRESHOLD * HOVER_THRESHOLD)

- dx = horizontal distance from mouse to the nearest intersection.
- dy = vertical distance from mouse to the nearest intersection.
- (dx * dx + dy * dy) is the squared distance from the mouse to that point.
- (HOVER_THRESHOLD * HOVER_THRESHOLD) is the allowed squared radius.

So this condition means:
"Only consider that intersection hovered if the mouse is close enough to it."

Why squared values instead of sqrt?
Comparing squared distances gives the same result as comparing real distances,
but avoids calling sqrt, which is more expensive and unnecessary here.
*/